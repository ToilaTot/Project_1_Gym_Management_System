#include "auth.h"

#include "customers.h"
#include "globals.h"

using namespace std;

LoginResult CheckLogin(const string& username, const string& password, Role& role) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.password != password) return LoginResult::WRONG_CREDENTIALS;
    if (it->second.locked) return LoginResult::LOCKED;
    role = it->second.role;
    return LoginResult::OK;
}

bool IsAdmin(const string& username) {
    auto it = accounts.find(username);
    return it != accounts.end() && it->second.role == Role::ADMIN && !it->second.locked;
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
