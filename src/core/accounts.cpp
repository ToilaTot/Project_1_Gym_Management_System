#include "accounts.h"

#include <string>

#include "customers.h"
#include "globals.h"

using namespace std;

void EnsureDefaultAccounts() {
    if (staffCounter == 0 && staffs.empty()) AddStaff("Nhân viên mặc định");

    for (const auto& kv : accounts)
        if (kv.second.role == Role::ADMIN) return;
    // "admin" đã bị tài khoản khác dùng (chỉ khi sửa file bằng tay) thì thử admin1, admin2...
    string username = DEFAULT_ADMIN_USERNAME;
    for (int i = 1; accounts.count(username); i++) username = DEFAULT_ADMIN_USERNAME + to_string(i);
    accounts[username] = {username, DEFAULT_ADMIN_PASSWORD, Role::ADMIN};
    staffs[username] = {username, "Quản trị viên mặc định"};
}
