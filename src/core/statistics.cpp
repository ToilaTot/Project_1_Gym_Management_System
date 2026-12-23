#include "statistics.h"

#include <cstdio>
#include <map>

#include "customers.h"
#include "globals.h"
#include "packages.h"
#include "renewal.h"

using namespace std;

namespace {

// Hai ngày d_m_y cùng tháng, cùng năm.
bool SameMonth(const string& a, const string& b) {
    int d1, m1, y1, d2, m2, y2;
    if (sscanf(a.c_str(), "%d_%d_%d", &d1, &m1, &y1) != 3) return false;
    if (sscanf(b.c_str(), "%d_%d_%d", &d2, &m2, &y2) != 3) return false;
    return m1 == m2 && y1 == y2;
}

}  // namespace

AdminError ComputeStatistics(const string& actorID, Statistics& result) {
    result = Statistics();
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;

    map<string, PackageStats> byID;   // map: gói đã xóa ra theo thứ tự mã
    for (const Transaction& t : transactions) {
        PackageStats& s = byID[t.gymPackageID];
        s.sales++;
        s.revenue += t.price;
        result.totalRevenue += t.price;
        if (SameMonth(t.date, today)) result.monthRevenue += t.price;
    }

    PackageStats unknown;
    unknown.name = "Chưa rõ (không có lịch sử mua)";
    auto current = CurrentPackageIDs();
    for (const auto& kv : customers) {
        int left = DaysLeft(kv.second);
        bool active = left >= 0;
        result.totalMembers++;
        if (active) result.activeMembers++;
        else result.expired++;
        if (active && left <= EXPIRING_SOON_DAYS) result.expiringSoon++;

        auto it = current.find(kv.first);
        PackageStats& s = it == current.end() ? unknown : byID[it->second];
        s.members++;
        if (active) s.activeMembers++;
    }

    for (const GymPackage& p : GetGymPackages()) {
        PackageStats s = byID[p.ID];
        byID.erase(p.ID);
        s.gymPackageID = p.ID;
        s.name = p.name;
        result.packages.push_back(s);
    }
    for (auto& kv : byID) {
        kv.second.gymPackageID = kv.first;
        kv.second.name = "(đã xóa)";
        result.packages.push_back(kv.second);
    }
    if (unknown.members > 0) result.packages.push_back(unknown);
    return AdminError::OK;
}
