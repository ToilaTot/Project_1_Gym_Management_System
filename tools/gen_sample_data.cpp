// Sinh dữ liệu mẫu (40 khách, mỗi khách 1–3 lần mua gói) vào data/, ghi qua đúng các hàm core để
// prefixSum, counters, accounts, lịch sử mua và hàng đợi khớp nhau. Chạy từ thư mục gốc dự án:
//     build\gen_sample_data.exe
// Xóa mọi file trong data/ TRỪ gym_packages.txt và exercises.txt (hai file soạn tay),
// rồi tạo lại khách, tài khoản (có admin / admin123), giao dịch, yêu cầu gia hạn, prefix_sum.txt,
// counters.txt.
//
// File chỉ lưu ngày cố định, nên hạn thẻ được rải đều về sau: mở app ngày nào trong khoảng 80 ngày
// kể từ lúc sinh cũng có ít nhất MIN_SOON thẻ sắp hết hạn. Quá khoảng đó thì chạy lại chương trình này.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "accounts.h"
#include "customers.h"
#include "date_utils.h"
#include "globals.h"
#include "registrations.h"
#include "renewal.h"
#include "statistics.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

const int MIN_SOON = 3;          // số thẻ sắp hết hạn tối thiểu ở mỗi ngày trong khoảng rải
const int SPREAD_CARDS = 33;     // số thẻ rải hạn, cứ 8 ngày có 3 thẻ -> khoảng 88 ngày
const int TOTAL = 40;
const int HISTORY_DAYS = 195;    // đăng ký sớm nhất khoảng 6 tháng trước (trừ KH000001, KH000002)

// Lịch mua của một khách: ngày tính bằng số ngày cách hôm nay (0 = hôm nay).
struct Plan {
    vector<string> packages;     // theo thứ tự mua
    vector<int> daysAgo;         // ngày mua tương ứng; phần tử đầu là ngày đăng ký
    int left;                    // số ngày còn lại của thẻ sau các lần mua trên, âm = đã hết hạn
};

// Một lần mua, để xử lý mọi khách theo đúng thứ tự thời gian.
struct Purchase {
    int daysAgo;
    size_t plan;
    size_t index;                // lần mua thứ mấy của khách
};

// Số thẻ sắp hết hạn nếu hôm nay là ngày thứ T.
int CountSoonOn(int T) {
    int n = 0;
    for (const auto& kv : customers) {
        int left = ConvertToDays(kv.second.expiryDate) - T;
        if (left >= 0 && left <= EXPIRING_SOON_DAYS) n++;
    }
    return n;
}

int TotalDays(const vector<string>& packages) {
    int sum = 0;
    for (const string& id : packages) sum += gymPackages.at(id).durationDays;
    return sum;
}

// Ngày mua cho một chuỗi gói sao cho thẻ còn đúng left ngày. Lần gia hạn nào cũng mua khi thẻ còn
// hạn, nên hạn cuối = ngày đăng ký + tổng thời hạn các gói.
Plan MakePlan(const vector<string>& packages, int left, mt19937& rng) {
    Plan p{packages, {}, left};
    int k = (int)packages.size();
    int day = left - TotalDays(packages);            // ngày đăng ký so với hôm nay (âm = quá khứ)
    int expiry = day + gymPackages.at(packages[0]).durationDays;
    p.daysAgo.push_back(-day);
    for (int j = 1; j < k; j++) {
        int low = day + 1, high = min(expiry, -(k - 1 - j));   // chừa ngày cho các lần sau
        day = low + (int)(rng() % (high - low + 1));
        expiry += gymPackages.at(packages[j]).durationDays;
        p.daysAgo.push_back(-day);
    }
    return p;
}

// Chọn ngẫu nhiên 1..maxPurchases gói 1M/3M/6M hợp với số ngày còn lại left.
Plan RandomPlan(int left, int maxPurchases, mt19937& rng) {
    const vector<string> choices = {"1M", "1M", "1M", "3M", "3M", "6M"};
    while (true) {
        vector<string> packages(1 + rng() % maxPurchases);
        for (string& id : packages) id = choices[rng() % choices.size()];
        int daysAgo = TotalDays(packages) - left;
        if (daysAgo >= (int)packages.size() - 1 && daysAgo <= HISTORY_DAYS)
            return MakePlan(packages, left, rng);
    }
}

int main() {
    // 1. Dọn data/ (giữ hai file soạn tay), rồi nạp gói tập, bài tập, tạo NV001 và admin.
    fs::create_directories(dataDir);
    for (auto& e : fs::directory_iterator(dataDir)) {
        string f = e.path().filename().string();
        if (f != "gym_packages.txt" && f != "exercises.txt") fs::remove(e.path());
    }
    LoadAll();                       // today = hôm nay thật
    for (const char* id : {"1M", "3M", "6M", "12M"})
        if (!gymPackages.count(id)) { cerr << "data/gym_packages.txt thiếu gói " << id << "\n"; return 1; }
    const string realToday = today;
    const int T = ConvertToDays(realToday);
    prefixSum.clear();               // dựng lại từ đầu, đăng ký theo thứ tự thời gian

    // 2. Lịch mua.
    mt19937 rng(2026);
    vector<Plan> plans;
    // Đã hết hạn. Thẻ -15 được gia hạn trực tiếp hôm nay (bước 5) nên trước đó mua tối đa 2 lần.
    plans.push_back(RandomPlan(-1, 3, rng));
    plans.push_back(RandomPlan(-15, 2, rng));
    plans.push_back(RandomPlan(-30, 3, rng));
    plans.push_back(RandomPlan(-10, 3, rng));
    // Rải hạn: còn 0, 3, 6, 8, 11, 14, 16... ngày, nên 8 ngày liên tiếp nào (còn 0..7) cũng có 3 thẻ.
    for (int k = 0; k < SPREAD_CARDS; k++) {
        int left = k / 3 * 8 + k % 3 * 3;
        // Hai thẻ đăng ký sớm nhất, nên nằm đầu bảng khách: KH000001 (còn 3 ngày), KH000002 (còn 6 ngày).
        if (k == 1 || k == 2) plans.push_back(MakePlan({"3M", "3M", "1M"}, left, rng));
        else plans.push_back(RandomPlan(left, 3, rng));
    }
    // Còn hạn dài: gói 12 tháng, có khách đã tập thử 1 tháng trước đó.
    while ((int)plans.size() < TOTAL) {
        int left = 210 + (int)(rng() % 150);
        vector<string> packages = plans.size() % 2 ? vector<string>{"1M", "12M"} : vector<string>{"12M"};
        plans.push_back(MakePlan(packages, left, rng));
    }

    // 3. Tên tiếng Việt không dấu, không trùng.
    const vector<string> ho = {"Nguyen", "Tran", "Le", "Pham", "Hoang", "Vu", "Dang", "Bui", "Do", "Ngo"};
    const vector<string> dem = {"Van", "Thi", "Minh", "Quoc", "Hoang", "Thanh", "Gia", "Duc", "Ngoc", "Thu"};
    const vector<string> ten = {"An", "Binh", "Cuong", "Dung", "Hanh", "Hieu", "Hung", "Lan", "Linh", "Mai",
                                "Nam", "Phuc", "Quang", "Son", "Trang", "Tuan", "Vy", "Yen", "Long", "Khoa"};
    set<string> used;
    auto MakeName = [&]() {
        while (true) {
            string n = ho[rng() % ho.size()] + " " + dem[rng() % dem.size()] + " " + ten[rng() % ten.size()];
            if (used.insert(n).second) return n;
        }
    };

    // 4. Thực hiện mọi lần mua theo thứ tự thời gian: đặt today = ngày mua rồi gọi CreateCustomer
    //    (lần đầu) hoặc RenewPackage. Cả hai ghi Transaction; đăng ký mới tăng prefixSum ngày đó.
    vector<Purchase> purchases;
    for (size_t i = 0; i < plans.size(); i++)
        for (size_t j = 0; j < plans[i].daysAgo.size(); j++) purchases.push_back({plans[i].daysAgo[j], i, j});
    stable_sort(purchases.begin(), purchases.end(),
                [](const Purchase& a, const Purchase& b) { return a.daysAgo > b.daysAgo; });

    vector<string> ids(plans.size());
    for (const Purchase& p : purchases) {
        today = ToDateString(T - p.daysAgo);
        const string& package = plans[p.plan].packages[p.index];
        if (p.index > 0) {
            if (!RenewPackage(ids[p.plan], package)) { cerr << "RenewPackage lỗi\n"; return 1; }
            continue;
        }
        string phone;
        if (customerCounter % 9 != 4) {      // vài khách không có SĐT
            char buf[16];
            snprintf(buf, sizeof(buf), "09%08d", (int)(rng() % 100000000));
            phone = buf;
        }
        ids[p.plan] = CreateCustomer(MakeName(), phone, package);
        if (ids[p.plan].empty()) { cerr << "CreateCustomer lỗi\n"; return 1; }
    }
    today = realToday;
    ExtendPrefixSum(T);
    for (size_t i = 0; i < plans.size(); i++)
        if (ConvertToDays(customers.at(ids[i]).expiryDate) != T + plans[i].left) {
            cerr << "Lỗi: hạn thẻ " << ids[i] << " không đúng lịch\n";
            return 1;
        }

    // 5. Hai yêu cầu gia hạn đang chờ (một thẻ sắp hết hạn, một thẻ vừa hết hạn) và một lần gia hạn trực tiếp.
    for (size_t i = 0; i < ids.size(); i++) {
        if (plans[i].left == 6 || plans[i].left == -1) SendRenewRequest(ids[i], "3M");
        if (plans[i].left == -15) RenewPackage(ids[i], "1M");
    }

    // 6. Ghi file (không ghi lại hai file soạn tay) và tự kiểm tra bằng cách nạp lại.
    SaveCustomers();
    SaveStaffs();
    SaveAccounts();
    SaveTransactions();
    SaveRenewRequests();
    SavePrefixSum();
    SaveCounters();
    SaveSettings();
    LoadAll();
    auto soon = CollectExpiringSoon();
    cout << "Đã sinh " << customers.size() << " khách, " << soon.size() << " thẻ sắp hết hạn, "
         << renewQueue.size() << " yêu cầu chờ duyệt.\n";
    int lastOK = T - 1;
    while (CountSoonOn(lastOK + 1) >= MIN_SOON) lastOK++;
    if (lastOK < T) { cerr << "Lỗi: hôm nay có ít hơn " << MIN_SOON << " thẻ sắp hết hạn\n"; return 1; }
    cout << "Mỗi ngày từ hôm nay đến " << ToDateString(lastOK) << " đều có ít nhất " << MIN_SOON
         << " thẻ sắp hết hạn; sau đó chạy lại chương trình này.\n";

    Statistics s;
    int day, month, year;
    sscanf(today.c_str(), "%d_%d_%d", &day, &month, &year);
    MonthlyRevenue thisMonth = GetMonthlyRevenue(month, year);
    if (ComputeStatistics(DEFAULT_ADMIN_USERNAME, s) != AdminError::OK || thisMonth.revenue <= 0) {
        cerr << "Lỗi: thiếu tài khoản admin hoặc không có giao dịch trong tháng này\n";
        return 1;
    }
    cout << transactions.size() << " giao dịch từ " << transactions.front().date << " đến " << today
         << "; doanh thu " << s.totalRevenue << " đồng, tháng này " << thisMonth.revenue << " đồng.\n";
    cout << "Admin: " << DEFAULT_ADMIN_USERNAME << " / " << DEFAULT_ADMIN_PASSWORD
         << ". Mật khẩu các tài khoản khác = mã đăng nhập (NV001, KH000001, ...).\n";
    return 0;
}
