#pragma once
#include <string>

#include "page_base.h"

class QLabel;
class QTableWidget;

// Trang Thống kê (admin): các ô số hội viên và doanh thu, bảng theo từng gói (ComputeStatistics).
class StatisticsPage : public PageBase {
    Q_OBJECT

public:
    explicit StatisticsPage(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    std::string actorID;
    QLabel* totalValue;
    QLabel* activeValue;
    QLabel* soonValue;
    QLabel* expiredValue;
    QLabel* revenueValue;
    QLabel* monthValue;
    QTableWidget* table;
};
