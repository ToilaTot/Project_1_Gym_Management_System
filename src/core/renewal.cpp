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
    expiryHeap.push({newExpiry, customerID});   // phần tử cũ để lại trong heap (lazy deletion)
    return true;
}

vector<pair<string, int>> CollectExpiringSoon() {
    int T = ConvertToDays(today);
    vector<ExpiryEntry> keep;                    // phần tử hợp lệ, sẽ đẩy lại vào heap
    vector<pair<string, int>> result;
    while (!expiryHeap.empty() && expiryHeap.top().first <= T + 7) {
        ExpiryEntry e = expiryHeap.top();
        expiryHeap.pop();
        auto it = customers.find(e.second);
        if (it == customers.end()) continue;                          // khách đã bị xóa
        if (ConvertToDays(it->second.expiryDate) != e.first) continue; // đã gia hạn: phần tử cũ
        if (e.first < T) continue;                                    // đã hết hạn: bỏ khỏi heap
        if (!keep.empty() && keep.back() == e) continue;              // bản trùng: chỉ giữ một
        keep.push_back(e);
        result.push_back({e.second, e.first - T});
    }
    for (const ExpiryEntry& e : keep) expiryHeap.push(e);
    return result;
}

bool SendRenewRequest(const string& customerID, const string& gymPackageID) {
    if (!customers.count(customerID)) return false;
    if (!gymPackages.count(gymPackageID)) return false;
    if (renewRequests.count(customerID) > 0) return false;   // đã có yêu cầu chờ duyệt
    renewRequests[customerID] = gymPackageID;                // map và queue luôn thêm cùng nhau
    renewQueue.push(customerID);
    return true;
}

RequestStatus PeekNextRequest(string& customerID, string& gymPackageID) {
    if (renewQueue.empty()) return RequestStatus::EMPTY;
    customerID = renewQueue.front();
    auto it = renewRequests.find(customerID);               // find: không chèn nhầm khóa mới
    gymPackageID = (it == renewRequests.end()) ? "" : it->second;
    if (!customers.count(customerID)) return RequestStatus::CUSTOMER_DELETED;
    return RequestStatus::OK;
}

bool ProcessNextRequest(bool approve) {
    if (renewQueue.empty()) return false;
    string customerID = renewQueue.front();
    renewQueue.pop();
    auto it = renewRequests.find(customerID);
    string gymPackageID = (it == renewRequests.end()) ? "" : it->second;
    renewRequests.erase(customerID);                        // cả hai trường hợp đều xóa khỏi map
    if (!approve) return false;                             // từ chối: chỉ bỏ yêu cầu
    if (!customers.count(customerID)) return false;         // khách đã bị xóa
    return RenewPackage(customerID, gymPackageID);
}
