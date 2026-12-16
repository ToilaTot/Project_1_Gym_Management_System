#pragma once
#include <QString>
#include <string>

#include "page_base.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Trang Quản lý khách hàng (nhân viên): bảng mọi khách theo mã, ô tìm theo mã hoặc họ tên
// (không phân biệt hoa thường và dấu), nút Thêm / Sửa / Xóa. Xóa có hộp thoại xác nhận.
// Dòng của thẻ còn từ 0 đến EXPIRING_SOON_DAYS ngày được tô màu cảnh báo; thẻ đã hết hạn
// hiện chữ mờ. Gọi AddCustomer/CreateCustomer, SetCustomerInfo, RemoveCustomer của core.
class CustomersPage : public PageBase {
    Q_OBJECT

public:
    explicit CustomersPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    // Vẽ lại bảng theo ô tìm; chọn lại dòng keepID nếu còn hiện.
    void Populate(const std::string& keepID);

    // customerID của dòng đang chọn, rỗng nếu không chọn dòng nào.
    std::string SelectedID() const;

    // Chọn và cuộn tới dòng của khách này (nếu đang hiện).
    void SelectCustomer(const std::string& customerID);

    void UpdateButtons();
    void AddClicked();
    void EditClicked();
    void RemoveClicked();

    QLineEdit* searchEdit;
    QTableWidget* table;
    QPushButton* addButton;
    QPushButton* editButton;
    QPushButton* removeButton;
    QLabel* countLabel;
    QLabel* statusLabel;
};
