#include "auth.h"

#include "customers.h"
#include "globals.h"

using namespace std;

bool CheckLogin(const string& username, const string& password, Role& role) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.password != password) return false;
    role = it->second.role;
    return true;
}

bool IsValidPassword(const string& password) {
    return !password.empty() && !HasForbiddenChar(password);
}

bool SetPassword(const string& username, const string& oldPassword, const string& newPassword) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.password != oldPassword) return false;
    if (!IsValidPassword(newPassword)) return false;
    it->second.password = newPassword;
    return true;
}
