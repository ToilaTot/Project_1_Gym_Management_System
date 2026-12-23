#include "main_window.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include "accounts_page.h"
#include "change_password_page.h"
#include "exercises_page.h"
#include "packages_page.h"
#include "statistics_page.h"
#include "stats_page.h"
#include "suggest_page.h"
#include "customers_page.h"
#include "expiring_page.h"
#include "my_info_page.h"
#include "review_page.h"
#include "send_request_page.h"
#include "date_format.h"
#include "globals.h"
#include "page_base.h"
#include "queue_panel.h"
#include "renew_page.h"
#include "renewal.h"
#include "sidebar.h"
#include "storage.h"

// Tên mục menu của các trang (MakePage so tên để chọn trang).
static const QString PAGE_CUSTOMERS = "Quản lý khách hàng";
static const QString PAGE_RENEW = "Gia hạn trực tiếp";
static const QString PAGE_REVIEW = "Duyệt yêu cầu gia hạn";
static const QString PAGE_EXPIRING = "Thẻ sắp hết hạn";
static const QString PAGE_MY_INFO = "Thông tin của tôi";
static const QString PAGE_SEND_REQUEST = "Gửi yêu cầu gia hạn";
static const QString PAGE_STATS = "Thống kê đăng ký";
static const QString PAGE_ACCOUNTS = "Tài khoản";                 // bốn trang của admin
static const QString PAGE_PACKAGES = "Gói tập";
static const QString PAGE_EXERCISES = "Bài tập";
static const QString PAGE_STATISTICS = "Thống kê";
static const QString PAGE_EXERCISE_LIST = "Danh sách bài tập";     // nhân viên: chỉ xem
static const QString PAGE_SUGGEST = "Gợi ý bài tập";
static const QString PAGE_PASSWORD = "Đổi mật khẩu";

// Tên của người đăng nhập: hội viên lấy trong customers, nhân viên và admin lấy trong staffs.
static QString NameOf(const std::string& username, Role role) {
    if (role != Role::MEMBER) {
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
    queueNotice = new QLabel(central);
    queueNotice->setObjectName("queueNotice");
    queueNotice->setWordWrap(true);
    auto* content = new QVBoxLayout();
    content->setSpacing(0);
    content->addWidget(queueNotice);
    content->addWidget(stack, 1);
    layout->addWidget(sidebar);
    layout->addLayout(content, 1);
    setCentralWidget(central);

    // Các màn hình theo bảng "Màn hình và hàm core tương ứng" trong PLAN.md.
    if (role != Role::MEMBER) {
        sidebar->SetUser(name, ID, role == Role::ADMIN ? "Quản trị viên" : "Nhân viên");
        if (role == Role::ADMIN) sidebar->SetCompact();
        QStringList pages = {PAGE_CUSTOMERS, PAGE_RENEW, PAGE_REVIEW, PAGE_EXPIRING, PAGE_STATS};
        if (role == Role::STAFF) pages << PAGE_EXERCISE_LIST;   // admin quản lý bài tập ở nhóm QUẢN TRỊ
        AddSection("NHÂN VIÊN", pages);
        if (role == Role::ADMIN)
            AddSection("QUẢN TRỊ", {PAGE_ACCOUNTS, PAGE_PACKAGES, PAGE_EXERCISES, PAGE_STATISTICS});
    } else {
        sidebar->SetUser(name, ID, "Hội viên");
        AddSection("HỘI VIÊN", {PAGE_MY_INFO, PAGE_SEND_REQUEST});
    }
    AddSection("CHUNG", {PAGE_SUGGEST, PAGE_PASSWORD});

    sidebar->SetFooter("Hôm nay: " + ToDisplayDate(today));
    connect(sidebar, &Sidebar::PageSelected, this, &MainWindow::ShowPage);
    connect(sidebar, &Sidebar::LogoutClicked, this, &MainWindow::LogoutRequested);
    for (QueuePanel* panel : findChildren<QueuePanel*>())
        connect(panel, &QueuePanel::QueueChanged, this, &MainWindow::UpdateQueueNotice);
    UpdateQueueNotice();
    stack->setCurrentIndex(0);
    sidebar->SelectButton(0);
}

void MainWindow::UpdateQueueNotice() {
    queueNotice->setText(role == Role::ADMIN ? QUEUE_CLOSED_ADMIN_TEXT : QUEUE_CLOSED_STAFF_TEXT);
    queueNotice->setVisible(role != Role::MEMBER && !renewQueueOpen);   // hội viên: báo ở trang gửi yêu cầu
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
    if (title == PAGE_STATS) return new StatsPage;
    if (title == PAGE_ACCOUNTS) return new AccountsPage(username);
    if (title == PAGE_PACKAGES) return new PackagesPage(username);
    if (title == PAGE_STATISTICS) return new StatisticsPage(username);
    if (title == PAGE_EXERCISES || title == PAGE_EXERCISE_LIST) return new ExercisesPage(username);
    if (title == PAGE_SUGGEST) return new SuggestPage(role == Role::ADMIN);
    if (title == PAGE_PASSWORD) return new ChangePasswordPage(username);
    if (title == PAGE_CUSTOMERS) return new CustomersPage;
    if (title == PAGE_RENEW) return new RenewPage;
    if (title == PAGE_EXPIRING) return new ExpiringPage;
    if (title == PAGE_MY_INFO) return new MyInfoPage(username);
    if (title == PAGE_SEND_REQUEST) return new SendRequestPage(username);
    if (title == PAGE_REVIEW) {
        auto* page = new ReviewPage(username);
        connect(page, &ReviewPage::BackRequested, this, [this] { ShowPage(previousPage); });
        return page;
    }
    Q_UNREACHABLE_RETURN(nullptr);   // mọi mục menu đều có trang
}

void MainWindow::closeEvent(QCloseEvent* event) {
    SaveAll();   // lưu sau mỗi phiên (đăng xuất hoặc đóng cửa sổ)
    event->accept();
}
