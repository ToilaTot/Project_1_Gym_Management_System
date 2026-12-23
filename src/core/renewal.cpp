#include "renewal.h"

#include <algorithm>

#include "date_utils.h"
#include "globals.h"

using namespace std;

// Hạn mới (số ngày kể từ 1_1_2000) = max(hạn cũ, hôm nay) + durationDays.
// Công thức duy nhất, dùng chung cho RenewPackage và PreviewRenewal.
static int NewExpiryDays(const Customer& c, const GymPackage& p) {
    return max(ConvertToDays(c.expiryDate), ConvertToDays(today)) + p.durationDays;
}

string PreviewRenewal(const string& customerID, const string& gymPackageID) {
    auto cit = customers.find(customerID);
    auto pit = gymPackages.find(gymPackageID);
    if (cit == customers.end() || pit == gymPackages.end()) return "";
    return ToDateString(NewExpiryDays(cit->second, pit->second));
}

vector<GymPackage> GetGymPackages() {
    vector<GymPackage> list;
    list.reserve(gymPackages.size());
    for (const auto& kv : gymPackages) list.push_back(kv.second);
    sort(list.begin(), list.end(), [](const GymPackage& a, const GymPackage& b) {
        return a.durationDays != b.durationDays ? a.durationDays < b.durationDays : a.ID < b.ID;
    });
    return list;
}

// Gia hạn và ghi giao dịch, không xét hàng đợi đóng hay mở. Mọi lần mua gói đều đi qua hàm này.
static bool ApplyRenewal(const string& customerID, const string& gymPackageID) {
    auto cit = customers.find(customerID);
    auto pit = gymPackages.find(gymPackageID);
    if (cit == customers.end() || pit == gymPackages.end()) return false;
    Customer& c = cit->second;
    int newExpiry = NewExpiryDays(c, pit->second);
    c.expiryDate = ToDateString(newExpiry);
    expiryHeap.push({newExpiry, customerID});   // phần tử cũ để lại trong heap (lazy deletion)
    transactions.push_back({today, customerID, gymPackageID, pit->second.price});
    return true;
}

bool RenewPackage(const string& customerID, const string& gymPackageID) {
    return renewQueueOpen && ApplyRenewal(customerID, gymPackageID);
}

string QueueStatusText() {
    return string("Hàng đợi: ") + (renewQueueOpen ? "Đang mở" : "Đã đóng") + " (" +
           to_string(renewQueue.size()) + " yêu cầu chờ)";
}

vector<pair<string, int>> CollectExpiringSoon() {
    int T = ConvertToDays(today);
    vector<ExpiryEntry> keep;                    // phần tử hợp lệ, sẽ đẩy lại vào heap
    vector<pair<string, int>> result;
    while (!expiryHeap.empty() && expiryHeap.top().first <= T + EXPIRING_SOON_DAYS) {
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
    if (!renewQueueOpen) return false;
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
    return ApplyRenewal(customerID, gymPackageID);          // yêu cầu cũ: duyệt được cả khi đã đóng
}
