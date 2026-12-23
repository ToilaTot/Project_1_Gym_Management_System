#undef NDEBUG
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "accounts.h"
#include "auth.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "menus.h"
#include "packages.h"
#include "registrations.h"
#include "renewal.h"
#include "statistics.h"
#include "storage.h"
#include "test_helpers.h"

using namespace std;
namespace fs = std::filesystem;

static void ClearAll() {
    customers.clear(); staffs.clear(); accounts.clear(); gymPackages.clear();
    exercises.clear(); transactions.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    renewQueueOpen = true;
}

static void FreshDir() {
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);
    ClearAll();
}

static void Write(const string& file, const string& text) {
    ofstream(dataDir + "/" + file, ios::binary) << text;
}

static string Read(const string& file) {
    ifstream in(dataDir + "/" + file);
    return string(istreambuf_iterator<char>(in), {});
}

// ---- accounts.txt: định dạng cũ, trạng thái khóa, đăng nhập ----
static void TestAccountsFile() {
    FreshDir();
    Write("accounts.txt", "NV001|a|STAFF\nKH000001|b|MEMBER\n");     // file cũ: 3 trường
    LoadAccounts();
    assert(accounts.size() == 2 && !accounts["NV001"].locked && !accounts["KH000001"].locked);
    assert(accounts["NV001"].role == Role::STAFF && accounts["KH000001"].role == Role::MEMBER);

    Write("accounts.txt", "boss|p|ADMIN|ACTIVE\nNV001|a|STAFF|LOCKED\nX|c|STAFF|DONG\n");
    ostringstream err;
    streambuf* old = cerr.rdbuf(err.rdbuf());
    LoadAccounts();
    cerr.rdbuf(old);
    assert(accounts.size() == 2 && err.str().find("accounts.txt dòng 3") != string::npos);
    assert(accounts["boss"].role == Role::ADMIN && accounts["NV001"].locked);
    SaveAccounts();
    assert(Read("accounts.txt") == "NV001|a|STAFF|LOCKED\nboss|p|ADMIN|ACTIVE\n");

    Role role = Role::MEMBER;
    assert(CheckLogin("boss", "p", role) == LoginResult::OK && role == Role::ADMIN);
    assert(CheckLogin("NV001", "a", role) == LoginResult::LOCKED);
    assert(CheckLogin("NV001", "sai", role) == LoginResult::WRONG_CREDENTIALS);  // không lộ trạng thái khóa
    assert(IsAdmin("boss") && !IsAdmin("NV001") && !IsAdmin("khongco"));
    accounts["boss"].locked = true;
    assert(!IsAdmin("boss"));                                        // admin bị khóa mất quyền

    // Console: thông báo rõ khi bị khóa
    istringstream in("NV001\na\n");
    ostringstream out;
    streambuf* oi = cin.rdbuf(in.rdbuf());
    streambuf* oo = cout.rdbuf(out.rdbuf());
    string u;
    bool ok = Login(u);
    cin.rdbuf(oi); cout.rdbuf(oo);
    assert(!ok && out.str().find("đã bị khóa") != string::npos);
}

// ---- tài khoản mặc định ----
static void TestDefaultAccounts() {
    FreshDir();
    LoadAll();                                        // dữ liệu mới: NV001 và admin
    assert(accounts.size() == 2 && staffs.size() == 2 && staffCounter == 1);
    Role role;
    assert(CheckLogin("admin", "admin123", role) == LoginResult::OK && role == Role::ADMIN);
    assert(staffs.at("admin").name == "Quản trị viên mặc định");

    accounts.erase("NV001");                          // nhân viên đã xóa không sống lại
    staffs.erase("NV001");
    SaveAll();
    ClearAll();
    LoadAll();
    assert(accounts.size() == 1 && accounts.count("admin"));

    FreshDir();                                       // dữ liệu cũ (chưa có admin): thêm admin
    Write("accounts.txt", "NV001|mk|STAFF\n");
    Write("staffs.txt", "NV001|Cu\n");
    Write("counters.txt", "0 1\n");
    LoadAll();
    assert(accounts.size() == 2 && accounts["NV001"].password == "mk" && accounts.count("admin"));

    FreshDir();                                       // đã có admin khác thì không thêm
    Write("accounts.txt", "boss|p|ADMIN|ACTIVE\n");
    Write("staffs.txt", "boss|Sep\n");
    Write("counters.txt", "0 1\n");
    LoadAll();
    assert(accounts.size() == 1 && !accounts.count("admin"));
}

// ---- quản lý tài khoản: phân quyền và ràng buộc ----
static string AccountsSnapshot() {
    map<string, string> sorted;
    for (const auto& kv : accounts)
        sorted[kv.first] = kv.second.password + to_string((int)kv.second.role) + to_string(kv.second.locked);
    string s;
    for (const auto& kv : sorted) s += kv.first + "=" + kv.second + ";";
    for (const auto& kv : staffs) s += kv.first + ":" + kv.second.name + ";";
    return s + to_string(staffCounter);
}

static void TestPermissions() {
    FreshDir();
    string staff = AddTestStaff("Nhan vien");                       // NV001
    AddTestAdmin();
    accounts["KH000001"] = {"KH000001", "KH000001", Role::MEMBER};
    accounts["khoa"] = {"khoa", "x", Role::ADMIN, true};            // admin đang bị khóa
    exercises = {{"Boi", 6, 0.5}};
    string before = AccountsSnapshot();

    for (const string& actor : {staff, string("KH000001"), string("khoa"), string("khongco"), string()}) {
        vector<AccountInfo> list = {{"x", "x", Role::STAFF, false}};
        string created = "giu nguyen";
        assert(ListAccounts(actor, list) == AdminError::NO_PERMISSION && list.empty());
        assert(AddAccount(actor, Role::STAFF, "Moi", "", created) == AdminError::NO_PERMISSION);
        assert(created == "giu nguyen");
        assert(SetAccountLocked(actor, "admin", true) == AdminError::NO_PERMISSION);
        assert(SetAccountLocked(actor, "khoa", false) == AdminError::NO_PERMISSION);
        assert(RemoveAccount(actor, "admin") == AdminError::NO_PERMISSION);
        assert(ResetPassword(actor, "admin") == AdminError::NO_PERMISSION);
        assert(AddExercise(actor, "Chay", 8, 1) == AdminError::NO_PERMISSION);
        assert(UpdateExercise(actor, "Boi", "Boi", 8, 1) == AdminError::NO_PERMISSION);
        assert(RemoveExercise(actor, "Boi") == AdminError::NO_PERMISSION);
    }
    assert(AccountsSnapshot() == before);
    assert(exercises.size() == 1 && exercises[0].MET == 6);
    assert(AdminErrorText(AdminError::NO_PERMISSION).find("không đủ quyền") != string::npos);
}

static void TestAddAccount() {
    FreshDir();
    AddTestAdmin();
    accounts["KH000001"] = {"KH000001", "KH000001", Role::MEMBER};
    string id;

    assert(AddAccount("admin", Role::STAFF, "Le Ha", "", id) == AdminError::OK && id == "NV001");
    assert(accounts[id].password == "NV001" && accounts[id].role == Role::STAFF && !accounts[id].locked);
    assert(staffs[id].name == "Le Ha");
    assert(AddAccount("admin", Role::STAFF, "Thu Ngan", "thungan", id) == AdminError::OK && id == "thungan");
    assert(AddAccount("admin", Role::ADMIN, "Sep", "sep", id) == AdminError::OK);
    assert(IsAdmin("sep") && accounts["sep"].password == "sep");

    string before = AccountsSnapshot();
    for (const char* bad : {"KH000009", "kh1", "NV010", "nv2", "a b", "a\tb", "a|b", "a\nb", "0"})
        assert(AddAccount("admin", Role::STAFF, "Ten", bad, id) == AdminError::INVALID_USERNAME);
    assert(AddAccount("admin", Role::ADMIN, "Ten", "", id) == AdminError::INVALID_USERNAME);
    for (const char* taken : {"admin", "sep", "thungan"})
        assert(AddAccount("admin", Role::STAFF, "Ten", taken, id) == AdminError::USERNAME_TAKEN);
    for (const char* bad : {"", "   ", "a|b", "a\nb", "0"}) {
        assert(AddAccount("admin", Role::STAFF, bad, "", id) == AdminError::INVALID_NAME);
        assert(AddAccount("admin", Role::ADMIN, bad, "moi", id) == AdminError::INVALID_NAME);
    }
    assert(AddAccount("admin", Role::MEMBER, "Ten", "moi", id) == AdminError::INVALID_VALUES);
    assert(AccountsSnapshot() == before);                  // lỗi thì không tạo gì, không tốn mã

    vector<AccountInfo> list;
    assert(ListAccounts("admin", list) == AdminError::OK && list.size() == 4);   // không có hội viên
    assert(list[0].username == "NV001" && list[0].name == "Le Ha" && list[0].role == Role::STAFF);
    assert(list[1].username == "admin" && list[2].username == "sep" && list[2].role == Role::ADMIN);
    assert(list[3].username == "thungan" && !list[3].locked);
}

static void TestLockRemoveReset() {
    FreshDir();
    string staff = AddTestStaff("Nhan vien");
    AddTestAdmin();
    accounts["KH000001"] = {"KH000001", "KH000001", Role::MEMBER};
    Role role;

    // Chỉ còn một admin: không khóa, không xóa (kể cả chính mình)
    assert(SetAccountLocked("admin", "admin", true) == AdminError::LAST_ADMIN);
    assert(RemoveAccount("admin", "admin") == AdminError::LAST_ADMIN);
    assert(IsAdmin("admin"));

    // Có hai admin: vẫn không tự khóa, tự xóa
    string boss;
    assert(AddAccount("admin", Role::ADMIN, "Sep", "boss", boss) == AdminError::OK);
    assert(SetAccountLocked("admin", "admin", true) == AdminError::SELF_ACTION);
    assert(RemoveAccount("admin", "admin") == AdminError::SELF_ACTION);

    // Khóa admin kia: không đăng nhập được, mất quyền; admin còn lại thành admin cuối cùng
    assert(SetAccountLocked("admin", "boss", true) == AdminError::OK);
    assert(CheckLogin("boss", "boss", role) == LoginResult::LOCKED && !IsAdmin("boss"));
    assert(RemoveAccount("boss", "admin") == AdminError::NO_PERMISSION);
    assert(SetAccountLocked("admin", "admin", true) == AdminError::LAST_ADMIN);
    assert(SetAccountLocked("admin", "boss", false) == AdminError::OK && IsAdmin("boss"));
    assert(RemoveAccount("boss", "admin") == AdminError::OK);      // admin này xóa admin kia
    assert(!accounts.count("admin") && !staffs.count("admin"));
    assert(RemoveAccount("boss", "boss") == AdminError::LAST_ADMIN);

    // Nhân viên: khóa, mở khóa, đặt lại mật khẩu, xóa
    assert(SetAccountLocked("boss", staff, true) == AdminError::OK);
    assert(CheckLogin(staff, staff, role) == LoginResult::LOCKED);
    SaveAccounts();
    LoadAccounts();
    assert(accounts.at(staff).locked);                             // trạng thái khóa được lưu
    assert(SetAccountLocked("boss", staff, false) == AdminError::OK);
    assert(SetPassword(staff, staff, "bimat"));                    // ai cũng tự đổi được mật khẩu
    assert(SetPassword("boss", "boss", "bimat2"));
    assert(ResetPassword("boss", staff) == AdminError::OK);
    assert(CheckLogin(staff, staff, role) == LoginResult::OK);
    assert(RemoveAccount("boss", staff) == AdminError::OK);
    assert(!accounts.count(staff) && !staffs.count(staff));

    // Tài khoản hội viên và tên không tồn tại: ngoài phạm vi quản lý tài khoản
    for (const char* target : {"KH000001", "khongco", staff.c_str()}) {
        assert(SetAccountLocked("boss", target, true) == AdminError::NOT_FOUND);
        assert(SetAccountLocked("boss", target, false) == AdminError::NOT_FOUND);
        assert(RemoveAccount("boss", target) == AdminError::NOT_FOUND);
        assert(ResetPassword("boss", target) == AdminError::NOT_FOUND);
    }
    assert(accounts.count("KH000001") && !accounts["KH000001"].locked);
}

// ---- quản lý bài tập: kiểm tra dữ liệu ----
static void TestExerciseValidation() {
    FreshDir();
    AddTestAdmin();
    assert(AddExercise("admin", "Boi", 6, 0.5) == AdminError::OK);
    assert(AddExercise("admin", "Chay", MAX_MET, MAX_SESSION_HOURS) == AdminError::OK);

    assert(AddExercise("admin", "", 8, 1) == AdminError::INVALID_NAME);
    assert(AddExercise("admin", "a|b", 8, 1) == AdminError::INVALID_NAME);
    assert(AddExercise("admin", "Boi", 8, 1) == AdminError::DUPLICATE_NAME);
    for (double met : {0.0, -1.0, MAX_MET + 0.1, (double)NAN})
        assert(AddExercise("admin", "Moi", met, 1) == AdminError::INVALID_VALUES);
    for (double hours : {0.0, -1.0, 0.001, MAX_SESSION_HOURS + 1})
        assert(AddExercise("admin", "Moi", 8, hours) == AdminError::INVALID_VALUES);

    assert(UpdateExercise("admin", "khongco", "khongco", 8, 1) == AdminError::NOT_FOUND);
    assert(UpdateExercise("admin", "Boi", "", 8, 1) == AdminError::INVALID_NAME);
    assert(UpdateExercise("admin", "Boi", "Chay", 8, 1) == AdminError::DUPLICATE_NAME);
    assert(UpdateExercise("admin", "Boi", "Boi", 0, 1) == AdminError::INVALID_VALUES);
    assert(UpdateExercise("admin", "Boi", "Boi", 8, 0) == AdminError::INVALID_VALUES);
    assert(exercises.size() == 2 && exercises[0].name == "Boi" && exercises[0].MET == 6);
    assert(RemoveExercise("admin", "khongco") == AdminError::NOT_FOUND);

    // Gợi ý dùng ngay danh sách mới sau khi sửa, xóa
    assert(RemoveExercise("admin", "Chay") == AdminError::OK);
    assert(UpdateExercise("admin", "Boi", "Boi ech", 10, 0.5) == AdminError::OK);
    KetQuaGoiY result;
    assert(GoiYBaiTap(60, 60, result) == LoiGoiY::OK && result.caloLonNhat == 300);
    assert(result.cacToHop.size() == 1 && result.cacToHop[0].cacBai[0].ten == "Boi ech");

    for (int i = 1; i < MAX_EXERCISES; i++)
        assert(AddExercise("admin", "bai" + to_string(i), 5, 0.5) == AdminError::OK);
    assert(AddExercise("admin", "thua", 5, 0.5) == AdminError::LIMIT_REACHED);
    assert((int)exercises.size() == MAX_EXERCISES);
}

// ---- quản lý gói tập ----
static void SetupGym() {
    FreshDir();
    today = "16_12_2026";
    ExtendPrefixSum(ConvertToDays(today));
    AddTestAdmin();
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
}

// Khách mua gói ngày date (today tạm lùi về ngày đó); trả mã khách.
static string AddMember(const string& packageID, const string& date) {
    string now = today;
    today = date;
    string id = CreateCustomer("Khach", "", packageID);
    today = now;
    assert(!id.empty());
    return id;
}

static void TestPackages() {
    SetupGym();
    string staff = AddTestStaff("Nhan vien");
    for (const string& actor : {staff, string("khongco")}) {
        assert(AddPackage(actor, "6M", "Sau thang", 180, 1500000) == AdminError::NO_PERMISSION);
        assert(UpdatePackage(actor, "1M", "Moi", 31, 1) == AdminError::NO_PERMISSION);
        assert(RemovePackage(actor, "1M") == AdminError::NO_PERMISSION);
        Statistics s;
        assert(ComputeStatistics(actor, s) == AdminError::NO_PERMISSION);
    }
    assert(gymPackages.size() == 2 && gymPackages["1M"].name == "Goi 1 thang");

    // Kiểm tra dữ liệu
    for (const char* bad : {"", "a b", "a|b", "0"})
        assert(AddPackage("admin", bad, "Ten", 30, 1) == AdminError::INVALID_ID);
    assert(AddPackage("admin", "1M", "Ten", 30, 1) == AdminError::DUPLICATE_ID);
    for (const char* bad : {"", "  ", "a|b", "a\nb", "0"}) {
        assert(AddPackage("admin", "X", bad, 30, 1) == AdminError::INVALID_NAME);
        assert(UpdatePackage("admin", "1M", bad, 30, 1) == AdminError::INVALID_NAME);
    }
    for (int days : {0, -1, MAX_PACKAGE_DAYS + 1}) {
        assert(AddPackage("admin", "X", "Ten", days, 1) == AdminError::INVALID_VALUES);
        assert(UpdatePackage("admin", "1M", "Ten", days, 1) == AdminError::INVALID_VALUES);
    }
    for (int price : {-1, MAX_PACKAGE_PRICE + 1}) {
        assert(AddPackage("admin", "X", "Ten", 30, price) == AdminError::INVALID_VALUES);
        assert(UpdatePackage("admin", "1M", "Ten", 30, price) == AdminError::INVALID_VALUES);
    }
    assert(UpdatePackage("admin", "9M", "Ten", 30, 1) == AdminError::NOT_FOUND);
    assert(RemovePackage("admin", "9M") == AdminError::NOT_FOUND);
    assert(gymPackages.size() == 2 && gymPackages["1M"].price == 300000);

    // Thêm, sửa: lưu ra file theo thời hạn tăng dần và nạp lại được
    assert(AddPackage("admin", "6M", "Sau thang", 180, 1500000) == AdminError::OK);
    assert(AddPackage("admin", "1D", "Tap thu", 1, 0) == AdminError::OK);
    assert(UpdatePackage("admin", "3M", "Quy", 92, 850000) == AdminError::OK);
    SaveGymPackages();
    assert(Read("gym_packages.txt") ==
           "1D|Tap thu|1|0\n1M|Goi 1 thang|30|300000\n3M|Quy|92|850000\n6M|Sau thang|180|1500000\n");
    LoadGymPackages();
    assert(gymPackages.size() == 4 && gymPackages["3M"].durationDays == 92);

    // Không xóa gói đang có hội viên còn hạn (tính theo lần mua gần nhất)
    string active = AddMember("1M", "1_12_2026");        // hạn 31/12, còn hạn
    AddMember("3M", "1_1_2026");                         // đã hết hạn từ lâu
    assert(RemovePackage("admin", "1M") == AdminError::PACKAGE_IN_USE);
    assert(RemovePackage("admin", "3M") == AdminError::OK);      // chỉ hội viên hết hạn dùng
    assert(RenewPackage(active, "6M"));                  // đổi sang 6M: 1M hết người dùng
    assert(RemovePackage("admin", "6M") == AdminError::PACKAGE_IN_USE);
    assert(RemovePackage("admin", "1M") == AdminError::OK);

    // Không xóa gói đang nằm trong yêu cầu chờ duyệt
    assert(SendRenewRequest(active, "1D"));
    assert(RemovePackage("admin", "1D") == AdminError::PACKAGE_IN_REQUEST);
    ProcessNextRequest(false);
    assert(RemovePackage("admin", "1D") == AdminError::OK);
    assert(gymPackages.size() == 1 && gymPackages.count("6M"));

    // Khách đã bị xóa không giữ gói lại
    assert(RemoveCustomer(active));
    assert(RemovePackage("admin", "6M") == AdminError::OK);
}

// ---- lịch sử mua và thống kê ----
static void TestStatistics() {
    SetupGym();
    Statistics s;
    assert(ComputeStatistics("admin", s) == AdminError::OK);
    assert(s.totalMembers == 0 && s.totalRevenue == 0 && s.packages.size() == 2);

    string a = AddMember("1M", "1_10_2026");                       // hết hạn 31/10
    string b = AddMember("1M", "20_11_2026");                      // hạn 20/12: còn 4 ngày
    string c = AddMember("3M", "5_12_2026");                       // còn hạn lâu
    AddMember("1M", "16_11_2026");                                 // hết hạn đúng hôm nay
    customers["KH000009"] = {"KH000009", "Cu", "", "1_12_2026", "1_1_2027"};   // không có lịch sử

    assert(transactions.size() == 4);                              // mỗi đăng ký một giao dịch
    assert(SendRenewRequest(a, "3M") && transactions.size() == 4);  // gửi yêu cầu chưa phải mua
    assert(ProcessNextRequest(true) && transactions.size() == 5);   // duyệt: mua hôm nay
    assert(SendRenewRequest(b, "3M"));
    assert(!ProcessNextRequest(false) && transactions.size() == 5); // từ chối: không mua
    assert(transactions.back().date == today && transactions.back().customerID == a &&
           transactions.back().price == 800000);

    // Đổi giá sau khi mua: doanh thu giữ giá lúc mua
    assert(UpdatePackage("admin", "3M", "Goi 3 thang", 90, 999999) == AdminError::OK);
    assert(ComputeStatistics("admin", s) == AdminError::OK);
    assert(s.totalMembers == 5);
    assert(s.totalRevenue == 3 * 300000 + 2 * 800000);
    MonthlyRevenue december = GetMonthlyRevenue(12, 2026);
    assert(december.revenue == 2 * 800000 && december.sales == 2);  // c (5/12) và a (hôm nay)

    assert(s.packages.size() == 3);
    const PackageStats& one = s.packages[0];
    const PackageStats& three = s.packages[1];
    const PackageStats& unknown = s.packages[2];
    assert(one.gymPackageID == "1M" && one.members == 2 && one.activeMembers == 2);
    assert(one.sales == 3 && one.revenue == 900000);
    assert(three.gymPackageID == "3M" && three.members == 2 && three.sales == 2 && three.revenue == 1600000);
    assert(unknown.gymPackageID.empty() && unknown.members == 1 && unknown.sales == 0);

    // Xóa khách không làm giảm doanh thu; hội viên hết hạn vẫn được đếm trong tổng
    assert(RemoveCustomer(c));
    today = "1_1_2027";
    assert(ComputeStatistics("admin", s) == AdminError::OK);
    assert(s.totalMembers == 4 && s.totalRevenue == 2500000);
    assert(s.packages[0].members == 2 && s.packages[0].activeMembers == 0);   // b, d hết hạn
    assert(GetMonthlyRevenue(1, 2027).revenue == 0 && GetMonthlyRevenue(12, 2026).revenue == 1600000);

    // Gói đã xóa vẫn còn dòng doanh thu; lịch sử được lưu và nạp lại
    gymPackages.erase("1M");
    SaveTransactions();
    transactions.clear();
    Write("transactions.txt", Read("transactions.txt") + "32_1_2026|x|1M|1\n1_1_2026|x|1M|-5\n1_1_2026|x\n");
    ostringstream err;
    streambuf* old = cerr.rdbuf(err.rdbuf());
    LoadTransactions();
    cerr.rdbuf(old);
    assert(transactions.size() == 5 && err.str().find("transactions.txt dòng 6") != string::npos);
    assert(ComputeStatistics("admin", s) == AdminError::OK);
    assert(s.packages.size() == 3 && s.packages[1].gymPackageID == "1M");
    assert(s.packages[1].name == "(đã xóa)" && s.packages[1].revenue == 900000 && s.totalRevenue == 2500000);
}

// ---- gói tập hiện tại của hội viên ----
static void TestCurrentPackage() {
    SetupGym();
    // Không có giao dịch (dữ liệu cũ), hoặc không có khách này
    customers["KH000009"] = {"KH000009", "Cu", "", "1_12_2026", "1_1_2027"};
    for (const char* id : {"KH000009", "KH999999", ""}) {
        CurrentPackage p = GetCurrentPackage(id);
        assert(!p.hasTransaction && !p.packageExists && p.gymPackageID.empty() && p.purchaseDate.empty());
        assert(CurrentPackageText(p, false) == "Chưa rõ" && CurrentPackageText(p, true) == "Chưa rõ");
    }

    // Nhiều giao dịch: lấy ngày mới nhất, không lẫn giao dịch của khách khác
    string a = AddMember("1M", "9_10_2026");
    string now = today;
    today = "10_11_2026";                                 // so theo ngày, không theo chuỗi: "9_..." > "10_..."
    assert(RenewPackage(a, "3M"));
    today = now;
    string b = AddMember("1M", "15_12_2026");
    CurrentPackage p = GetCurrentPackage(a);
    assert(p.hasTransaction && p.packageExists && p.gymPackageID == "3M" && p.name == "Goi 3 thang");
    assert(p.durationDays == 90 && p.purchaseDate == "10_11_2026" && p.price == 800000);
    assert(GetCurrentPackage(b).gymPackageID == "1M" && GetCurrentPackage(b).purchaseDate == "15_12_2026");
    assert(CurrentPackageText(p, false) == "Goi 3 thang");
    assert(CurrentPackageText(p, true) == "Goi 3 thang (đã hết hạn)");

    // Giao dịch cũ nằm cuối file không thắng; cùng ngày thì lần ghi sau thắng
    transactions.push_back({"1_1_2026", a, "1M", 1});
    assert(GetCurrentPackage(a).gymPackageID == "3M");
    transactions.push_back({"10_11_2026", a, "1M", 300000});
    assert(GetCurrentPackage(a).gymPackageID == "1M" && CurrentPackageIDs().at(a) == "1M");

    // Đổi giá gói: giá đã trả giữ nguyên
    assert(UpdatePackage("admin", "1M", "Goi 1 thang", 30, 999999) == AdminError::OK);
    assert(GetCurrentPackage(b).price == 300000);

    // Gói đã bị xóa: vẫn có mã gói, ngày mua và giá từ giao dịch
    gymPackages.erase("1M");
    p = GetCurrentPackage(b);
    assert(p.hasTransaction && !p.packageExists && p.gymPackageID == "1M" && p.name.empty());
    assert(p.purchaseDate == "15_12_2026" && p.price == 300000);
    assert(CurrentPackageText(p, false) == "Chưa rõ (mã gói 1M)");
    assert(CurrentPackageText(p, true) == "Chưa rõ (mã gói 1M) (đã hết hạn)");
}

// ---- doanh thu theo tháng ----
static void TestMonthlyRevenue() {
    SetupGym();
    transactions = {
        {"31_10_2026", "KH000001", "1M", 1},             // ngay trước tháng 11
        {"1_11_2026", "KH000001", "1M", 300000},         // ngày đầu tháng
        {"15_11_2026", "KH000002", "3M", 800000},
        {"30_11_2026", "KH000003", "1M", 300000},        // ngày cuối tháng
        {"1_12_2026", "KH000001", "1M", 2},              // ngay sau tháng 11
        {"15_11_2025", "KH000001", "1M", 4},             // cùng tháng, khác năm
        {"29_2_2024", "KH000001", "1M", 500},            // tháng 2 năm nhuận
        {"1_3_2024", "KH000001", "1M", 7},
        {"28_2_2023", "KH000001", "1M", 90},
    };
    auto is = [](int month, int year, long long revenue, int sales) {
        MonthlyRevenue r = GetMonthlyRevenue(month, year);
        return r.revenue == revenue && r.sales == sales;
    };
    assert(is(11, 2026, 1400000, 3));
    assert(is(10, 2026, 1, 1) && is(12, 2026, 2, 1) && is(11, 2025, 4, 1));
    assert(is(2, 2024, 500, 1) && is(3, 2024, 7, 1) && is(2, 2023, 90, 1));
    assert(is(9, 2026, 0, 0) && is(1, 2000, 0, 0));      // không có giao dịch
    transactions = {{"1_1_2026", "KH000001", "1M", 1000000000}, {"2_1_2026", "KH000001", "1M", 1000000000},
                    {"3_1_2026", "KH000001", "1M", 1000000000}};
    assert(is(1, 2026, 3000000000LL, 3));                // tổng vượt int

    // Tháng được phép chọn (hôm nay 16/12/2026, rồi 1/2/2027)
    assert(IsValidRevenueMonth(12, 2026) && IsValidRevenueMonth(1, 2000) && IsValidRevenueMonth(12, 2000));
    assert(!IsValidRevenueMonth(1, 2027) && !IsValidRevenueMonth(12, 1999));
    assert(!IsValidRevenueMonth(0, 2026) && !IsValidRevenueMonth(13, 2025) && !IsValidRevenueMonth(-1, 2026));
    today = "1_2_2027";
    assert(IsValidRevenueMonth(2, 2027) && !IsValidRevenueMonth(3, 2027) && IsValidRevenueMonth(12, 2026));
}

// ---- sửa gói đang có yêu cầu chờ duyệt ----
static void TestUpdatePackageInRequest() {
    SetupGym();
    string a = AddMember("1M", "1_12_2026"), b = AddMember("1M", "2_12_2026");
    assert(SendRenewRequest(a, "3M") && SendRenewRequest(b, "3M"));
    assert(CountPendingRequests("3M") == 2 && CountPendingRequests("1M") == 0);

    // Đổi thời hạn hoặc giá: bị chặn, gói giữ nguyên (kể cả khi tên cũng đổi)
    assert(UpdatePackage("admin", "3M", "Goi 3 thang", 91, 800000) == AdminError::PACKAGE_IN_REQUEST);
    assert(UpdatePackage("admin", "3M", "Goi 3 thang", 90, 900000) == AdminError::PACKAGE_IN_REQUEST);
    assert(UpdatePackage("admin", "3M", "Ten moi", 91, 900000) == AdminError::PACKAGE_IN_REQUEST);
    const GymPackage& p = gymPackages.at("3M");
    assert(p.name == "Goi 3 thang" && p.durationDays == 90 && p.price == 800000);
    assert(PackageChangeBlockedText("3M") ==
           "Gói đang có 2 yêu cầu gia hạn chờ duyệt. Hãy đóng hàng đợi, duyệt hoặc từ chối các yêu cầu đó "
           "trước khi đổi thời hạn hoặc giá.");
    // Đóng hàng đợi mà chưa xử lý hết yêu cầu thì vẫn chặn
    assert(SetRenewQueueOpen("admin", false) == AdminError::OK);
    assert(UpdatePackage("admin", "3M", "Goi 3 thang", 90, 900000) == AdminError::PACKAGE_IN_REQUEST);

    // Chỉ đổi tên: được. Gói khác không có yêu cầu chờ: sửa bình thường
    assert(UpdatePackage("admin", "3M", "Goi quy", 90, 800000) == AdminError::OK && p.name == "Goi quy");
    assert(UpdatePackage("admin", "1M", "Goi 1 thang", 31, 350000) == AdminError::OK);
    assert(gymPackages.at("1M").durationDays == 31 && gymPackages.at("1M").price == 350000);

    // Quy trình đổi giá: đóng -> duyệt / từ chối hết (theo giá cũ) -> sửa gói -> mở lại
    size_t before = transactions.size();
    assert(ProcessNextRequest(true) && transactions.size() == before + 1);
    assert(transactions.back().customerID == a && transactions.back().price == 800000);
    assert(UpdatePackage("admin", "3M", "Goi quy", 90, 900000) == AdminError::PACKAGE_IN_REQUEST);
    ProcessNextRequest(false);
    assert(UpdatePackage("admin", "3M", "Goi quy", 92, 900000) == AdminError::OK);
    assert(SetRenewQueueOpen("admin", true) == AdminError::OK);
    assert(RenewPackage(b, "3M") && transactions.back().price == 900000);
}

// ---- đóng, mở hàng đợi ----
static void TestRenewQueueClosed() {
    SetupGym();
    string staff = AddTestStaff("Nhan vien");
    string a = AddMember("1M", "1_12_2026"), b = AddMember("1M", "2_12_2026"), c = AddMember("1M", "3_12_2026");
    assert(renewQueueOpen && QueueStatusText() == "Hàng đợi: Đang mở (0 yêu cầu chờ)");
    assert(SendRenewRequest(a, "3M") && SendRenewRequest(b, "3M"));

    // Chỉ admin đang hoạt động đóng, mở được
    accounts["khoa"] = {"khoa", "x", Role::ADMIN, true};
    for (const string& actor : {staff, a, string("khoa"), string("khongco"), string("")})
        assert(SetRenewQueueOpen(actor, false) == AdminError::NO_PERMISSION && renewQueueOpen);
    assert(SetRenewQueueOpen("admin", false) == AdminError::OK && !renewQueueOpen);
    for (const string& actor : {staff, a})
        assert(SetRenewQueueOpen(actor, true) == AdminError::NO_PERMISSION && !renewQueueOpen);
    assert(QueueStatusText() == "Hàng đợi: Đã đóng (2 yêu cầu chờ)");

    // Khi đóng: không gửi yêu cầu, không gia hạn trực tiếp, không thêm khách; không ghi gì
    size_t sales = transactions.size(), heap = expiryHeap.size();
    int counter = customerCounter, registered = prefixSum.back();
    string expiry = customers.at(c).expiryDate;
    assert(!SendRenewRequest(c, "3M") && !renewRequests.count(c) && renewQueue.size() == 2);
    assert(!RenewPackage(c, "3M") && customers.at(c).expiryDate == expiry);
    assert(CreateCustomer("Moi", "", "1M").empty() && !AddCustomer("Moi", "", "1M"));
    assert(transactions.size() == sales && expiryHeap.size() == heap && customers.size() == 3);
    assert(customerCounter == counter && prefixSum.back() == registered && !accounts.count("KH000004"));

    // Yêu cầu đã có vẫn duyệt và từ chối được
    assert(ProcessNextRequest(true) && transactions.size() == sales + 1);
    assert(transactions.back().customerID == a && transactions.back().gymPackageID == "3M");
    assert(customers.at(a).expiryDate == ToDateString(ConvertToDays("31_12_2026") + 90));
    string bExpiry = customers.at(b).expiryDate;
    assert(!ProcessNextRequest(false) && customers.at(b).expiryDate == bExpiry);
    assert(renewQueue.empty() && transactions.size() == sales + 1);

    // Mở lại: mọi thứ chạy bình thường
    assert(SetRenewQueueOpen("admin", true) == AdminError::OK);
    assert(SendRenewRequest(c, "3M") && RenewPackage(c, "1M") && AddCustomer("Moi", "", "1M"));
    assert(transactions.size() == sales + 3);
}

// ---- menu admin trên console ----
static string RunStaffMenu(const string& actorID, const string& input) {
    istringstream in(input);
    ostringstream out;
    streambuf* oi = cin.rdbuf(in.rdbuf());
    streambuf* oo = cout.rdbuf(out.rdbuf());
    StaffMenu(actorID);
    cin.rdbuf(oi);
    cout.rdbuf(oo);
    return out.str();
}

static bool Contains(const string& s, const char* sub) { return s.find(sub) != string::npos; }

static void TestConsoleMenus() {
    SetupGym();
    string staff = AddTestStaff("Nhan vien");                       // NV001

    // Nhân viên: không thấy và không vào được mục quản trị
    string out = RunStaffMenu(staff, "13\n14\n15\n0\n");
    assert(Contains(out, "MENU NHÂN VIÊN") && !Contains(out, "Quản lý tài khoản") && !Contains(out, "Thống kê"));
    assert(Contains(out, "Lựa chọn không hợp lệ."));
    assert(accounts.size() == 2 && gymPackages.size() == 2);

    // Tài khoản: thêm, khóa (từ chối rồi đồng ý), mở khóa, đặt lại mật khẩu, xóa; chặn tự xóa
    out = RunStaffMenu("admin", "13\n2\n1\nLe Ha\n\n0\n0\n");
    assert(Contains(out, "MENU QUẢN TRỊ") && Contains(out, "Đã tạo tài khoản NV002"));
    out = RunStaffMenu("admin", "13\n3\nNV002\nn\n0\n0\n");
    assert(Contains(out, "Không khóa.") && !accounts["NV002"].locked);
    out = RunStaffMenu("admin", "13\n3\nNV002\ny\n1\n0\n0\n");
    assert(accounts["NV002"].locked && Contains(out, "Đã khóa"));
    out = RunStaffMenu("admin", "13\n4\nNV002\n0\n0\n");
    assert(!accounts["NV002"].locked);
    accounts["NV002"].password = "doi";
    RunStaffMenu("admin", "13\n6\nNV002\ny\n0\n0\n");
    assert(accounts["NV002"].password == "NV002");
    out = RunStaffMenu("admin", "13\n5\nadmin\ny\n0\n0\n");
    assert(accounts.count("admin") && Contains(out, "quản trị viên cuối cùng"));
    RunStaffMenu("admin", "13\n5\nNV002\ny\n0\n0\n");
    assert(!accounts.count("NV002"));

    // Gói tập: thêm, sửa (Enter giữ giá trị cũ), xóa
    out = RunStaffMenu("admin", "14\n2\n6M\nSau thang\n180\n1500000\n1\n0\n0\n");
    assert(gymPackages["6M"].price == 1500000 && Contains(out, "Đã thêm gói."));
    RunStaffMenu("admin", "14\n3\n6M\n\n\n1600000\n0\n0\n");
    assert(gymPackages["6M"].name == "Sau thang" && gymPackages["6M"].durationDays == 180);
    assert(gymPackages["6M"].price == 1600000);
    out = RunStaffMenu("admin", "14\n4\n6M\ny\n0\n0\n");
    assert(!gymPackages.count("6M") && Contains(out, "Đã xóa gói."));
    AddMember("1M", today);
    out = RunStaffMenu("admin", "14\n4\n1M\ny\n0\n0\n");
    assert(gymPackages.count("1M") && Contains(out, "đang có hội viên"));

    // Thống kê
    out = RunStaffMenu("admin", "15\n0\n0\n");
    assert(Contains(out, "Tổng số hội viên: 1") && Contains(out, "Doanh thu tổng: 300.000 VNĐ"));
    assert(!Contains(out, "Còn hạn") && !Contains(out, "ắp hết hạn trong") && !Contains(out, "Đã hết hạn"));

    // Doanh thu theo tháng: tháng này, tháng không có giao dịch
    out = RunStaffMenu("admin", "15\n1\n12\n2026\n1\n11\n2026\n0\n0\n");
    assert(Contains(out, "Doanh thu tháng 12/2026: 300.000 VNĐ\nSố lượt mua trong tháng: 1\n"));
    assert(Contains(out, "Doanh thu tháng 11/2026: 0 VNĐ\nSố lượt mua trong tháng: 0\n"));
    // Nhập sai thì hỏi lại: tháng ngoài 1..12, năm trước 2000, tháng sau tháng hiện tại
    out = RunStaffMenu("admin", "15\n1\n13\n-1\nabc\n1\n1999\n2027\n12\n2026\n0\n0\n");
    assert(Contains(out, "Tháng phải từ 1 đến 12.") && Contains(out, "Năm không được trước 2000."));
    assert(Contains(out, "Không xem được tháng sau tháng hiện tại"));
    assert(!Contains(out, "Doanh thu tháng 1/2027") && Contains(out, "Doanh thu tháng 12/2026: 300.000 VNĐ"));
    // 0 ở ô tháng hoặc năm: quay về menu
    for (const char* input : {"15\n1\n0\n0\n", "15\n1\n12\n0\n0\n"}) {
        out = RunStaffMenu("admin", input);
        assert(Contains(out, "Đã hủy, quay về menu.") && !Contains(out, "Doanh thu tháng"));
    }
}

static string RunMemberMenu(const string& customerID, const string& input) {
    istringstream in(input);
    ostringstream out;
    streambuf* oi = cin.rdbuf(in.rdbuf());
    streambuf* oo = cout.rdbuf(out.rdbuf());
    MemberMenu(customerID);
    cin.rdbuf(oi);
    cout.rdbuf(oo);
    return out.str();
}

static void TestConsoleQueue() {
    SetupGym();
    string staff = AddTestStaff("Nhan vien");
    string a = AddMember("1M", "1_12_2026"), b = AddMember("1M", "2_12_2026");
    assert(SendRenewRequest(a, "3M"));

    // Sửa giá gói có yêu cầu chờ: báo số yêu cầu; đổi tên thì được
    string out = RunStaffMenu("admin", "14\n3\n3M\n\n\n900000\n0\n0\n");
    assert(Contains(out, "Gói đang có 1 yêu cầu gia hạn chờ duyệt. Hãy đóng hàng đợi"));
    assert(gymPackages.at("3M").price == 800000);
    out = RunStaffMenu("admin", "14\n3\n3M\nGoi quy\n\n\n0\n0\n");
    assert(Contains(out, "Đã cập nhật gói.") && gymPackages.at("3M").name == "Goi quy");

    // Đang mở: không nhắc. Hủy hoặc trả lời n thì không đổi
    assert(!Contains(out, "đang đóng") && Contains(out, "Hàng đợi: Đang mở (1 yêu cầu chờ)"));
    RunStaffMenu("admin", "16\n0\n0\n");
    RunStaffMenu("admin", "16\nn\n0\n");
    assert(renewQueueOpen);
    out = RunStaffMenu(staff, "16\n0\n");                          // nhân viên không có mục này
    assert(renewQueueOpen && Contains(out, "Lựa chọn không hợp lệ.") && !Contains(out, "Đóng/mở hàng đợi"));
    out = RunStaffMenu("admin", "16\ny\n0\n");
    assert(!renewQueueOpen && Contains(out, "Đã đóng hàng đợi. Hàng đợi: Đã đóng (1 yêu cầu chờ)"));

    // Đăng nhập khi đang đóng: nhắc trước khi in menu
    out = RunStaffMenu("admin", "0\n");
    assert(out.find(QUEUE_CLOSED_ADMIN_TEXT) < out.find("MENU QUẢN TRỊ"));
    out = RunStaffMenu(staff, "0\n");
    assert(out.find(QUEUE_CLOSED_STAFF_TEXT) < out.find("MENU NHÂN VIÊN"));

    // Thêm khách, gia hạn trực tiếp: báo ngay, không hỏi nhập; admin cũng bị chặn
    size_t sales = transactions.size();
    for (const string& actor : {staff, string("admin")}) {
        out = RunStaffMenu(actor, "1\n8\n0\n");
        assert(Contains(out, QUEUE_CLOSED_CUSTOMER_TEXT) && Contains(out, QUEUE_CLOSED_RENEW_TEXT));
        assert(!Contains(out, "Họ tên") && !Contains(out, "Mã khách cần gia hạn"));
    }
    out = RunMemberMenu(b, "2\n0\n");
    assert(Contains(out, QUEUE_CLOSED_REQUEST_TEXT) && !Contains(out, "Mã gói muốn gia hạn"));
    assert(transactions.size() == sales && !renewRequests.count(b) && customers.size() == 2);

    // Vẫn duyệt được yêu cầu cũ, rồi mở lại
    out = RunStaffMenu(staff, "7\ny\n0\n");
    assert(Contains(out, "Đã gia hạn.") && transactions.size() == sales + 1);
    out = RunStaffMenu("admin", "16\ny\n0\n");
    assert(renewQueueOpen && Contains(out, "Đã mở hàng đợi."));
    RunMemberMenu(b, "2\n3M\n0\n");
    assert(renewRequests.count(b));
}

static string RunViewMyInfo(const string& customerID) {
    ostringstream out;
    streambuf* old = cout.rdbuf(out.rdbuf());
    ViewMyInfo(customerID);
    cout.rdbuf(old);
    return out.str();
}

static void TestConsoleMyInfo() {
    SetupGym();
    string a = AddMember("1M", "1_12_2026");             // còn hạn
    string b = AddMember("1M", "1_10_2026");             // đã hết hạn
    customers["KH000009"] = {"KH000009", "Cũ", "", "1_12_2026", today};
    // Hai phần, đúng thứ tự, giá trị thẳng cột; so cả đoạn nên không còn dòng gói tập nào
    const Customer& c = customers.at(a);
    assert(RunViewMyInfo(a) == "THÔNG TIN HỘI VIÊN\n"
                               "  Mã hội viên         " + a + "\n"
                               "  Họ tên              " + c.name + "\n"
                               "  SĐT                 " + (c.phone.empty() ? "(không có)" : c.phone) + "\n"
                               "  Ngày đăng ký        1_12_2026\n"
                               "\n"
                               "THẺ TẬP CỦA TÔI\n"
                               "  Ngày hết hạn thẻ    31_12_2026\n"
                               "  Số ngày còn lại     Còn 15 ngày\n");
    assert(Contains(RunViewMyInfo(b), "  Số ngày còn lại     Đã hết hạn 46 ngày\n"));
    assert(Contains(RunViewMyInfo("KH000009"), "  SĐT                 (không có)\n"));
    assert(Contains(RunViewMyInfo("KH000009"), "  Số ngày còn lại     Hết hạn hôm nay\n"));
}

int main() {
    dataDir = (fs::temp_directory_path() / "gym_test_admin").string();
    TestAccountsFile();
    TestDefaultAccounts();
    TestPermissions();
    TestAddAccount();
    TestLockRemoveReset();
    TestExerciseValidation();
    TestPackages();
    TestStatistics();
    TestCurrentPackage();
    TestMonthlyRevenue();
    TestUpdatePackageInRequest();
    TestRenewQueueClosed();
    TestConsoleMenus();
    TestConsoleQueue();
    TestConsoleMyInfo();
    fs::remove_all(dataDir);
    cout << "test_admin: OK\n";
    return 0;
}
