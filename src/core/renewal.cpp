#include "renewal.h"

#include <algorithm>

#include "date_utils.h"
#include "globals.h"

using namespace std;

bool RenewPackage(const string& customerID, const string& gymPackageID) {
    auto cit = customers.find(customerID);
    auto pit = gymPackages.find(gymPackageID);
    if (cit == customers.end() || pit == gymPackages.end()) return false;
    Customer& c = cit->second;
    int base = max(ConvertToDays(c.expiryDate), ConvertToDays(today));
    int newExpiry = base + pit->second.durationDays;
    c.expiryDate = ToDateString(newExpiry);
    expiryHeap.push({newExpiry, customerID});
    return true;
}
