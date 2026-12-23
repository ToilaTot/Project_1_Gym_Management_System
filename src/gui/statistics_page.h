#pragma once
#include <string>

#include "page_base.h"

class QComboBox;
class QLabel;
class QTableWidget;

// Trang Thống kê (admin): tổng số hội viên, doanh thu tổng, bảng theo từng gói (ComputeStatistics)
// và khung doanh thu theo tháng (GetMonthlyRevenue). Ô chọn chỉ có các tháng đến tháng hiện tại.
class StatisticsPage : public PageBase {
    Q_OBJECT

public:
    explicit StatisticsPage(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void FillMonths();      // các tháng chọn được của năm đang chọn, giữ tháng cũ nếu còn hợp lệ
    void ShowMonthlyRevenue();

    std::string actorID;
    QLabel* totalValue;
    QLabel* revenueValue;
    QComboBox* monthCombo;
    QComboBox* yearCombo;
    QLabel* monthRevenueValue;
    QLabel* monthSalesValue;
    QTableWidget* table;
};
