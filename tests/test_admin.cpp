#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>

#include "accounts.h"
#include "auth.h"
#include "globals.h"
#include "menus.h"
#include "storage.h"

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

int main() {
    dataDir = (fs::temp_directory_path() / "gym_test_admin").string();
    TestAccountsFile();
    TestDefaultAccounts();
    fs::remove_all(dataDir);
    cout << "test_admin: OK\n";
    return 0;
}
