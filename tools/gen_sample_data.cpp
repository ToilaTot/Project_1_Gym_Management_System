// Sinh dữ liệu mẫu (khoảng 30 khách) vào data/, ghi qua đúng các hàm core để
// prefixSum, counters, accounts, hàng đợi khớp nhau. Chạy từ thư mục gốc dự án:
//     build\gen_sample_data.exe
// Xóa mọi file trong data/ TRỪ gym_packages.txt và exercises.txt (hai file soạn tay),
// rồi tạo lại khách, tài khoản, yêu cầu gia hạn, prefix_sum.txt, counters.txt.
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

struct Plan {
    string pkg;
    int daysAgo;        // đăng ký cách hôm nay bao nhiêu ngày
    string note;
};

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
    vector<Plan> plans = {
        // sắp hết hạn (còn 0..7 ngày)
        {"1M", 30, "còn 0 ngày"}, {"1M", 27, "còn 3 ngày"}, {"1M", 24, "còn 6 ngày"},
        {"1M", 23, "còn 7 ngày"}, {"3M", 85, "còn 5 ngày"}, {"6M", 175, "còn 5 ngày"},
        // đã hết hạn
        {"1M", 31, "hết hạn 1 ngày"}, {"1M", 45, "hết hạn 15 ngày"},
        {"1M", 60, "hết hạn 30 ngày"}, {"3M", 100, "hết hạn 10 ngày"},
        // còn đúng 8 ngày: chưa tới ngưỡng cảnh báo
        {"1M", 22, "còn 8 ngày"},
    };
    mt19937 rng(2026);
    vector<string> pkgIDs;
    for (auto& kv : gymPackages) pkgIDs.push_back(kv.first);
    sort(pkgIDs.begin(), pkgIDs.end());
    while (plans.size() < 30) {      // khách còn hạn dài, ngày đăng ký rải trong ~110 ngày
        const string& id = pkgIDs[rng() % pkgIDs.size()];
        int dur = gymPackages[id].durationDays;
        int maxAgo = min(110, dur - 9);          // còn ít nhất 9 ngày: không thành "sắp hết hạn"
        if (maxAgo < 0) continue;
        plans.push_back({id, (int)(rng() % (maxAgo + 1)), "còn hạn"});
    }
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
    vector<string> ids, notes;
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
        notes.push_back(plans[i].note);
    }
    today = realToday;
    ExtendPrefixSum(T);

    // 5. Hai yêu cầu gia hạn đang chờ (từ khách sắp hết hạn) và một lần gia hạn trực tiếp.
    int queued = 0;
    for (size_t i = 0; i < ids.size() && queued < 2; i++)
        if (notes[i] == "còn 3 ngày" || notes[i] == "hết hạn 1 ngày")
            if (SendRenewRequest(ids[i], "3M")) queued++;
    for (size_t i = 0; i < ids.size(); i++)
        if (notes[i] == "hết hạn 15 ngày") { RenewPackage(ids[i], "1M"); notes[i] = "đã gia hạn hôm nay"; }

    // 6. Ghi file và tự kiểm tra bằng cách nạp lại.
    SaveAll();
    LoadAll();
    auto soon = CollectExpiringSoon();
    cout << "Đã sinh " << customers.size() << " khách, " << soon.size() << " thẻ sắp hết hạn, "
         << renewQueue.size() << " yêu cầu chờ duyệt.\n";
    cout << "Đăng ký từ " << ToDateString(T - plans.front().daysAgo) << " đến " << today << ": "
         << ComputeRegistered(ToDateString(T - plans.front().daysAgo), today).count << " khách\n";
    cout << "Mật khẩu mặc định của mỗi tài khoản = mã đăng nhập (NV001, KH000001, ...).\n";
    return 0;
}
