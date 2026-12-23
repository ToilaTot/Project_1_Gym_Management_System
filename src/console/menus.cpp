#include "menus.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "accounts.h"
#include "auth.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "input.h"
#include "packages.h"
#include "customers.h"
#include "registrations.h"
#include "renewal.h"
#include "statistics.h"
#include "storage.h"

using namespace std;

void PrintCustomer(const Customer& c) {
    cout << c.customerID << " | " << c.name
         << " | SĐT: " << (c.phone.empty() ? "(không có)" : c.phone)
         << " | Đăng ký: " << c.registerDate
         << " | Hết hạn: " << c.expiryDate << "\n";
}

void PrintSoon(const Customer& c, int daysLeft) {
    cout << c.customerID << " | " << c.name
         << " | SĐT: " << (c.phone.empty() ? "(không có)" : c.phone)
         << " | Hết hạn: " << c.expiryDate << " | ";
    if (daysLeft == 0) cout << "hết hạn hôm nay\n";
    else cout << "còn " << daysLeft << " ngày\n";
}

int ListExpiringSoon() {
    vector<pair<string, int>> soon = CollectExpiringSoon();
    if (soon.empty()) {
        cout << "Không có thẻ nào sắp hết hạn trong 7 ngày tới.\n";
        return 0;
    }
    cout << "Thẻ sắp hết hạn trong 7 ngày tới (" << soon.size() << " khách):\n";
    for (const auto& s : soon) PrintSoon(customers.at(s.first), s.second);
    return (int)soon.size();
}

void ListGymPackages() {
    vector<GymPackage> list = GetGymPackages();
    if (list.empty()) {
        cout << "Chưa có gói tập nào.\n";
        return;
    }
    cout << "Các gói tập:\n";
    for (const GymPackage& p : list)
        cout << "  " << p.ID << " | " << p.name << " | " << p.durationDays
             << " ngày | " << p.price << " VNĐ\n";
}

void ListExercises() {
    if (exercises.empty()) {
        cout << "Chưa có bài tập nào.\n";
        return;
    }
    cout << "Danh sách bài tập (" << exercises.size() << " bài):\n";
    for (const Exercise& e : exercises)
        cout << "  " << e.name << " | MET: " << e.MET << " | " << e.hours << " giờ ("
             << lround(e.hours * 60) << " phút)\n";
}

int CountRegistered(const string& A, const string& B) {
    RegisteredCount r = ComputeRegistered(A, B);
    if (r.badStart) cout << "Ngày bắt đầu không hợp lệ\n";
    if (r.badEnd) cout << "Ngày kết thúc chỉ được tính đến ngày hôm nay\n";
    if (r.badOrder) cout << "Ngày nhập vào không hợp lệ\n";
    return r.count;
}

namespace {

// Đệm khoảng trắng bên phải theo số ký tự (không phải số byte), để tên có dấu UTF-8 vẫn thẳng cột.
string Pad(const string& s, size_t width) {
    size_t chars = 0;
    for (unsigned char ch : s) if ((ch & 0xC0) != 0x80) chars++;
    return chars >= width ? s : s + string(width - chars, ' ');
}

void PrintToHop(const KetQuaGoiY& ketQua, size_t k) {
    const ToHopBaiTap& toHop = ketQua.cacToHop[k];
    size_t width = 24;
    for (const BaiTrongToHop& b : toHop.cacBai) width = max(width, b.ten.size() + 2);
    cout << "\nTổ hợp " << k + 1 << "/" << ketQua.cacToHop.size() << "\n";
    cout << Pad("Tên bài", width) << Pad("Phút", 8) << "Calo\n";
    cout << string(width + 14, '-') << "\n";
    for (const BaiTrongToHop& b : toHop.cacBai)
        cout << Pad(b.ten, width) << Pad(to_string(b.phut), 8) << b.calo << "\n";
    cout << string(width + 14, '-') << "\n";
    cout << Pad("Tổng", width) << Pad(to_string(toHop.tongPhut), 8) << toHop.tongCalo << "\n";
}

}  // namespace

void ReviewNextRequest() {
    string customerID, gymPackageID;
    RequestStatus status = PeekNextRequest(customerID, gymPackageID);
    if (status == RequestStatus::EMPTY) {
        cout << "Không có yêu cầu gia hạn nào đang chờ.\n";
        return;
    }
    cout << "Còn " << renewQueue.size() << " yêu cầu đang chờ. Yêu cầu đầu tiên:\n";
    if (status == RequestStatus::CUSTOMER_DELETED) {
        cout << "Khách " << customerID << " đã bị xóa, yêu cầu (gói " << gymPackageID
             << ") được bỏ khỏi hàng đợi.\n";
        ProcessNextRequest(false);
        return;
    }

    const Customer& c = customers.at(customerID);
    PrintCustomer(c);
    auto pit = gymPackages.find(gymPackageID);
    if (pit != gymPackages.end()) {
        int base = max(ConvertToDays(c.expiryDate), ConvertToDays(today));
        cout << "Xin gia hạn gói " << pit->second.ID << " (" << pit->second.name << ", "
             << pit->second.durationDays << " ngày, " << pit->second.price << " VNĐ)."
             << " Nếu đồng ý, hạn mới: " << ToDateString(base + pit->second.durationDays) << "\n";
    } else {
        cout << "Xin gia hạn gói " << gymPackageID << " (gói này không còn tồn tại).\n";
    }

    string answer;
    while (true) {
        answer = ReadLine("Đồng ý gia hạn? (y = đồng ý, n = từ chối, 0 = quay lại): ", true);
        if (answer == "y" || answer == "Y" || answer == "n" || answer == "N") break;
        cout << "Hãy nhập y, n hoặc 0.\n";
    }
    bool approve = (answer == "y" || answer == "Y");
    bool renewed = ProcessNextRequest(approve);
    if (!approve) cout << "Đã từ chối yêu cầu.\n";
    else if (renewed) cout << "Đã gia hạn. Hạn mới: " << customers.at(customerID).expiryDate << "\n";
    else cout << "Không gia hạn được (gói không tồn tại), yêu cầu đã được bỏ.\n";
}

bool Login(string& username) {
    string id, password;
    try {
        id = ReadLine("Mã đăng nhập: ", true);
        password = ReadLine("Mật khẩu: ", true);
    } catch (const InputCancelled&) {
        cout << "Đã hủy, quay về màn hình chính.\n";
        return false;
    }
    Role role;
    LoginResult result = CheckLogin(id, password, role);
    if (result == LoginResult::LOCKED) {
        cout << "Tài khoản đã bị khóa. Liên hệ quản trị viên để mở khóa.\n";
        return false;
    }
    if (result != LoginResult::OK) {
        cout << "Sai mã hoặc mật khẩu.\n";
        return false;
    }
    username = id;
    return true;
}

bool ChangePassword(const string& username) {
    string oldPassword = ReadLine("Mật khẩu cũ: ", true);
    string newPassword = ReadLine("Mật khẩu mới: ", true);
    if (!IsValidPassword(newPassword)) {
        cout << "Mật khẩu mới không được rỗng và không chứa '|'.\n";
        return false;
    }
    if (ReadLine("Nhập lại mật khẩu mới: ", true) != newPassword) {
        cout << "Hai lần nhập không khớp.\n";
        return false;
    }
    if (!SetPassword(username, oldPassword, newPassword)) {
        cout << "Mật khẩu cũ sai.\n";
        return false;
    }
    cout << "Đã đổi mật khẩu.\n";
    return true;
}

// ---------------- Nhóm 9: menu ----------------

namespace {

bool AskYesNo(const string& prompt) {
    while (true) {
        string a = ReadLine(prompt, true);
        if (a == "y" || a == "Y") return true;
        if (a == "n" || a == "N") return false;
        cout << "Hãy nhập y, n hoặc 0.\n";
    }
}

// Đọc số > 0, hỏi lại nếu không.
double ReadPositive(const string& prompt) {
    while (true) {
        double v = ReadDouble(prompt, true);
        if (v > 0) return v;
        cout << "Giá trị phải lớn hơn 0.\n";
    }
}

// 1500000 -> "1.500.000 VNĐ".
string Money(long long amount) {
    string s = to_string(amount);
    for (int i = (int)s.size() - 3; i > (amount < 0 ? 1 : 0); i -= 3) s.insert(i, ".");
    return s + " VNĐ";
}

void DoAddCustomer() {
    if (!renewQueueOpen) { cout << QUEUE_CLOSED_CUSTOMER_TEXT << "\n"; return; }
    string name = ReadLine("Họ tên: ", true);
    if (name.empty()) { cout << "Họ tên không được rỗng.\n"; return; }
    string phone = ReadLine("SĐT (có thể để trống): ", true);
    ListGymPackages();
    string pkg = ReadLine("Mã gói tập: ", true);
    if (!gymPackages.count(pkg)) { cout << "Gói tập không tồn tại.\n"; return; }
    if (!AddCustomer(name, phone, pkg)) {
        cout << "Họ tên hoặc SĐT không được chứa '|' hay xuống dòng.\n";
        return;
    }
    string id = "KH" + string(6 - to_string(customerCounter).size(), '0') + to_string(customerCounter);
    cout << "Đã thêm khách " << id << " (mật khẩu mặc định: " << id << ").\n";
    PrintCustomer(customers.at(id));
}

void DoRemoveCustomer() {
    string id = ReadLine("Mã khách cần xóa: ", true);
    Customer* c = FindCustomer(id);
    if (!c) { cout << "Không có khách " << id << ".\n"; return; }
    PrintCustomer(*c);
    if (!AskYesNo("Xóa khách này cùng tài khoản? (y/n): ")) { cout << "Đã hủy.\n"; return; }
    RemoveCustomer(id);
    cout << "Đã xóa.\n";
}

void DoUpdateCustomer() {
    string id = ReadLine("Mã khách cần sửa: ", true);
    Customer* c = FindCustomer(id);
    if (!c) { cout << "Không có khách " << id << ".\n"; return; }
    PrintCustomer(*c);
    string name = ReadLine("Họ tên mới (để trống = giữ nguyên): ", true);
    string phone = ReadLine("SĐT mới (để trống = giữ nguyên): ", true);
    if (!UpdateCustomer(id, name, phone)) {
        cout << "Họ tên hoặc SĐT không được chứa '|' hay xuống dòng.\n";
        return;
    }
    cout << "Đã cập nhật: ";
    PrintCustomer(*FindCustomer(id));
}

void DoFindCustomer() {
    string id = ReadLine("Mã khách: ", true);
    Customer* c = FindCustomer(id);
    if (c) PrintCustomer(*c);
    else cout << "Không có khách " << id << ".\n";
}

void DoCountRegistered() {
    string a = ReadDate("Từ ngày (d_m_y): ", true);
    string b = ReadDate("Đến ngày (d_m_y): ", true);
    int n = CountRegistered(a, b);
    if (n >= 0) cout << "Số khách đăng ký từ " << a << " đến " << b << ": " << n << "\n";
}

void DoDirectRenew() {
    if (!renewQueueOpen) { cout << QUEUE_CLOSED_RENEW_TEXT << "\n"; return; }
    string id = ReadLine("Mã khách cần gia hạn: ", true);
    Customer* c = FindCustomer(id);
    if (!c) { cout << "Không có khách " << id << ".\n"; return; }
    ListGymPackages();
    string pkg = ReadLine("Mã gói tập: ", true);
    if (!RenewPackage(id, pkg)) { cout << "Gói tập không tồn tại.\n"; return; }
    cout << "Đã gia hạn. Hạn mới: " << c->expiryDate << "\n";
}

}  // namespace

void ViewMyInfo(const string& customerID) {
    Customer* c = FindCustomer(customerID);
    if (!c) { cout << "Không tìm thấy thông tin.\n"; return; }
    int left = DaysLeft(*c);
    string status = left > 0    ? "Còn " + to_string(left) + " ngày"
                    : left == 0 ? "Hết hạn hôm nay"
                                : "Đã hết hạn " + to_string(-left) + " ngày";
    auto row = [](const string& caption, const string& value) {
        cout << "  " << Pad(caption, 20) << value << "\n";
    };
    cout << "THÔNG TIN HỘI VIÊN\n";
    row("Mã hội viên", c->customerID);
    row("Họ tên", c->name);
    row("SĐT", c->phone.empty() ? "(không có)" : c->phone);
    row("Ngày đăng ký", c->registerDate);
    cout << "\nTHẺ TẬP CỦA TÔI\n";
    row("Ngày hết hạn thẻ", c->expiryDate);
    row("Số ngày còn lại", status);
}

void ExerciseMenu(const string& actorID) {
    if (!IsAdmin(actorID)) { ListExercises(); return; }   // nhân viên chỉ được xem
    while (true) {
        cout << "\n--- Quản lý bài tập ---\n"
                "1. Xem danh sách\n2. Thêm bài tập\n3. Sửa bài tập\n4. Xóa bài tập\n0. Quay lại\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        if (ch == 1) { ListExercises(); continue; }
        if (ch < 1 || ch > 4) { cout << "Lựa chọn không hợp lệ.\n"; continue; }
        string name = ReadLine("Tên bài tập: ", true);
        if (ch == 4) {
            if (FindExercise(name) < 0) { cout << "Không có bài tập này.\n"; continue; }
            if (!AskYesNo("Xóa bài tập \"" + name + "\"? (y/n): ")) { cout << "Không xóa.\n"; continue; }
            AdminError error = RemoveExercise(actorID, name);
            cout << (error == AdminError::OK ? "Đã xóa." : AdminErrorText(error)) << "\n";
            continue;
        }
        if (ch == 3 && FindExercise(name) < 0) { cout << "Không có bài tập này.\n"; continue; }
        if (ch == 2 && (int)exercises.size() >= MAX_EXERCISES) {
            cout << "Đã đủ " << MAX_EXERCISES << " bài tập, hãy xóa bớt trước khi thêm.\n";
            continue;
        }
        string newName = name;
        if (ch == 3) {
            string typed = ReadLine("Tên mới (Enter = giữ nguyên): ", true);
            if (!typed.empty()) newName = typed;
        }
        double met = ReadDouble("MET (0 < MET <= 30): ", true);
        double hours = ReadDouble("Thời lượng (giờ, 0 < giờ <= 24): ", true);
        AdminError error = ch == 2 ? AddExercise(actorID, name, met, hours)
                                   : UpdateExercise(actorID, name, newName, met, hours);
        if (error == AdminError::OK) cout << (ch == 2 ? "Đã thêm.\n" : "Đã cập nhật.\n");
        else cout << AdminErrorText(error) << "\n";
    }
}

void SuggestExercises() {
    double weight = ReadPositive("Cân nặng (kg): ");
    int sMinutes;
    while (true) {
        sMinutes = ReadInt("Tổng thời gian tập (phút, 0 = quay lại): ", true);
        if (sMinutes >= 1 && sMinutes <= MAX_SESSION_MINUTES) break;
        cout << "Thời gian phải từ 1 đến " << MAX_SESSION_MINUTES << " phút.\n";
    }

    KetQuaGoiY ketQua;
    switch (GoiYBaiTap(weight, sMinutes, ketQua)) {
        case LoiGoiY::OK: break;
        case LoiGoiY::QUA_NHIEU_BAI:
            cout << "Danh sách có hơn " << MAX_EXERCISES << " bài tập, chưa gợi ý được.\n";
            return;
        default:
            cout << "Thời lượng hoặc cân nặng không hợp lệ.\n";
            return;
    }
    size_t soToHop = ketQua.cacToHop.size();
    if (soToHop == 0) {
        cout << "Không tìm được bài tập nào trong " << sMinutes << " phút.\n";
        return;
    }

    cout << "Tìm được " << soToHop << " tổ hợp bài tập (" << ketQua.caloLonNhat << " kcal)\n";
    size_t k = 0;
    PrintToHop(ketQua, k);
    if (soToHop < 2) return;
    while (true) {
        // "0" ném InputCancelled, StaffMenu / MemberMenu bắt và quay về menu.
        string answer = ReadLine("k = hiển thị kết quả khác, 0 = quay lại: ", true);
        if (answer == "k" || answer == "K") {
            k = (k + 1) % soToHop;
            PrintToHop(ketQua, k);
        } else {
            cout << "Hãy nhập k hoặc 0.\n";
        }
    }
}

// ---------------- Menu riêng của admin ----------------

namespace {

void PrintAccounts(const vector<AccountInfo>& list) {
    cout << Pad("Tên đăng nhập", 18) << Pad("Họ tên", 28) << Pad("Vai trò", 16) << "Trạng thái\n";
    cout << string(72, '-') << "\n";
    for (const AccountInfo& a : list)
        cout << Pad(a.username, 17) << ' ' << Pad(a.name, 27) << ' '
             << Pad(a.role == Role::ADMIN ? "Quản trị viên" : "Nhân viên", 16)
             << (a.locked ? "Đã khóa" : "Hoạt động") << "\n";
}

void DoAddAccount(const string& actorID) {
    int r = ReadInt("Vai trò (1 = nhân viên, 2 = quản trị viên): ", true);
    if (r != 1 && r != 2) { cout << "Lựa chọn không hợp lệ.\n"; return; }
    Role role = r == 2 ? Role::ADMIN : Role::STAFF;
    string name = ReadLine("Họ tên: ", true);
    string username = ReadLine(role == Role::STAFF ? "Tên đăng nhập (Enter = cấp mã NV tự động): "
                                                   : "Tên đăng nhập: ", true);
    string created;
    AdminError error = AddAccount(actorID, role, name, username, created);
    if (error != AdminError::OK) { cout << AdminErrorText(error) << "\n"; return; }
    cout << "Đã tạo tài khoản " << created << " (mật khẩu ban đầu: " << created << ").\n";
}

// ch: 3 = khóa, 4 = mở khóa, 5 = xóa, 6 = đặt lại mật khẩu.
void DoAccountAction(const string& actorID, int ch, const vector<AccountInfo>& list) {
    string username = ReadLine("Tên đăng nhập: ", true);
    auto it = find_if(list.begin(), list.end(),
                      [&](const AccountInfo& a) { return a.username == username; });
    if (it == list.end()) { cout << "Không có tài khoản " << username << ".\n"; return; }
    string who = username + " (" + it->name + ")";

    AdminError error;
    string done;
    if (ch == 3) {
        if (!AskYesNo("Khóa tài khoản " + who + "? (y/n): ")) { cout << "Không khóa.\n"; return; }
        error = SetAccountLocked(actorID, username, true);
        done = "Đã khóa tài khoản ";
    } else if (ch == 4) {
        error = SetAccountLocked(actorID, username, false);
        done = "Đã mở khóa tài khoản ";
    } else if (ch == 5) {
        if (!AskYesNo("Xóa tài khoản " + who + "? (y/n): ")) { cout << "Không xóa.\n"; return; }
        error = RemoveAccount(actorID, username);
        done = "Đã xóa tài khoản ";
    } else {
        if (!AskYesNo("Đặt lại mật khẩu của " + who + "? (y/n): ")) { cout << "Không đặt lại.\n"; return; }
        error = ResetPassword(actorID, username);
        done = "Đã đặt lại mật khẩu (= tên đăng nhập) cho ";
    }
    if (error == AdminError::OK) cout << done << username << ".\n";
    else cout << AdminErrorText(error) << "\n";
}

// Đọc số nguyên; dòng trống thì giữ current.
int ReadIntOrKeep(const string& prompt, int current) {
    while (true) {
        string line = ReadLine(prompt + " (Enter = giữ " + to_string(current) + "): ", true);
        if (line.empty()) return current;
        try {
            size_t pos = 0;
            int value = stoi(line, &pos);
            if (pos == line.size()) return value;
        } catch (const logic_error&) {   // invalid_argument, out_of_range
        }
        cout << "Giá trị không hợp lệ, hãy nhập một số nguyên.\n";
    }
}

void DoAddPackage(const string& actorID) {
    string ID = ReadLine("Mã gói: ", true);
    if (gymPackages.count(ID)) { cout << AdminErrorText(AdminError::DUPLICATE_ID) << "\n"; return; }
    string name = ReadLine("Tên gói: ", true);
    int days = ReadInt("Thời hạn (ngày): ", true);
    int price = ReadInt("Giá (VNĐ): ", true);
    AdminError error = AddPackage(actorID, ID, name, days, price);
    cout << (error == AdminError::OK ? "Đã thêm gói." : AdminErrorText(error)) << "\n";
}

void DoUpdatePackage(const string& actorID) {
    string ID = ReadLine("Mã gói cần sửa: ", true);
    auto it = gymPackages.find(ID);
    if (it == gymPackages.end()) { cout << "Không có gói " << ID << ".\n"; return; }
    GymPackage p = it->second;
    string name = ReadLine("Tên mới (Enter = giữ \"" + p.name + "\"): ", true);
    if (name.empty()) name = p.name;
    int days = ReadIntOrKeep("Thời hạn (ngày)", p.durationDays);
    int price = ReadIntOrKeep("Giá (VNĐ)", p.price);
    AdminError error = UpdatePackage(actorID, ID, name, days, price);
    if (error == AdminError::OK) cout << "Đã cập nhật gói.\n";
    else if (error == AdminError::PACKAGE_IN_REQUEST) cout << PackageChangeBlockedText(ID) << "\n";
    else cout << AdminErrorText(error) << "\n";
}

void DoRemovePackage(const string& actorID) {
    string ID = ReadLine("Mã gói cần xóa: ", true);
    auto it = gymPackages.find(ID);
    if (it == gymPackages.end()) { cout << "Không có gói " << ID << ".\n"; return; }
    if (!AskYesNo("Xóa gói " + ID + " (" + it->second.name + ")? (y/n): ")) { cout << "Không xóa.\n"; return; }
    AdminError error = RemovePackage(actorID, ID);
    cout << (error == AdminError::OK ? "Đã xóa gói." : AdminErrorText(error)) << "\n";
}

}  // namespace

void AccountMenu(const string& actorID) {
    while (true) {
        vector<AccountInfo> list;
        AdminError error = ListAccounts(actorID, list);
        if (error != AdminError::OK) { cout << AdminErrorText(error) << "\n"; return; }
        cout << "\n--- Quản lý tài khoản ---\n"
                "1. Xem danh sách\n2. Thêm tài khoản\n3. Khóa tài khoản\n4. Mở khóa tài khoản\n"
                "5. Xóa tài khoản\n6. Đặt lại mật khẩu\n0. Quay lại\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        if (ch == 1) PrintAccounts(list);
        else if (ch == 2) DoAddAccount(actorID);
        else if (ch >= 3 && ch <= 6) DoAccountAction(actorID, ch, list);
        else cout << "Lựa chọn không hợp lệ.\n";
    }
}

void PackageMenu(const string& actorID) {
    if (!IsAdmin(actorID)) { cout << AdminErrorText(AdminError::NO_PERMISSION) << "\n"; return; }
    while (true) {
        cout << "\n--- Quản lý gói tập ---\n"
                "1. Xem danh sách\n2. Thêm gói\n3. Sửa gói\n4. Xóa gói\n0. Quay lại\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        if (ch == 1) ListGymPackages();
        else if (ch == 2) DoAddPackage(actorID);
        else if (ch == 3) DoUpdatePackage(actorID);
        else if (ch == 4) DoRemovePackage(actorID);
        else cout << "Lựa chọn không hợp lệ.\n";
    }
}

namespace {

// Hỏi tháng và năm đến khi hợp lệ (0 = quay lại), in doanh thu và số lượt mua của tháng đó.
void DoMonthlyRevenue() {
    int month, year;
    while (true) {
        month = ReadInt("Tháng (1-12): ", true);
        while (month < 1 || month > 12) {
            cout << "Tháng phải từ 1 đến 12.\n";
            month = ReadInt("Tháng (1-12): ", true);
        }
        year = ReadInt("Năm: ", true);
        while (year < MIN_REVENUE_YEAR) {
            cout << "Năm không được trước " << MIN_REVENUE_YEAR << ".\n";
            year = ReadInt("Năm: ", true);
        }
        if (IsValidRevenueMonth(month, year)) break;
        cout << "Không xem được tháng sau tháng hiện tại, hãy nhập lại.\n";
    }
    MonthlyRevenue r = GetMonthlyRevenue(month, year);
    cout << "Doanh thu tháng " << month << "/" << year << ": " << Money(r.revenue) << "\n"
         << "Số lượt mua trong tháng: " << r.sales << "\n";
}

}  // namespace

void ShowStatistics(const string& actorID) {
    Statistics s;
    AdminError error = ComputeStatistics(actorID, s);
    if (error != AdminError::OK) { cout << AdminErrorText(error) << "\n"; return; }
    cout << "\n--- Thống kê ---\n"
         << "Tổng số hội viên: " << s.totalMembers << "\n"
         << "Doanh thu tổng: " << Money(s.totalRevenue) << "\n\n";
    cout << Pad("Mã", 8) << Pad("Tên gói", 34) << Pad("Hội viên", 10)
         << Pad("Lượt mua", 10) << "Doanh thu\n";
    cout << string(81, '-') << "\n";
    for (const PackageStats& p : s.packages)
        cout << Pad(p.gymPackageID.empty() ? "-" : p.gymPackageID, 7) << ' ' << Pad(p.name, 33) << ' '
             << Pad(to_string(p.members), 10) << Pad(to_string(p.sales), 10)
             << Money(p.revenue) << "\n";
    while (true) {
        cout << "\n1. Doanh thu theo tháng\n0. Quay lại\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        if (ch == 1) DoMonthlyRevenue();
        else cout << "Lựa chọn không hợp lệ.\n";
    }
}

void QueueMenu(const string& actorID) {
    if (!IsAdmin(actorID)) { cout << AdminErrorText(AdminError::NO_PERMISSION) << "\n"; return; }
    cout << "\n--- Hàng đợi gia hạn ---\n" << QueueStatusText() << "\n";
    bool open = !renewQueueOpen;
    if (open) cout << "Mở lại thì hội viên gửi được yêu cầu, gia hạn trực tiếp và thêm khách mới được.\n";
    else cout << "Khi đóng: hội viên không gửi được yêu cầu mới, không gia hạn trực tiếp và không thêm khách "
                 "mới được.\nCác yêu cầu đang chờ vẫn duyệt hoặc từ chối được.\n";
    if (!AskYesNo(open ? "Mở hàng đợi? (y/n): " : "Đóng hàng đợi? (y/n): ")) { cout << "Không thay đổi.\n"; return; }
    AdminError error = SetRenewQueueOpen(actorID, open);
    if (error != AdminError::OK) cout << AdminErrorText(error) << "\n";
    else cout << (open ? "Đã mở hàng đợi. " : "Đã đóng hàng đợi. ") << QueueStatusText() << "\n";
}

void StaffMenu(const string& staffID) {
    bool admin = IsAdmin(staffID);
    auto it = staffs.find(staffID);
    cout << "\nXin chào " << (admin ? "quản trị viên " : "nhân viên ")
         << (it != staffs.end() ? it->second.name : staffID) << ".\n";
    if (!renewQueueOpen)
        cout << "*** " << (admin ? QUEUE_CLOSED_ADMIN_TEXT : QUEUE_CLOSED_STAFF_TEXT) << " ***\n";
    while (true) {
        cout << (admin ? "\n=== MENU QUẢN TRỊ ===\n" : "\n=== MENU NHÂN VIÊN ===\n")
             << " 1. Thêm khách hàng\n 2. Xóa khách hàng\n 3. Sửa thông tin khách\n"
                " 4. Tra cứu khách hàng\n 5. Đếm khách đăng ký từ ngày A đến B\n"
                " 6. Thẻ sắp hết hạn\n 7. Duyệt yêu cầu gia hạn\n 8. Gia hạn trực tiếp\n"
             << (admin ? " 9. Quản lý bài tập\n" : " 9. Xem danh sách bài tập\n")
             << "10. Gợi ý bài tập\n11. Đổi mật khẩu\n12. Hiển thị toàn bộ khách hàng\n"
             << (admin ? "13. Quản lý tài khoản\n14. Quản lý gói tập\n15. Thống kê\n16. Đóng/mở hàng đợi gia hạn ["
                             + QueueStatusText() + "]\n"
                       : "")
             << " 0. Đăng xuất\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        try {
        switch (ch) {
            case 1: DoAddCustomer(); break;
            case 2: DoRemoveCustomer(); break;
            case 3: DoUpdateCustomer(); break;
            case 4: DoFindCustomer(); break;
            case 5: DoCountRegistered(); break;
            case 6: ListExpiringSoon(); break;
            case 7: ReviewNextRequest(); break;
            case 8: DoDirectRenew(); break;
            case 9: ExerciseMenu(staffID); break;
            case 10: SuggestExercises(); break;
            case 11: ChangePassword(staffID); break;
            case 12: ListAllCustomers(); break;
            case 13: case 14: case 15: case 16:
                if (!admin) { cout << "Lựa chọn không hợp lệ.\n"; break; }
                if (ch == 13) AccountMenu(staffID);
                else if (ch == 14) PackageMenu(staffID);
                else if (ch == 15) ShowStatistics(staffID);
                else QueueMenu(staffID);
                break;
            default: cout << "Lựa chọn không hợp lệ.\n";
        }
        } catch (const InputCancelled&) {
            cout << "Đã hủy, quay về menu.\n";
        }
    }
}

void MemberMenu(const string& customerID) {
    while (true) {
        cout << "\n=== MENU HỘI VIÊN ===\n"
                "1. Xem thông tin của tôi\n2. Gửi yêu cầu gia hạn\n"
                "3. Gợi ý bài tập\n4. Đổi mật khẩu\n0. Đăng xuất\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        try {
        switch (ch) {
            case 1: ViewMyInfo(customerID); break;
            case 2: {
                bool pending = renewRequests.count(customerID) > 0;
                if (pending) cout << "Bạn đã có yêu cầu đang chờ duyệt.\n";
                if (!renewQueueOpen) cout << QUEUE_CLOSED_REQUEST_TEXT << ".\n";
                if (pending || !renewQueueOpen) break;
                ListGymPackages();
                string pkg = ReadLine("Mã gói muốn gia hạn: ", true);
                if (SendRenewRequest(customerID, pkg)) cout << "Đã gửi yêu cầu, chờ nhân viên duyệt.\n";
                else cout << "Gói tập không tồn tại.\n";
                break;
            }
            case 3: SuggestExercises(); break;
            case 4: ChangePassword(customerID); break;
            default: cout << "Lựa chọn không hợp lệ.\n";
        }
        } catch (const InputCancelled&) {
            cout << "Đã hủy, quay về menu.\n";
        }
    }
}

void MainMenu() {
    while (true) {
        cout << "\n===== QUẢN LÝ PHÒNG GYM (hôm nay: " << today << ") =====\n"
                "1. Đăng nhập\n0. Thoát\n";
        int ch = ReadInt("Chọn: ");
        if (ch == 0) return;
        if (ch != 1) { cout << "Lựa chọn không hợp lệ.\n"; continue; }
        string username;
        if (!Login(username)) continue;
        if (accounts.at(username).role != Role::MEMBER) StaffMenu(username);   // STAFF và ADMIN
        else if (customers.count(username)) MemberMenu(username);
        else cout << "Tài khoản không còn dữ liệu hội viên.\n";
        SaveAll();
        cout << "Đã lưu dữ liệu.\n";
    }
}

int ListAllCustomers() {
    vector<Customer> all = GetAllCustomers();
    if (all.empty()) {
        cout << "Chưa có khách hàng nào\n";
        return 0;
    }
    cout << Pad("Mã", 9) << Pad("Họ tên", 24) << Pad("SĐT", 12)
         << Pad("Đăng ký", 12) << Pad("Hết hạn", 12) << "Trạng thái\n";
    cout << string(80, '-') << "\n";
    for (const Customer& c : all) {
        int left = DaysLeft(c);
        string status = left > 0 ? "còn " + to_string(left) + " ngày"
                      : left == 0 ? "hết hạn hôm nay"
                                  : "hết hạn " + to_string(-left) + " ngày";
        cout << Pad(c.customerID, 9) << Pad(c.name, 24)
             << Pad(c.phone.empty() ? "-" : c.phone, 12)
             << Pad(c.registerDate, 12) << Pad(c.expiryDate, 12) << status << "\n";
    }
    cout << string(80, '-') << "\n";
    cout << "Tổng: " << all.size() << " khách\n";
    return (int)all.size();
}
