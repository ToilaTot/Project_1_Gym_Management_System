#pragma once
#include <string>

#include "page_base.h"

class QLabel;
class QLineEdit;

// Trang Đổi mật khẩu (cả hai vai trò): mật khẩu cũ, mật khẩu mới, nhập lại.
// Kiểm tra bằng IsValidPassword và đổi bằng SetPassword của core, cho tài khoản đang đăng nhập.
class ChangePasswordPage : public PageBase {
    Q_OBJECT

public:
    explicit ChangePasswordPage(const std::string& username, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void SubmitClicked();

    std::string username;
    QLineEdit* oldEdit;
    QLineEdit* newEdit;
    QLineEdit* confirmEdit;
    QLabel* statusLabel;
};
