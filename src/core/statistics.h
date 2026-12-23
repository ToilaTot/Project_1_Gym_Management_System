#pragma once
#include <string>
#include <vector>

#include "auth.h"

// Nhóm 12: thống kê (chỉ admin).

struct PackageStats {
    std::string gymPackageID;   // rỗng ở dòng "chưa rõ gói"
    std::string name;           // gói đã xóa: "(đã xóa)"
    int members = 0;            // hội viên có lần mua gần nhất là gói này (kể cả đã hết hạn)
    int activeMembers = 0;      // trong số đó, còn hạn (trang Gói tập dùng)
    int sales = 0;              // số lần mua
    long long revenue = 0;      // tổng giá lúc mua
};

struct Statistics {
    int totalMembers = 0;           // kể cả hội viên đã hết hạn
    long long totalRevenue = 0;     // mọi giao dịch, kể cả của khách đã xóa
    // Các gói hiện có theo thời hạn tăng dần, rồi gói đã xóa còn trong lịch sử, rồi dòng
    // "chưa rõ" (hội viên không có lịch sử mua) nếu có.
    std::vector<PackageStats> packages;
};

AdminError ComputeStatistics(const std::string& actorID, Statistics& result);

struct MonthlyRevenue {
    long long revenue = 0;      // tổng giá lúc mua
    int sales = 0;              // số lượt mua
};

const int MIN_REVENUE_YEAR = 2000;

// Tháng xem được doanh thu: month 1..12, năm từ MIN_REVENUE_YEAR, không sau tháng của today.
bool IsValidRevenueMonth(int month, int year);

// Doanh thu và số lượt mua trong một tháng; không có giao dịch thì cả hai bằng 0.
// Chỉ đọc và không nhận actorID: nơi gọi phải kiểm tra quyền admin trước.
MonthlyRevenue GetMonthlyRevenue(int month, int year);
