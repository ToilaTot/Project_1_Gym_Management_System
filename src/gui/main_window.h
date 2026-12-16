#pragma once
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <string>

#include "models.h"

class QStackedWidget;
class Sidebar;

// Cửa sổ chính của một phiên đăng nhập: Sidebar bên trái, QStackedWidget bên phải
// (mỗi trang một màn hình). Chỉ có các nhóm menu đúng vai trò: nhân viên thấy
// Nhân viên + Chung, hội viên thấy Hội viên + Chung.
// Trang hiện là QLabel tạm; các bước B4–B6 thay bằng trang thật.
// Đóng cửa sổ thì gọi SaveAll.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    // username: staffID hoặc customerID đã đăng nhập đúng (có trong accounts).
    explicit MainWindow(const std::string& username, QWidget* parent = nullptr);

signals:
    // Người dùng bấm Đăng xuất (MainWindow tự đóng sau khi phát; ai nhận thì mở lại LoginWindow).
    void LogoutRequested();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    // Thêm một nhóm menu: tiêu đề nhóm và các trang của nhóm.
    void AddSection(const QString& title, const QStringList& pageTitles);

    // Thêm page vào stack và một nút cùng tên vào sidebar.
    void AddPage(const QString& title, QWidget* page);

    // Trang ứng với tên mục menu: trang thật nếu đã làm, không thì QLabel ghi tên trang.
    QWidget* MakePage(const QString& title);

    // Chuyển sang trang id (chọn nút menu tương ứng, gọi Refresh) và nhớ trang vừa rời.
    void ShowPage(int id);

    int previousPage = 0;   // trang để quay về khi bấm "Quay lại"
    std::string username;
    Role role;
    Sidebar* sidebar;
    QStackedWidget* stack;
};
