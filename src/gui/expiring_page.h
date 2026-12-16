#pragma once
#include "page_base.h"

class QLabel;
class QTableWidget;

// Trang Thẻ sắp hết hạn (nhân viên): bảng các khách có thẻ còn từ 0 đến EXPIRING_SOON_DAYS ngày,
// sắp theo số ngày còn lại tăng dần. Dữ liệu lấy từ CollectExpiringSoon (min-heap) của core.
class ExpiringPage : public PageBase {
    Q_OBJECT

public:
    explicit ExpiringPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    QLabel* countLabel;
    QTableWidget* table;
};
