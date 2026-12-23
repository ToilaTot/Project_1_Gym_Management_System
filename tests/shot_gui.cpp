// Chụp ảnh mọi màn hình của gym_gui cho báo cáo (B7). Không phải test, không chạy trong ctest.
// Dùng bản sao của data/ trong thư mục tạm, nên dữ liệu thật không bị đổi.
//
// Chạy từ thư mục gốc dự án, sau khi build (Git Bash):
//   GYM_SHOT_DIR=docs/screenshots QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts ./build/shot_gui.exe
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>

#include "accounts.h"
#include "expiry_delegate.h"
#include "globals.h"
#include "gui_app.h"
#include "login_window.h"
#include "main_window.h"
#include "sidebar.h"
#include "storage.h"

namespace fs = std::filesystem;

static QString shotDir;

static void Require(bool ok, const char* what) {
    if (ok) return;
    std::cerr << "Lỗi: " << what << "\n";
    std::exit(1);
}

template <class W>
static W* Find(QWidget& parent, const char* objectName) {
    auto* w = parent.findChild<W*>(objectName);
    Require(w != nullptr, objectName);
    return w;
}

static void Type(QWidget& parent, const char* objectName, const QString& text) {
    Find<QLineEdit>(parent, objectName)->setText(text);
}

static void Click(QWidget& parent, const char* objectName) {
    Find<QPushButton>(parent, objectName)->click();
}

static void Shot(QWidget& w, const char* name) {
    QCoreApplication::processEvents();
    QString file = QDir(shotDir).filePath(QString(name) + ".png");
    Require(w.grab().save(file), name);
    std::cout << name << ".png\n";
}

// Chuyển sang trang id bằng nút menu (như người dùng bấm), trả về trang đó.
static QWidget& Open(MainWindow& window, int id) {
    window.findChildren<QPushButton*>("navButton").at(id)->click();
    auto* stack = Find<QStackedWidget>(window, "pageStack");
    Require(stack->currentIndex() == id, "không chuyển được trang");
    QCoreApplication::processEvents();
    return *stack->currentWidget();
}

static void ShootLogin() {
    LoginWindow login;
    login.show();
    Shot(login, "01_dang_nhap");
    Type(login, "usernameEdit", "NV001");
    Type(login, "passwordEdit", "sai-mat-khau");
    Click(login, "loginButton");
    Require(!Find<QLabel>(login, "errorLabel")->isHidden(), "chưa hiện lỗi đăng nhập");
    Shot(login, "02_dang_nhap_loi");
}

static void ShootStaff() {
    MainWindow window("NV001");
    window.show();
    QCoreApplication::processEvents();
    auto* sidebar = window.findChild<Sidebar*>();
    Require(sidebar != nullptr, "sidebar");
    Shot(*sidebar, "03_menu_nhan_vien");

    QWidget& customersPage = Open(window, 0);
    // Chọn thẻ sắp hết hạn đầu tiên và cuộn tới đó, để ảnh có dòng đỏ.
    auto* table = Find<QTableWidget>(customersPage, "customerTable");
    int soonRow = 0;
    while (soonRow < table->rowCount() && !table->item(soonRow, 0)->data(ExpiryDelegate::SOON_ROLE).toBool()) soonRow++;
    Require(soonRow < table->rowCount(), "không có thẻ sắp hết hạn, chạy lại gen_sample_data");
    table->selectRow(soonRow);
    table->scrollToItem(table->item(soonRow, 0));
    Shot(window, "04_quan_ly_khach_hang");

    QWidget& renew = Open(window, 1);
    auto* customer = Find<QComboBox>(renew, "customerCombo");
    customer->setCurrentIndex(customer->findData("KH000001"));
    auto* package = Find<QComboBox>(renew, "packageCombo");
    package->setCurrentIndex(package->findData("3M"));
    Require(Find<QPushButton>(renew, "confirmRenewButton")->isEnabled(), "chưa có xem trước gia hạn");
    Shot(window, "05_gia_han_truc_tiep");

    QWidget& review = Open(window, 2);
    Require(Find<QPushButton>(review, "approveButton")->isEnabled(), "không có yêu cầu chờ duyệt");
    Shot(window, "06_duyet_yeu_cau");

    QWidget& expiring = Open(window, 3);
    Require(Find<QTableWidget>(expiring, "expiringTable")->rowCount() > 0, "không có thẻ sắp hết hạn");
    Shot(window, "07_the_sap_het_han");

    QWidget& stats = Open(window, 4);
    Find<QDateEdit>(stats, "startDateEdit")->setDate(QDate(2026, 6, 1));
    Click(stats, "computeButton");
    Require(!Find<QLabel>(stats, "resultLabel")->isHidden(), "thống kê chưa có kết quả");
    Shot(window, "08_thong_ke_dang_ky");

    QWidget& exercisesPage = Open(window, 5);
    Require(Find<QTableWidget>(exercisesPage, "exerciseTable")->rowCount() > 0, "không có bài tập");
    Shot(window, "09_danh_sach_bai_tap");

    QWidget& suggest = Open(window, 6);
    Type(suggest, "weightEdit", "60");
    Type(suggest, "minutesEdit", "60");
    Click(suggest, "suggestButton");
    Require(Find<QLabel>(suggest, "combinationLabel")->text() == "Tổ hợp 1/2",
            "gợi ý phải có 2 tổ hợp và đang hiện tổ hợp 1/2");
    Shot(window, "11_goi_y_bai_tap");

    QWidget& password = Open(window, 7);
    Type(password, "oldPasswordEdit", "NV001");
    Type(password, "newPasswordEdit", "matkhaumoi");
    Type(password, "confirmPasswordEdit", "matkhaumoi");
    Shot(window, "12_doi_mat_khau");
}

static void ShootMember() {
    MainWindow window("KH000001");
    window.show();
    QCoreApplication::processEvents();
    auto* sidebar = window.findChild<Sidebar*>();
    Require(sidebar != nullptr, "sidebar");
    Shot(*sidebar, "13_menu_hoi_vien");

    Open(window, 0);
    Shot(window, "14_thong_tin_cua_toi");

    QWidget& request = Open(window, 1);
    auto* package = Find<QComboBox>(request, "requestPackageCombo");
    package->setCurrentIndex(package->findData("3M"));
    Require(Find<QPushButton>(request, "sendRequestButton")->isEnabled(), "không gửi được yêu cầu");
    Shot(window, "15_gui_yeu_cau");
}

// Các màn hình của admin. Thêm vài tài khoản vào bản sao dữ liệu để trang Tài khoản có nội dung.
static void ShootAdmin() {
    std::string thuNgan, quanLy;
    Require(AddAccount("admin", Role::STAFF, "Nguyễn Thị Lan", "", thuNgan) == AdminError::OK, "thêm nhân viên");
    Require(AddAccount("admin", Role::ADMIN, "Trần Văn Quân", "quanly", quanLy) == AdminError::OK, "thêm admin");
    Require(SetAccountLocked("admin", thuNgan, true) == AdminError::OK, "khóa tài khoản");

    MainWindow window("admin");
    window.show();
    QCoreApplication::processEvents();
    auto* sidebar = window.findChild<Sidebar*>();
    Require(sidebar != nullptr, "sidebar");
    Shot(*sidebar, "16_menu_quan_tri");

    QWidget& accountsPage = Open(window, 5);
    auto* accountTable = Find<QTableWidget>(accountsPage, "accountTable");
    Require(accountTable->rowCount() == 4, "trang tài khoản phải có 4 dòng");
    accountTable->selectRow(0);
    Shot(window, "17_quan_ly_tai_khoan");

    QWidget& packagesPage = Open(window, 6);
    Find<QTableWidget>(packagesPage, "packageTable")->selectRow(1);
    Shot(window, "18_quan_ly_goi_tap");

    QWidget& exercisesPage = Open(window, 7);
    Find<QTableWidget>(exercisesPage, "exerciseTable")->selectRow(0);
    Shot(window, "19_quan_ly_bai_tap");

    Open(window, 8);
    Shot(window, "20_thong_ke");

    LoginWindow login;
    login.show();
    Type(login, "usernameEdit", QString::fromStdString(thuNgan));
    Type(login, "passwordEdit", QString::fromStdString(thuNgan));
    Click(login, "loginButton");
    Require(Find<QLabel>(login, "errorLabel")->text().contains("bị khóa"), "chưa hiện thông báo khóa");
    Shot(login, "21_dang_nhap_bi_khoa");
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);

    shotDir = qEnvironmentVariable("GYM_SHOT_DIR");
    Require(!shotDir.isEmpty(), "đặt biến môi trường GYM_SHOT_DIR là thư mục lưu ảnh");
    Require(QDir().mkpath(shotDir), "không tạo được thư mục ảnh");
    Require(fs::exists("data/gym_packages.txt"), "chạy từ thư mục gốc dự án (không thấy data/)");

    fs::path copy = fs::temp_directory_path() / "gym_shot_data";
    fs::remove_all(copy);
    fs::copy("data", copy, fs::copy_options::recursive);
    dataDir = copy.string();   // từ đây mọi load và save đều dùng bản sao
    LoadAll();

    ShootLogin();
    ShootStaff();
    ShootMember();
    ShootAdmin();

    fs::remove_all(copy);
    return 0;
}
