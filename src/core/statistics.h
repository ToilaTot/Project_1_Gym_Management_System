#pragma once
#include <string>
#include <vector>

#include "auth.h"

// Nhóm 12: thống kê (chỉ admin).

struct PackageStats {
    std::string gymPackageID;   // rỗng ở dòng "chưa rõ gói"
    std::string name;           // gói đã xóa: "(đã xóa)"
    int members = 0;            // hội viên có lần mua gần nhất là gói này (kể cả đã hết hạn)
    int activeMembers = 0;      // trong số đó, còn hạn
    int sales = 0;              // số lần mua
    long long revenue = 0;      // tổng giá lúc mua
};

struct Statistics {
    int totalMembers = 0;       // = activeMembers + expired
    int activeMembers = 0;      // còn hạn (DaysLeft >= 0), gồm cả sắp hết hạn
    int expiringSoon = 0;       // 0 <= DaysLeft <= EXPIRING_SOON_DAYS
    int expired = 0;
    long long totalRevenue = 0;     // mọi giao dịch, kể cả của khách đã xóa
    long long monthRevenue = 0;     // giao dịch trong tháng của today
    // Các gói hiện có theo thời hạn tăng dần, rồi gói đã xóa còn trong lịch sử, rồi dòng
    // "chưa rõ" (hội viên không có lịch sử mua) nếu có.
    std::vector<PackageStats> packages;
};

AdminError ComputeStatistics(const std::string& actorID, Statistics& result);
