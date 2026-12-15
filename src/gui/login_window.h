#pragma once
#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;

// Cửa sổ đăng nhập: ô mã, ô mật khẩu (ẩn ký tự), nút Đăng nhập; Enter cũng đăng nhập.
// Kiểm tra bằng CheckLogin của core. Sai thì báo lỗi ngay trên cửa sổ, đúng thì phát LoggedIn.
class LoginWindow : public QWidget {
    Q_OBJECT

public:
    explicit LoginWindow(QWidget* parent = nullptr);

    // Xóa ô mật khẩu và thông báo lỗi, đặt con trỏ vào ô phù hợp (dùng khi đăng xuất quay về).
    void Reset();

signals:
    // Đăng nhập đúng; username là staffID hoặc customerID.
    void LoggedIn(const QString& username);

private:
    void TryLogin();
    void ShowError(const QString& message);

    QLineEdit* usernameEdit;
    QLineEdit* passwordEdit;
    QLabel* errorLabel;
};
