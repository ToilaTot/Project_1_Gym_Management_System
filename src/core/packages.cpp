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

CurrentPackage GetCurrentPackage(const string& customerID) {
    CurrentPackage result;
    int latestDay = 0;
    for (const Transaction& t : transactions) {
        if (t.customerID != customerID) continue;
        int day = ConvertToDays(t.date);
        if (result.hasTransaction && day < latestDay) continue;   // cùng ngày: lần ghi sau thắng
        result.hasTransaction = true;
        latestDay = day;
        result.gymPackageID = t.gymPackageID;
        result.purchaseDate = t.date;
        result.price = t.price;
    }
    if (!result.hasTransaction) return result;
    auto it = gymPackages.find(result.gymPackageID);
    if (it != gymPackages.end()) {
        result.packageExists = true;
        result.name = it->second.name;
        result.durationDays = it->second.durationDays;
    }
    return result;
}

string CurrentPackageText(const CurrentPackage& package, bool expired) {
    if (!package.hasTransaction) return "Chưa rõ";
    string text = package.packageExists ? package.name : "Chưa rõ (mã gói " + package.gymPackageID + ")";
    return expired ? text + " (đã hết hạn)" : text;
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
    auto it = gymPackages.find(ID);
    if (it == gymPackages.end()) return AdminError::NOT_FOUND;
    AdminError error = CheckFields(name, durationDays, price);
    if (error != AdminError::OK) return error;
    bool termsChanged = durationDays != it->second.durationDays || price != it->second.price;
    if (termsChanged && CountPendingRequests(ID) > 0) return AdminError::PACKAGE_IN_REQUEST;
    it->second = {ID, name, durationDays, price};
    return AdminError::OK;
}

int CountPendingRequests(const string& ID) {
    return (int)count_if(renewRequests.begin(), renewRequests.end(),
                         [&](const auto& kv) { return kv.second == ID; });
}

string PackageChangeBlockedText(const string& ID) {
    return "Gói đang có " + to_string(CountPendingRequests(ID)) +
           " yêu cầu gia hạn chờ duyệt. Hãy đóng hàng đợi, duyệt hoặc từ chối các yêu cầu đó "
           "trước khi đổi thời hạn hoặc giá.";
}

AdminError SetRenewQueueOpen(const string& actorID, bool open) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    renewQueueOpen = open;
    return AdminError::OK;
}

AdminError RemovePackage(const string& actorID, const string& ID) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (!gymPackages.count(ID)) return AdminError::NOT_FOUND;
    if (CountPendingRequests(ID) > 0) return AdminError::PACKAGE_IN_REQUEST;
    for (const auto& kv : CurrentPackageIDs()) {
        if (kv.second != ID) continue;
        auto it = customers.find(kv.first);
        if (it != customers.end() && DaysLeft(it->second) >= 0) return AdminError::PACKAGE_IN_USE;
    }
    gymPackages.erase(ID);
    return AdminError::OK;
}
