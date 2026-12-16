#include "main_window.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QStringList>
#include <QWidget>

#include "customers_page.h"
#include "expiring_page.h"
#include "my_info_page.h"
#include "review_page.h"
#include "send_request_page.h"
#include "date_format.h"
#include "globals.h"
#include "page_base.h"
#include "renew_page.h"
#include "sidebar.h"
#include "storage.h"

// Tên mục menu của các trang đã làm thật (MakePage so tên để chọn trang).
static const QString PAGE_CUSTOMERS = "Quản lý khách hàng";
static const QString PAGE_RENEW = "Gia hạn trực tiếp";
static const QString PAGE_REVIEW = "Duyệt yêu cầu gia hạn";
static const QString PAGE_EXPIRING = "Thẻ sắp hết hạn";
static const QString PAGE_MY_INFO = "Thông tin của tôi";
static const QString PAGE_SEND_REQUEST = "Gửi yêu cầu gia hạn";

// Tên của người đăng nhập: nhân viên lấy trong staffs, hội viên lấy trong customers.
static QString NameOf(const std::string& username, Role role) {
    if (role == Role::STAFF) {
        auto it = staffs.find(username);
        if (it != staffs.end()) return QString::fromStdString(it->second.name);
    } else {
        auto it = customers.find(username);
        if (it != customers.end()) return QString::fromStdString(it->second.name);
    }
    return QString();
}

MainWindow::MainWindow(const std::string& username, QWidget* parent)
    : QMainWindow(parent), username(username), role(accounts.at(username).role) {
    QString ID = QString::fromStdString(username);
    QString name = NameOf(username, role);
    setWindowTitle("Quản lý phòng gym - " + (name.isEmpty() ? ID : name + " (" + ID + ")"));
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
    if (role == Role::STAFF) {
        sidebar->SetUser(name, ID, "Nhân viên");
        AddSection("NHÂN VIÊN", {PAGE_CUSTOMERS, PAGE_RENEW, PAGE_REVIEW,
                                 PAGE_EXPIRING, "Thống kê đăng ký", "Quản lý bài tập",
                                 "Thêm nhân viên"});
    } else {
        sidebar->SetUser(name, ID, "Hội viên");
        AddSection("HỘI VIÊN", {PAGE_MY_INFO, PAGE_SEND_REQUEST});
    }
    AddSection("CHUNG", {"Gợi ý bài tập", "Đổi mật khẩu"});

    sidebar->SetFooter("Hôm nay: " + ToDisplayDate(today));
    connect(sidebar, &Sidebar::PageSelected, this, &MainWindow::ShowPage);
    connect(sidebar, &Sidebar::LogoutClicked, this, &MainWindow::LogoutRequested);
    stack->setCurrentIndex(0);
    sidebar->SelectButton(0);
}

void MainWindow::ShowPage(int id) {
    if (id != stack->currentIndex()) previousPage = stack->currentIndex();
    stack->setCurrentIndex(id);
    sidebar->SelectButton(id);
    if (auto* page = qobject_cast<PageBase*>(stack->widget(id))) page->Refresh();   // dữ liệu mới nhất
}

void MainWindow::AddSection(const QString& title, const QStringList& pageTitles) {
    sidebar->AddSection(title);
    for (const QString& pageTitle : pageTitles) AddPage(pageTitle, MakePage(pageTitle));
}

void MainWindow::AddPage(const QString& title, QWidget* page) {
    int id = stack->addWidget(page);
    sidebar->AddButton(title, id);
}

QWidget* MainWindow::MakePage(const QString& title) {
    // Trang thật theo từng bước B4–B6; chưa làm thì là trang tạm.
    if (title == PAGE_CUSTOMERS) return new CustomersPage;
    if (title == PAGE_RENEW) return new RenewPage;
    if (title == PAGE_EXPIRING) return new ExpiringPage;
    if (title == PAGE_MY_INFO) return new MyInfoPage(username);
    if (title == PAGE_SEND_REQUEST) return new SendRequestPage(username);
    if (title == PAGE_REVIEW) {
        auto* page = new ReviewPage;
        connect(page, &ReviewPage::BackRequested, this, [this] { ShowPage(previousPage); });
        return page;
    }
    auto* label = new QLabel(title);
    label->setObjectName("placeholderPage");
    label->setAlignment(Qt::AlignCenter);
    return label;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    SaveAll();   // lưu sau mỗi phiên (đăng xuất hoặc đóng cửa sổ)
    event->accept();
}
