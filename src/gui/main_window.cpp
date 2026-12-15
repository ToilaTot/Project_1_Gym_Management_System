#include "main_window.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QStringList>
#include <QWidget>

#include "globals.h"
#include "sidebar.h"
#include "storage.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Quản lý phòng gym");
    resize(1100, 700);
    setMinimumSize(900, 600);

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    sidebar = new Sidebar(central);
    stack = new QStackedWidget(central);
    stack->setObjectName("pageStack");
    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);
    setCentralWidget(central);

    // Các màn hình theo bảng "Màn hình và hàm core tương ứng" trong PLAN.md.
    // B3 sẽ chỉ hiện nhóm phù hợp với Role của người đăng nhập.
    const QList<QPair<QString, QStringList>> sections = {
        {"NHÂN VIÊN", {"Quản lý khách hàng", "Gia hạn trực tiếp", "Duyệt yêu cầu gia hạn",
                       "Thẻ sắp hết hạn", "Thống kê đăng ký", "Quản lý bài tập",
                       "Thêm nhân viên"}},
        {"HỘI VIÊN", {"Thông tin của tôi", "Gửi yêu cầu gia hạn"}},
        {"CHUNG", {"Gợi ý bài tập", "Đổi mật khẩu"}},
    };
    for (const auto& section : sections) {
        sidebar->AddSection(section.first);
        for (const QString& title : section.second) AddPage(title, MakePlaceholderPage(title));
    }

    sidebar->SetFooter("Hôm nay: " + QString::fromStdString(today));
    connect(sidebar, &Sidebar::PageSelected, stack, &QStackedWidget::setCurrentIndex);
    stack->setCurrentIndex(0);
    sidebar->SelectButton(0);
}

void MainWindow::AddPage(const QString& title, QWidget* page) {
    int id = stack->addWidget(page);
    sidebar->AddButton(title, id);
}

QWidget* MainWindow::MakePlaceholderPage(const QString& title) {
    auto* label = new QLabel(title);
    label->setObjectName("placeholderPage");
    label->setAlignment(Qt::AlignCenter);
    return label;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    SaveAll();
    event->accept();
}
