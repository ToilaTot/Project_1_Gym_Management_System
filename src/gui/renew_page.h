#pragma once
#include <QString>
#include <string>

#include "page_base.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

// Trang Gia hạn trực tiếp (nhân viên): tìm và chọn khách, chọn gói tập, xem hạn mới dự kiến
// (PreviewRenewal, cùng công thức với RenewPackage) rồi bấm "Xác nhận gia hạn".
// Sau khi gia hạn, ô gói tập về trạng thái chưa chọn để không bấm nhầm hai lần.
// Hàng đợi đang đóng thì hiện thông báo và khóa nút xác nhận.
class RenewPage : public PageBase {
    Q_OBJECT

public:
    explicit RenewPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    // Điền lại danh sách khách theo ô tìm; giữ khách keepID nếu còn trong danh sách,
    // không thì tự chọn khi chỉ có đúng một khách khớp.
    void PopulateCustomers(const std::string& keepID);

    // Điền danh sách gói tập (giữ gói keepID nếu còn).
    void PopulatePackages(const std::string& keepID);

    // Tính lại khung "hạn mới dự kiến" và bật/tắt nút xác nhận.
    void UpdatePreview();

    void ConfirmClicked();

    std::string CurrentCustomerID() const;
    std::string CurrentPackageID() const;

    QLineEdit* searchEdit;
    QComboBox* customerCombo;
    QComboBox* packageCombo;
    QLabel* currentExpiryLabel;
    QLabel* packageInfoLabel;
    QLabel* newExpiryLabel;
    QLabel* baseNoteLabel;
    QPushButton* confirmButton;
    QLabel* closedLabel;
    QLabel* statusLabel;
};
