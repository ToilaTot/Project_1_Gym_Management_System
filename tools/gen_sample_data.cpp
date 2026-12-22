// Sinh dữ liệu mẫu (40 khách) vào data/, ghi qua đúng các hàm core để
// prefixSum, counters, accounts, hàng đợi khớp nhau. Chạy từ thư mục gốc dự án:
//     build\gen_sample_data.exe
// Xóa mọi file trong data/ TRỪ gym_packages.txt và exercises.txt (hai file soạn tay),
// rồi tạo lại khách, tài khoản, yêu cầu gia hạn, prefix_sum.txt, counters.txt.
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

#include "customers.h"
#include "date_utils.h"
#include "globals.h"
#include "registrations.h"
#include "renewal.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

const int MIN_SOON = 3;          // số thẻ sắp hết hạn tối thiểu ở mỗi ngày trong khoảng rải
const int SPREAD_CARDS = 33;     // số thẻ rải hạn, cứ 8 ngày có 3 thẻ -> khoảng 88 ngày
const int TOTAL = 40;

struct Plan {
    string pkg;
    int daysAgo;        // đăng ký cách hôm nay bao nhiêu ngày
    int left;           // số ngày còn lại của thẻ, âm = đã hết hạn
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

int main() {
    // 1. Dọn data/ (giữ hai file soạn tay), rồi nạp gói tập, bài tập, tạo nhân viên NV001.
    fs::create_directories(dataDir);
    for (auto& e : fs::directory_iterator(dataDir)) {
        string f = e.path().filename().string();
        if (f != "gym_packages.txt" && f != "exercises.txt") fs::remove(e.path());
    }
    LoadAll();                       // today = hôm nay thật, staffCounter = 1 (NV001)
    if (gymPackages.empty()) { cerr << "Thiếu data/gym_packages.txt\n"; return 1; }
    const string realToday = today;
    const int T = ConvertToDays(realToday);
    prefixSum.clear();               // dựng lại từ đầu, đăng ký theo thứ tự thời gian

    // 2. Lịch đăng ký. Hạn = đăng ký + durationDays nên daysLeft = durationDays - daysAgo.
    vector<Plan> plans;
    auto AddPlan = [&](const string& id, int left) {
        plans.push_back({id, gymPackages.at(id).durationDays - left, left});
    };
    mt19937 rng(2026);
    vector<string> pkgIDs;
    for (auto& kv : gymPackages) pkgIDs.push_back(kv.first);
    sort(pkgIDs.begin(), pkgIDs.end());
    // Đã hết hạn.
    AddPlan("1M", -1);
    AddPlan("1M", -15);              // được gia hạn trực tiếp ở bước 5
    AddPlan("1M", -30);
    AddPlan("3M", -10);
    // Rải hạn: còn 0, 3, 6, 8, 11, 14, 16... ngày, nên 8 ngày liên tiếp nào (còn 0..7) cũng có 3 thẻ.
    for (int k = 0; k < SPREAD_CARDS; k++) {
        int left = k / 3 * 8 + k % 3 * 3;
        // Hai thẻ đăng ký sớm nhất, nên nằm đầu bảng khách: KH000001 (còn 3 ngày), KH000002 (còn 6 ngày).
        if (k == 1 || k == 2) { AddPlan("12M", left); continue; }
        string id;
        do id = pkgIDs[rng() % pkgIDs.size()];
        while (gymPackages[id].durationDays < left);      // không đăng ký ở tương lai
        AddPlan(id, left);
    }
    // Còn hạn dài.
    while ((int)plans.size() < TOTAL) AddPlan("12M", 120 + (int)(rng() % 240));
    stable_sort(plans.begin(), plans.end(),
                [](const Plan& a, const Plan& b) { return a.daysAgo > b.daysAgo; });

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

    // 4. Thêm khách theo thứ tự thời gian: đặt today = ngày đăng ký rồi gọi AddCustomer
    //    (RenewPackage tính hạn từ ngày đó; AddRegistration tăng prefixSum của ngày đó).
    vector<string> ids;
    for (size_t i = 0; i < plans.size(); i++) {
        today = ToDateString(T - plans[i].daysAgo);
        string phone;
        if (i % 9 != 4) {            // vài khách không có SĐT
            char buf[16];
            snprintf(buf, sizeof(buf), "09%08d", (int)(rng() % 100000000));
            phone = buf;
        }
        if (!AddCustomer(MakeName(), phone, plans[i].pkg)) { cerr << "AddCustomer lỗi\n"; return 1; }
        char id[16];
        snprintf(id, sizeof(id), "KH%06d", customerCounter);
        ids.push_back(id);
    }
    today = realToday;
    ExtendPrefixSum(T);

    // 5. Hai yêu cầu gia hạn đang chờ (một thẻ sắp hết hạn, một thẻ vừa hết hạn) và một lần gia hạn trực tiếp.
    for (size_t i = 0; i < ids.size(); i++) {
        if (plans[i].left == 6 || plans[i].left == -1) SendRenewRequest(ids[i], "3M");
        if (plans[i].left == -15) RenewPackage(ids[i], "1M");
    }

    // 6. Ghi file và tự kiểm tra bằng cách nạp lại.
    SaveAll();
    LoadAll();
    auto soon = CollectExpiringSoon();
    cout << "Đã sinh " << customers.size() << " khách, " << soon.size() << " thẻ sắp hết hạn, "
         << renewQueue.size() << " yêu cầu chờ duyệt.\n";
    int lastOK = T - 1;
    while (CountSoonOn(lastOK + 1) >= MIN_SOON) lastOK++;
    if (lastOK < T) { cerr << "Lỗi: hôm nay có ít hơn " << MIN_SOON << " thẻ sắp hết hạn\n"; return 1; }
    cout << "Mỗi ngày từ hôm nay đến " << ToDateString(lastOK) << " đều có ít nhất " << MIN_SOON
         << " thẻ sắp hết hạn; sau đó chạy lại chương trình này.\n";
    cout << "Đăng ký từ " << ToDateString(T - plans.front().daysAgo) << " đến " << today << ": "
         << ComputeRegistered(ToDateString(T - plans.front().daysAgo), today).count << " khách\n";
    cout << "Mật khẩu mặc định của mỗi tài khoản = mã đăng nhập (NV001, KH000001, ...).\n";
    return 0;
}
