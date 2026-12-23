#include "statistics.h"

#include <cstdio>
#include <map>

#include "customers.h"
#include "globals.h"
#include "packages.h"
#include "renewal.h"

using namespace std;

namespace {

// Tách tháng và năm của ngày d_m_y.
bool ParseMonth(const string& date, int& month, int& year) {
    int day;
    return sscanf(date.c_str(), "%d_%d_%d", &day, &month, &year) == 3;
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
    }

    PackageStats unknown;
    unknown.name = "Chưa rõ (không có lịch sử mua)";
    auto current = CurrentPackageIDs();
    for (const auto& kv : customers) {
        result.totalMembers++;
        auto it = current.find(kv.first);
        PackageStats& s = it == current.end() ? unknown : byID[it->second];
        s.members++;
        if (DaysLeft(kv.second) >= 0) s.activeMembers++;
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

bool IsValidRevenueMonth(int month, int year) {
    int nowMonth, nowYear;
    if (!ParseMonth(today, nowMonth, nowYear)) return false;
    if (month < 1 || month > 12 || year < MIN_REVENUE_YEAR) return false;
    return year < nowYear || (year == nowYear && month <= nowMonth);
}

MonthlyRevenue GetMonthlyRevenue(int month, int year) {
    MonthlyRevenue result;
    for (const Transaction& t : transactions) {
        int m, y;
        if (!ParseMonth(t.date, m, y) || m != month || y != year) continue;
        result.revenue += t.price;
        result.sales++;
    }
    return result;
}
