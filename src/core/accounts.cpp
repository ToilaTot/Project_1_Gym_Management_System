#include "accounts.h"

#include <algorithm>
#include <cctype>

#include "customers.h"
#include "globals.h"

using namespace std;

namespace {

void CreateAccount(const string& username, const string& name, Role role) {
    staffs[username] = {username, name};
    accounts[username] = {username, username, role};   // mật khẩu mặc định = tên đăng nhập
}

// Tài khoản STAFF / ADMIN theo tên đăng nhập, nullptr nếu không có hoặc là hội viên.
Account* FindStaffAccount(const string& username) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.role == Role::MEMBER) return nullptr;
    return &it->second;
}

// Dạng KH<số> hoặc NV<số>, không phân biệt hoa thường: dành cho mã hệ thống tự cấp.
bool IsReservedID(const string& s) {
    if (s.size() < 3) return false;
    string prefix = {(char)toupper((unsigned char)s[0]), (char)toupper((unsigned char)s[1])};
    if (prefix != "KH" && prefix != "NV") return false;
    return all_of(s.begin() + 2, s.end(), [](char c) { return isdigit((unsigned char)c); });
}

bool IsValidUsername(const string& s) {
    if (s.empty() || HasForbiddenChar(s) || IsReservedID(s)) return false;
    return none_of(s.begin(), s.end(), [](char c) { return isspace((unsigned char)c); });
}

bool IsValidName(const string& s) {
    return !HasForbiddenChar(s) && s.find_first_not_of(" \t") != string::npos;
}

// Kiểm tra chung trước khi khóa hoặc xóa. LAST_ADMIN xét trước SELF_ACTION: admin duy nhất tự xóa
// mình thì được báo đúng lý do quan trọng hơn.
AdminError CheckDisable(const string& actorID, const string& username) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    Account* target = FindStaffAccount(username);
    if (!target) return AdminError::NOT_FOUND;
    if (target->role == Role::ADMIN && !target->locked) {
        int active = 0;
        for (const auto& kv : accounts)
            if (kv.second.role == Role::ADMIN && !kv.second.locked) active++;
        if (active <= 1) return AdminError::LAST_ADMIN;
    }
    if (username == actorID) return AdminError::SELF_ACTION;
    return AdminError::OK;
}

}  // namespace

void EnsureDefaultAccounts() {
    if (staffCounter == 0 && staffs.empty()) {
        string id = GenerateStaffID();
        CreateAccount(id, "Nhân viên mặc định", Role::STAFF);
    }

    for (const auto& kv : accounts)
        if (kv.second.role == Role::ADMIN) return;
    // "admin" đã bị tài khoản khác dùng (chỉ khi sửa file bằng tay) thì thử admin1, admin2...
    string username = DEFAULT_ADMIN_USERNAME;
    for (int i = 1; accounts.count(username); i++) username = DEFAULT_ADMIN_USERNAME + to_string(i);
    CreateAccount(username, "Quản trị viên mặc định", Role::ADMIN);
    accounts[username].password = DEFAULT_ADMIN_PASSWORD;
}

AdminError ListAccounts(const string& actorID, vector<AccountInfo>& list) {
    list.clear();
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    for (const auto& kv : accounts) {
        const Account& a = kv.second;
        if (a.role == Role::MEMBER) continue;
        auto it = staffs.find(a.username);
        list.push_back({a.username, it != staffs.end() ? it->second.name : "", a.role, a.locked});
    }
    sort(list.begin(), list.end(),
         [](const AccountInfo& a, const AccountInfo& b) { return a.username < b.username; });
    return AdminError::OK;
}

AdminError AddAccount(const string& actorID, Role role, const string& name, const string& username,
                      string& createdUsername) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (role != Role::STAFF && role != Role::ADMIN) return AdminError::INVALID_VALUES;
    if (!IsValidName(name)) return AdminError::INVALID_NAME;

    string id = username;
    if (id.empty() && role == Role::STAFF) {
        do id = GenerateStaffID();
        while (accounts.count(id));
    } else {
        if (!IsValidUsername(id)) return AdminError::INVALID_USERNAME;
        if (accounts.count(id)) return AdminError::USERNAME_TAKEN;
    }
    CreateAccount(id, name, role);
    createdUsername = id;
    return AdminError::OK;
}

AdminError SetAccountLocked(const string& actorID, const string& username, bool locked) {
    if (locked) {
        AdminError error = CheckDisable(actorID, username);
        if (error != AdminError::OK) return error;
    } else if (!IsAdmin(actorID)) {
        return AdminError::NO_PERMISSION;
    }
    Account* target = FindStaffAccount(username);
    if (!target) return AdminError::NOT_FOUND;
    target->locked = locked;
    return AdminError::OK;
}

AdminError RemoveAccount(const string& actorID, const string& username) {
    AdminError error = CheckDisable(actorID, username);
    if (error != AdminError::OK) return error;
    accounts.erase(username);
    staffs.erase(username);
    return AdminError::OK;
}

AdminError ResetPassword(const string& actorID, const string& username) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    Account* target = FindStaffAccount(username);
    if (!target) return AdminError::NOT_FOUND;
    target->password = username;
    return AdminError::OK;
}
