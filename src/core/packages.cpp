#include "packages.h"

#include <algorithm>
#include <cctype>

#include "customers.h"
#include "date_utils.h"
#include "globals.h"

using namespace std;

namespace {

bool IsValidPackageID(const string& ID) {
    if (ID.empty() || HasForbiddenChar(ID)) return false;
    return none_of(ID.begin(), ID.end(), [](char c) { return isspace((unsigned char)c); });
}

// Kiểm tra tên, thời hạn, giá của một gói.
AdminError CheckFields(const string& name, int durationDays, int price) {
    if (HasForbiddenChar(name) || name.find_first_not_of(" \t") == string::npos)
        return AdminError::INVALID_NAME;
    if (durationDays < 1 || durationDays > MAX_PACKAGE_DAYS) return AdminError::INVALID_VALUES;
    if (price < 0 || price > MAX_PACKAGE_PRICE) return AdminError::INVALID_VALUES;
    return AdminError::OK;
}

}  // namespace

unordered_map<string, string> CurrentPackageIDs() {
    unordered_map<string, string> current;
    unordered_map<string, int> latestDay;
    for (const Transaction& t : transactions) {
        int day = ConvertToDays(t.date);
        auto it = latestDay.find(t.customerID);
        if (it != latestDay.end() && day < it->second) continue;   // cùng ngày: lần ghi sau thắng
        latestDay[t.customerID] = day;
        current[t.customerID] = t.gymPackageID;
    }
    return current;
}

AdminError AddPackage(const string& actorID, const string& ID, const string& name,
                      int durationDays, int price) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (!IsValidPackageID(ID)) return AdminError::INVALID_ID;
    if (gymPackages.count(ID)) return AdminError::DUPLICATE_ID;
    AdminError error = CheckFields(name, durationDays, price);
    if (error != AdminError::OK) return error;
    gymPackages[ID] = {ID, name, durationDays, price};
    return AdminError::OK;
}

AdminError UpdatePackage(const string& actorID, const string& ID, const string& name,
                         int durationDays, int price) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (!gymPackages.count(ID)) return AdminError::NOT_FOUND;
    AdminError error = CheckFields(name, durationDays, price);
    if (error != AdminError::OK) return error;
    gymPackages[ID] = {ID, name, durationDays, price};
    return AdminError::OK;
}

AdminError RemovePackage(const string& actorID, const string& ID) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (!gymPackages.count(ID)) return AdminError::NOT_FOUND;
    for (const auto& kv : renewRequests)
        if (kv.second == ID) return AdminError::PACKAGE_IN_REQUEST;
    for (const auto& kv : CurrentPackageIDs()) {
        if (kv.second != ID) continue;
        auto it = customers.find(kv.first);
        if (it != customers.end() && DaysLeft(it->second) >= 0) return AdminError::PACKAGE_IN_USE;
    }
    gymPackages.erase(ID);
    return AdminError::OK;
}
