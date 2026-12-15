#pragma once
#include <QMainWindow>
#include <QString>

class QStackedWidget;
class Sidebar;

// Cửa sổ chính: Sidebar bên trái, QStackedWidget bên phải (mỗi trang một màn hình).
// B2: mỗi trang tạm là một QLabel ghi tên trang; các bước B4–B6 thay bằng trang thật.
// Đóng cửa sổ thì gọi SaveAll.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    // Thêm page vào stack và một nút cùng tên vào sidebar.
    void AddPage(const QString& title, QWidget* page);

    // Trang tạm: một QLabel ghi tên trang.
    QWidget* MakePlaceholderPage(const QString& title);

    Sidebar* sidebar;
    QStackedWidget* stack;
};
