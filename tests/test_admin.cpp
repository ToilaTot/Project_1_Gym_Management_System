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
#include "exercises.h"
#include "globals.h"
#include "menus.h"
#include "storage.h"
#include "test_helpers.h"

using namespace std;
namespace fs = std::filesystem;

static void ClearAll() {
    customers.clear(); staffs.clear(); accounts.clear(); gymPackages.clear();
    exercises.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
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

int main() {
    dataDir = (fs::temp_directory_path() / "gym_test_admin").string();
    TestAccountsFile();
    TestDefaultAccounts();
    TestPermissions();
    TestAddAccount();
    TestLockRemoveReset();
    TestExerciseValidation();
    fs::remove_all(dataDir);
    cout << "test_admin: OK\n";
    return 0;
}
