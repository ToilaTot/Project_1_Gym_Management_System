// Test các trang quản trị: menu theo vai trò, Tài khoản, Gói tập, Thống kê.
#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>

#include "accounts_page.h"
#include "auth.h"
#include "customers.h"
#include "date_utils.h"
#include "exercises_page.h"
#include "globals.h"
#include "customers_page.h"
#include "gui_app.h"
#include "login_window.h"
#include "main_window.h"
#include "packages.h"
#include "packages_page.h"
#include "renew_page.h"
#include "review_page.h"
#include "registrations.h"
#include "renewal.h"
#include "statistics_page.h"
#include "storage.h"
#include "test_helpers.h"

using namespace std;
namespace fs = std::filesystem;

static void ResetData() {
    customers.clear(); accounts.clear(); staffs.clear(); gymPackages.clear();
    exercises.clear(); transactions.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    renewQueueOpen = true;
    today = "16_12_2026";
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
    ExtendPrefixSum(ConvertToDays(today));
}

template <class W>
static W* Find(QWidget& parent, const char* objectName) {
    auto* w = parent.findChild<W*>(objectName);
    assert(w);
    return w;
}

static QString Text(QWidget& parent, const char* objectName) { return Find<QLabel>(parent, objectName)->text(); }
static void Click(QWidget& parent, const char* objectName) { Find<QPushButton>(parent, objectName)->click(); }
static void Type(QWidget& parent, const char* objectName, const QString& text) {
    Find<QLineEdit>(parent, objectName)->setText(text);
}

// Chạy trigger() (mở hộp thoại modal bằng exec) và gọi handler(hộp thoại); handler phải đóng nó.
static void WithModal(const function<void(QWidget&)>& handler, const function<void()>& trigger) {
    bool ran = false;
    QTimer::singleShot(0, [&] {
        QWidget* w = QApplication::activeModalWidget();
        assert(w && "không có hộp thoại modal nào mở");
        handler(*w);
        ran = true;
    });
    trigger();
    assert(ran);
}

static void SaveShot(QWidget& w, const QString& name) {
    QString dir = qEnvironmentVariable("GYM_SHOT_DIR");
    if (dir.isEmpty()) return;
    QCoreApplication::processEvents();
    w.grab().save(QDir(dir).filePath(name + ".png"));
}

static QStringList NavTexts(QWidget& window) {
    QStringList texts;
    for (QPushButton* b : window.findChildren<QPushButton*>("navButton")) texts << b->text();
    return texts;
}

// Chọn dòng có ô đầu bằng key.
static void SelectRow(QTableWidget* table, const QString& key) {
    for (int row = 0; row < table->rowCount(); row++)
        if (table->item(row, 0)->text() == key) { table->selectRow(row); return; }
    assert(false && "không thấy dòng cần chọn");
}

static void TestAdminMenu() {
    ResetData();
    string staffID = AddTestStaff("Tran Quan Ly");
    AddTestAdmin();
    MainWindow admin("admin");
    admin.show();
    assert(NavTexts(admin) == QStringList({"Quản lý khách hàng", "Gia hạn trực tiếp", "Duyệt yêu cầu gia hạn",
                                           "Thẻ sắp hết hạn", "Thống kê đăng ký", "Tài khoản", "Gói tập",
                                           "Bài tập", "Thống kê", "Gợi ý bài tập", "Đổi mật khẩu"}));
    auto* stack = Find<QStackedWidget>(admin, "pageStack");
    assert(stack->count() == 11);
    assert(qobject_cast<AccountsPage*>(stack->widget(5)) && qobject_cast<PackagesPage*>(stack->widget(6)));
    assert(qobject_cast<ExercisesPage*>(stack->widget(7)) && qobject_cast<StatisticsPage*>(stack->widget(8)));
    bool hasSection = false;
    for (QLabel* l : admin.findChildren<QLabel*>("sectionTitle")) hasSection |= l->text() == "QUẢN TRỊ";
    assert(hasSection);
    QCoreApplication::processEvents();
    auto* scroll = admin.findChild<QScrollArea*>("navScroll");
    assert(admin.height() == 700 && scroll && scroll->verticalScrollBar()->maximum() == 0);   // không phải cuộn

    MainWindow staff(staffID);
    assert(!staff.findChild<AccountsPage*>() && !staff.findChild<PackagesPage*>() &&
           !staff.findChild<StatisticsPage*>());
    for (QLabel* l : staff.findChildren<QLabel*>("sectionTitle")) assert(l->text() != "QUẢN TRỊ");
}

static void TestAccountsPage() {
    ResetData();
    AddTestAdmin();
    AccountsPage page("admin");
    page.resize(900, 600);
    page.show();
    auto* table = Find<QTableWidget>(page, "accountTable");
    auto* lock = Find<QPushButton>(page, "lockButton");
    auto* reset = Find<QPushButton>(page, "resetButton");
    auto* remove = Find<QPushButton>(page, "removeButton");
    assert(table->rowCount() == 1 && !lock->isEnabled() && !reset->isEnabled() && !remove->isEnabled());

    // Không tự khóa, tự xóa
    SelectRow(table, "admin");
    assert(!lock->isEnabled() && !remove->isEnabled() && reset->isEnabled());

    // Thêm: lỗi của core hiện trong hộp thoại, rồi thêm đúng
    WithModal([](QWidget& dlg) {
        auto rejected = [&](const QString& name, const QString& username, const QString& message) {
            Type(dlg, "accountNameEdit", name);
            Type(dlg, "accountUsernameEdit", username);
            Click(dlg, "okButton");
            assert(dlg.isVisible() && Text(dlg, "errorLabel").contains(message));
        };
        rejected("", "", "Tên không hợp lệ");
        rejected("Le Ha", "a b", "Tên đăng nhập không hợp lệ");
        rejected("Le Ha", "admin", "đã tồn tại");
        Type(dlg, "accountUsernameEdit", "");
        Click(dlg, "okButton");
    }, [&] { Click(page, "addButton"); });
    assert(table->rowCount() == 2 && accounts.at("NV001").role == Role::STAFF);
    assert(Text(page, "statusLabel").contains("NV001"));

    WithModal([](QWidget& dlg) {
        Find<QComboBox>(dlg, "roleCombo")->setCurrentIndex(1);
        Type(dlg, "accountNameEdit", "Sếp");
        Click(dlg, "okButton");                      // admin bắt buộc có tên đăng nhập
        assert(dlg.isVisible());
        Type(dlg, "accountUsernameEdit", "boss");
        Click(dlg, "okButton");
    }, [&] { Click(page, "addButton"); });
    assert(IsAdmin("boss") && table->rowCount() == 3);

    // Khóa: Hủy thì giữ, đồng ý thì khóa (nút xác nhận màu xanh), bấm lại để mở khóa
    SelectRow(table, "NV001");
    WithModal([](QWidget& box) { Click(box, "secondaryButton"); }, [&] { lock->click(); });
    assert(!accounts.at("NV001").locked);
    WithModal([](QWidget& box) { Click(box, "okButton"); }, [&] { lock->click(); });
    assert(accounts.at("NV001").locked && lock->text() == "Mở khóa");
    SaveShot(page, "admin_accounts");
    lock->click();                                   // mở khóa không cần xác nhận
    assert(!accounts.at("NV001").locked && lock->text() == "Khóa");

    // Đặt lại mật khẩu
    accounts["NV001"].password = "doi";
    WithModal([](QWidget& box) { Click(box, "okButton"); }, [&] { reset->click(); });
    assert(accounts.at("NV001").password == "NV001");

    // Xóa: Hủy thì giữ, xác nhận thì xóa
    WithModal([](QWidget& box) {
        assert(qobject_cast<QMessageBox*>(&box)->text().contains("NV001"));
        Click(box, "secondaryButton");
    }, [&] { remove->click(); });
    assert(accounts.count("NV001"));
    WithModal([](QWidget& box) { Click(box, "dangerButton"); }, [&] { remove->click(); });
    assert(!accounts.count("NV001") && !staffs.count("NV001") && table->rowCount() == 2);
    assert(!remove->isEnabled());
}

static void TestPackagesPage() {
    ResetData();
    AddTestAdmin();
    assert(!CreateCustomer("An", "0901", "1M").empty());
    PackagesPage page("admin");
    page.resize(900, 600);
    page.show();
    auto* table = Find<QTableWidget>(page, "packageTable");
    assert(table->rowCount() == 2 && table->item(0, 0)->text() == "1M");
    assert(table->item(0, 3)->text() == "300.000 VNĐ" && table->item(0, 4)->text() == "1");

    WithModal([](QWidget& dlg) {
        auto rejected = [&](const QString& id, const QString& name, const QString& days,
                            const QString& price, const QString& message) {
            Type(dlg, "packageIdEdit", id);
            Type(dlg, "packageNameEdit", name);
            Type(dlg, "packageDaysEdit", days);
            Type(dlg, "packagePriceEdit", price);
            Click(dlg, "okButton");
            assert(dlg.isVisible() && Text(dlg, "errorLabel").contains(message));
        };
        rejected("1M", "X", "30", "1", "đã tồn tại");
        rejected("a b", "X", "30", "1", "Mã không hợp lệ");
        rejected("6M", "", "30", "1", "Tên không hợp lệ");
        rejected("6M", "X", "abc", "1", "Thời hạn phải là số nguyên");
        rejected("6M", "X", "0", "1", "ngoài giới hạn");
        rejected("6M", "X", "30", "1.5", "Giá phải là số nguyên");
        rejected("6M", "X", "30", "-1", "Giá phải là số nguyên");
        Type(dlg, "packagePriceEdit", "1.500.000");
        Type(dlg, "packageDaysEdit", "180");
        Type(dlg, "packageNameEdit", "Goi 6 thang");
        Click(dlg, "okButton");
    }, [&] { Click(page, "addButton"); });
    assert(gymPackages.at("6M").price == 1500000 && table->rowCount() == 3);

    SelectRow(table, "6M");
    WithModal([](QWidget& dlg) {
        assert(!dlg.findChild<QLineEdit*>("packageIdEdit"));      // mã không sửa được
        assert(Find<QLineEdit>(dlg, "packagePriceEdit")->text() == "1500000");
        Type(dlg, "packagePriceEdit", "1600000");
        Click(dlg, "okButton");
    }, [&] { Click(page, "editButton"); });
    assert(gymPackages.at("6M").price == 1600000);

    // Gói đang dùng: xác nhận xong vẫn bị core từ chối
    SelectRow(table, "1M");
    WithModal([](QWidget& box) { Click(box, "dangerButton"); }, [&] { Click(page, "removeButton"); });
    assert(gymPackages.count("1M") && Text(page, "statusLabel").contains("đang có hội viên"));
    SaveShot(page, "admin_packages");

    SelectRow(table, "6M");
    WithModal([](QWidget& box) { Click(box, "secondaryButton"); }, [&] { Click(page, "removeButton"); });
    assert(gymPackages.count("6M"));
    WithModal([](QWidget& box) { Click(box, "dangerButton"); }, [&] { Click(page, "removeButton"); });
    assert(!gymPackages.count("6M") && table->rowCount() == 2);
}

static void TestStatisticsPage() {
    ResetData();
    AddTestAdmin();
    StatisticsPage page("admin");
    page.resize(900, 600);
    page.show();
    assert(Text(page, "totalValue") == "0" && Text(page, "revenueValue") == "0 VNĐ");

    assert(!CreateCustomer("An", "0901", "1M").empty());
    assert(!CreateCustomer("Binh", "0902", "3M").empty());
    page.Refresh();
    assert(Text(page, "totalValue") == "2" && Text(page, "revenueValue") == "1.100.000 VNĐ");
    for (const char* removed : {"activeValue", "soonValue", "expiredValue"})
        assert(!page.findChild<QLabel*>(removed));
    auto* table = Find<QTableWidget>(page, "statisticsTable");
    QStringList headers;
    for (int col = 0; col < table->columnCount(); col++) headers << table->horizontalHeaderItem(col)->text();
    assert(headers == QStringList({"Gói", "Tên gói", "Hội viên", "Lượt mua", "Doanh thu"}));
    assert(table->rowCount() == 2 && table->item(1, 0)->text() == "3M");
    assert(table->item(1, 2)->text() == "1" && table->item(1, 3)->text() == "1");
    assert(table->item(1, 4)->text() == "800.000 VNĐ");

    // Doanh thu theo tháng: mặc định tháng hiện tại (16/12/2026), năm từ 2026 về 2000
    auto* month = Find<QComboBox>(page, "monthCombo");
    auto* year = Find<QComboBox>(page, "yearCombo");
    auto shows = [&](const QString& revenue, const QString& sales) {
        return Text(page, "monthRevenueValue") == revenue && Text(page, "monthSalesValue") == sales;
    };
    assert(month->currentData().toInt() == 12 && year->currentData().toInt() == 2026);
    assert(year->itemData(0).toInt() == 2026 && year->itemData(year->count() - 1).toInt() == 2000);
    assert(shows("1.100.000 VNĐ", "2"));
    transactions.push_back({"29_2_2024", "KH000001", "1M", 250000});
    month->setCurrentIndex(month->findData(2));           // 2/2026: không có giao dịch
    assert(shows("0 VNĐ", "0"));
    year->setCurrentIndex(year->findData(2024));          // đổi năm giữ nguyên tháng
    assert(month->currentData().toInt() == 2 && shows("250.000 VNĐ", "1"));
    page.Refresh();                                       // chuyển trang rồi quay lại: giữ lựa chọn
    assert(month->currentData().toInt() == 2 && year->currentData().toInt() == 2024);
    SaveShot(page, "admin_statistics");
}

// Danh sách xổ xuống nằm ngay dưới ô, hiện min(4, số mục) dòng, có thanh cuộn khi nhiều hơn.
static void CheckPopup(QComboBox* combo) {
    combo->showPopup();
    QCoreApplication::processEvents();
    QAbstractItemView* view = combo->view();
    QWidget* popup = view->window();
    assert(popup->isVisible() && popup != combo->window());
    int gap = popup->mapToGlobal(QPoint(0, 0)).y() - combo->mapToGlobal(QPoint(0, combo->height())).y();
    assert(gap >= -1 && gap <= 2);
    int shown = 0;                                         // số dòng hiện trọn vẹn
    for (int row = 0; row < combo->count(); row++) {
        QRect r = view->visualRect(combo->model()->index(row, 0));
        if (r.height() > 0 && view->viewport()->rect().contains(r)) shown++;
    }
    assert(shown == qMin(4, combo->count()));
    assert(view->verticalScrollBar()->isVisible() == (combo->count() > 4));
    combo->hidePopup();
}

static void TestComboPopups() {
    ResetData();
    AddTestAdmin();
    for (int i = 0; i < 6; i++) assert(!CreateCustomer("Khach", "", "1M").empty());
    MainWindow window("admin");
    window.show();
    auto* stack = Find<QStackedWidget>(window, "pageStack");
    auto nav = window.findChildren<QPushButton*>("navButton");
    nav[8]->click();
    CheckPopup(Find<QComboBox>(*stack->currentWidget(), "monthCombo"));      // 12 tháng
    CheckPopup(Find<QComboBox>(*stack->currentWidget(), "yearCombo"));       // 27 năm
    nav[1]->click();
    CheckPopup(Find<QComboBox>(*stack->currentWidget(), "customerCombo"));   // 6 khách
    CheckPopup(Find<QComboBox>(*stack->currentWidget(), "packageCombo"));    // 2 gói: không cuộn
    for (QComboBox* combo : window.findChildren<QComboBox*>()) assert(combo->maxVisibleItems() == 4);
}

// Đầu năm: năm hiện tại chỉ có các tháng đến tháng hiện tại.
static void TestStatisticsMonthLimit() {
    ResetData();
    AddTestAdmin();
    today = "10_3_2027";
    transactions.push_back({"5_3_2027", "KH000001", "1M", 300000});
    transactions.push_back({"5_11_2026", "KH000001", "3M", 800000});
    StatisticsPage page("admin");
    auto* month = Find<QComboBox>(page, "monthCombo");
    auto* year = Find<QComboBox>(page, "yearCombo");
    assert(month->count() == 3 && month->currentData().toInt() == 3 && month->findData(4) < 0);
    assert(Text(page, "monthRevenueValue") == "300.000 VNĐ");
    year->setCurrentIndex(year->findData(2026));
    assert(month->count() == 12 && month->currentData().toInt() == 3);
    month->setCurrentIndex(month->findData(11));
    assert(Text(page, "monthRevenueValue") == "800.000 VNĐ" && Text(page, "monthSalesValue") == "1");
    year->setCurrentIndex(year->findData(2027));          // tháng 11/2027 chưa tới: lùi về tháng 3
    assert(month->count() == 3 && month->currentData().toInt() == 3);
    assert(Text(page, "monthRevenueValue") == "300.000 VNĐ");

    // Không phải admin thì không thấy số liệu
    StatisticsPage staffPage(AddTestStaff("Nhan vien"));
    assert(Text(staffPage, "revenueValue") == "0 VNĐ" && Text(staffPage, "monthRevenueValue") == "0 VNĐ");
}

// Sửa gói đang có yêu cầu chờ: hộp thoại báo lỗi khi đổi giá, chấp nhận khi chỉ đổi tên.
static void TestEditPackageInRequest() {
    ResetData();
    AddTestAdmin();
    assert(!CreateCustomer("An", "0901", "1M").empty());
    assert(SendRenewRequest("KH000001", "3M"));
    PackagesPage page("admin");
    page.show();
    SelectRow(Find<QTableWidget>(page, "packageTable"), "3M");
    WithModal([](QWidget& dlg) {
        Type(dlg, "packagePriceEdit", "900000");
        Click(dlg, "okButton");
        assert(dlg.isVisible() && Text(dlg, "errorLabel").contains("Gói đang có 1 yêu cầu gia hạn chờ duyệt"));
        SaveShot(dlg, "admin_package_in_request");
        Type(dlg, "packagePriceEdit", "800000");
        Type(dlg, "packageNameEdit", "Goi quy");
        Click(dlg, "okButton");
    }, [&] { Click(page, "editButton"); });
    assert(gymPackages.at("3M").price == 800000 && gymPackages.at("3M").name == "Goi quy");
}

// Đóng, mở hàng đợi ở trang Gói tập và trang Duyệt; dải nhắc và các nút trong cửa sổ admin.
static void TestQueuePanel() {
    ResetData();
    AddTestAdmin();
    string staffID = AddTestStaff("Tran Quan Ly");
    assert(!CreateCustomer("An", "0901", "1M").empty());
    assert(SendRenewRequest("KH000001", "3M"));
    MainWindow admin("admin");
    admin.show();
    auto* stack = Find<QStackedWidget>(admin, "pageStack");
    auto nav = admin.findChildren<QPushButton*>("navButton");
    auto* notice = Find<QLabel>(admin, "queueNotice");
    assert(notice->isHidden());

    nav[6]->click();                                      // trang Gói tập
    QWidget& packages = *stack->currentWidget();
    assert(Text(packages, "queueStateLabel") == "Hàng đợi: Đang mở (1 yêu cầu chờ)");
    assert(Find<QPushButton>(packages, "queueToggleButton")->text() == "Đóng hàng đợi");
    WithModal([](QWidget& box) { Click(box, "secondaryButton"); }, [&] { Click(packages, "queueToggleButton"); });
    assert(renewQueueOpen && notice->isHidden());         // Hủy: không đổi
    WithModal([](QWidget& box) { Click(box, "okButton"); }, [&] { Click(packages, "queueToggleButton"); });
    assert(!renewQueueOpen && !notice->isHidden() && notice->text() == QUEUE_CLOSED_ADMIN_TEXT);
    assert(Text(packages, "queueStateLabel") == "Hàng đợi: Đã đóng (1 yêu cầu chờ)");
    assert(Find<QPushButton>(packages, "queueToggleButton")->text() == "Mở hàng đợi");

    nav[0]->click();                                      // Quản lý khách hàng: Thêm bị chặn, không mở hộp thoại
    QWidget& customersPage = *stack->currentWidget();
    Click(customersPage, "addButton");
    assert(!QApplication::activeModalWidget() && Text(customersPage, "statusLabel") == QUEUE_CLOSED_CUSTOMER_TEXT);
    assert(customers.size() == 1);

    nav[1]->click();                                      // Gia hạn trực tiếp: báo lý do, khóa nút
    QWidget& renew = *stack->currentWidget();
    auto* customer = Find<QComboBox>(renew, "customerCombo");
    auto* package = Find<QComboBox>(renew, "packageCombo");
    customer->setCurrentIndex(customer->findData("KH000001"));
    package->setCurrentIndex(package->findData("1M"));
    assert(!Find<QPushButton>(renew, "confirmRenewButton")->isEnabled());
    assert(!Find<QLabel>(renew, "queueClosedLabel")->isHidden());
    assert(Text(renew, "queueClosedLabel") == QUEUE_CLOSED_RENEW_TEXT);

    nav[2]->click();                                      // Duyệt: vẫn đồng ý được, số yêu cầu giảm
    QWidget& review = *stack->currentWidget();
    assert(Text(review, "queueStateLabel") == "Hàng đợi: Đã đóng (1 yêu cầu chờ)");
    Click(review, "approveButton");
    assert(renewQueue.empty() && transactions.size() == 2);
    assert(Text(review, "queueStateLabel") == "Hàng đợi: Đã đóng (0 yêu cầu chờ)");

    // Nhân viên: thấy dải thông báo, không có khung đóng/mở
    {
        MainWindow staff(staffID);
        assert(!Find<QLabel>(staff, "queueNotice")->isHidden());
        assert(Text(staff, "queueNotice") == QUEUE_CLOSED_STAFF_TEXT);
        assert(!staff.findChild<QPushButton*>("queueToggleButton"));
    }

    WithModal([](QWidget& box) { Click(box, "okButton"); }, [&] { Click(review, "queueToggleButton"); });
    assert(renewQueueOpen && notice->isHidden());
    nav[0]->click();
    assert(Find<QLabel>(customersPage, "statusLabel")->isHidden());   // thông báo cũ đã mất
    nav[1]->click();
    assert(Find<QPushButton>(renew, "confirmRenewButton")->isEnabled());
    assert(Find<QLabel>(renew, "queueClosedLabel")->isHidden());
}

// Admin đăng nhập khi hàng đợi đóng: hộp thoại nhắc, mỗi lần đăng nhập; nhân viên không có hộp thoại.
static void TestLoginNotice() {
    ResetData();
    AddTestAdmin();
    AddTestStaff("Tran Quan Ly");                          // NV001
    LoginWindow login;
    ConnectLoginFlow(login);
    auto loginAs = [&](const char* user, const char* password) {
        login.show();
        Type(login, "usernameEdit", user);
        Type(login, "passwordEdit", password);
        Click(login, "loginButton");
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* window = qobject_cast<MainWindow*>(w); window && window->isVisible()) return window;
        assert(false && "không mở được cửa sổ chính");
        return (MainWindow*)nullptr;
    };
    auto finish = [&](MainWindow* window) {
        Click(*window, "logoutButton");
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    };

    MainWindow* window = loginAs("admin", "admin123");
    assert(!window->findChild<QMessageBox*>("noticeBox"));  // đang mở: không nhắc
    finish(window);

    renewQueueOpen = false;
    for (int time = 0; time < 2; time++) {
        window = loginAs("admin", "admin123");
        auto* box = window->findChild<QMessageBox*>("noticeBox");
        assert(box && box->isVisible() && box->isModal() && box->text() == QUEUE_CLOSED_ADMIN_TEXT);
        Click(*box, "okButton");
        assert(!box->isVisible() && !Find<QLabel>(*window, "queueNotice")->isHidden());
        finish(window);
    }
    window = loginAs("NV001", "NV001");
    assert(!window->findChild<QMessageBox*>("noticeBox") && !Find<QLabel>(*window, "queueNotice")->isHidden());
    finish(window);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);

    // Cửa sổ gọi SaveAll khi đóng: ghi vào thư mục tạm, không đụng data/ thật.
    dataDir = (fs::temp_directory_path() / "gym_test_gui_admin").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    TestAdminMenu();
    TestAccountsPage();
    TestPackagesPage();
    TestStatisticsPage();
    TestStatisticsMonthLimit();
    TestComboPopups();
    TestEditPackageInRequest();
    TestQueuePanel();
    TestLoginNotice();

    fs::remove_all(dataDir);
    cout << "test_gui_admin: OK\n";
    return 0;
}
