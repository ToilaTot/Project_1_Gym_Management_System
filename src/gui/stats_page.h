#pragma once
#include "page_base.h"

class QDateEdit;
class QLabel;

// Trang Thống kê đăng ký (nhân viên): chọn ngày A và B, bấm Tính để đếm khách đăng ký từ A đến B
// (ComputeRegistered). Lỗi hiện ngay trên trang theo các cờ badStart, badEnd, badOrder.
// Hai ô ngày cố ý không giới hạn trong 2000..hôm nay, để core là nơi duy nhất kiểm tra.
class StatsPage : public PageBase {
    Q_OBJECT

public:
    explicit StatsPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    void ComputeClicked();
    void ClearResult();

    QDateEdit* startEdit;
    QDateEdit* endEdit;
    QLabel* resultLabel;
    QLabel* statusLabel;
};
