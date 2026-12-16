#pragma once
#include "page_base.h"

class QLabel;
class QLineEdit;

// Trang Thêm nhân viên (nhân viên): nhập họ tên, tạo bằng AddStaff của core rồi hiện mã nhân viên
// và mật khẩu mặc định.
class AddStaffPage : public PageBase {
    Q_OBJECT

public:
    explicit AddStaffPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    void CreateClicked();

    QLineEdit* nameEdit;
    QLabel* resultLabel;
    QLabel* statusLabel;
};
