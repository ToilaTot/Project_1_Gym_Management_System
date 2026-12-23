// Test phần gui không mở cửa sổ: đổi định dạng ngày, LoginWindow, menu theo vai trò, Đăng xuất.
#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QStackedWidget>
#include <QStringList>

#include "test_helpers.h"
#include "customers.h"
#include "date_format.h"
#include "date_utils.h"
#include "globals.h"
#include "gui_app.h"
#include "login_window.h"
#include "main_window.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

// Chữ trên các nút menu của sidebar, theo thứ tự.
static QStringList NavTexts(const QWidget& window) {
    QStringList texts;
    for (QPushButton* b : window.findChildren<QPushButton*>("navButton")) texts << b->text();
    return texts;
}

// Chữ của mọi QLabel trong cửa sổ, nối lại.
static QString AllLabels(const QWidget& window) {
    QString all;
    for (QLabel* l : window.findChildren<QLabel*>()) all += l->text() + "\n";
    return all;
}

// MainWindow đang hiện (do ConnectLoginFlow tạo), nullptr nếu không có.
static MainWindow* VisibleMainWindow() {
    for (QWidget* w : QApplication::topLevelWidgets())
        if (auto* m = qobject_cast<MainWindow*>(w); m && m->isVisible()) return m;
    return nullptr;
}

// Có biến môi trường GYM_SHOT_DIR thì lưu ảnh cửa sổ vào đó (xem giao diện, ảnh cho báo cáo).
static void SaveShot(QWidget& window, const QString& name) {
    QString dir = qEnvironmentVariable("GYM_SHOT_DIR");
    if (dir.isEmpty()) return;
    QCoreApplication::processEvents();
    window.grab().save(QDir(dir).filePath(name + ".png"));
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);
    assert(app.styleSheet().contains("#172554"));    // style.qss nạp được từ resource

    // MainWindow gọi SaveAll khi đóng: ghi vào thư mục tạm, không đụng data/ thật.
    dataDir = (fs::temp_directory_path() / "gym_test_gui").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    // ---- Đổi ngày d_m_y <-> dd/mm/yyyy ----
    assert(ToDisplayDate("15_12_2026") == "15/12/2026");
    assert(ToDisplayDate("5_1_2026") == "05/01/2026");
    assert(ToDisplayDate("29_2_2024") == "29/02/2024");
    assert(ToDisplayDate("29_2_2023") == "29_2_2023");      // ngày không có thật: trả nguyên văn
    assert(ToDisplayDate("32_1_2026") == "32_1_2026");
    assert(ToDisplayDate("") == "");
    assert(!ParseDataDate("1_13_2026").isValid());
    assert(ParseDataDate("9_12_2026") == QDate(2026, 12, 9));
    assert(ToDataDate(QDate(2026, 1, 5)) == "5_1_2026");
    assert(ToDataDate(QDate()).empty());
    for (int days = 0; days <= ConvertToDays("31_12_2100"); days++) {   // vòng đủ 2000..2100
        string s = ToDateString(days);
        QDate q = ParseDataDate(s);
        assert(q.isValid() && ToDataDate(q) == s);
        assert(ToDisplayDate(s) == q.toString("dd/MM/yyyy"));
    }

    // ---- Dữ liệu cho đăng nhập ----
    today = GetToday();
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    string staffID = AddTestStaff("Tran Quan Ly");                        // NV001, mật khẩu NV001
    assert(AddCustomer("Nguyen Van An", "0901", "1M"));               // KH000001
    string memberID = "KH000001";

    // ---- LoginWindow ----
    {
        LoginWindow login;
        auto* user = login.findChild<QLineEdit*>("usernameEdit");
        auto* pass = login.findChild<QLineEdit*>("passwordEdit");
        auto* button = login.findChild<QPushButton*>("loginButton");
        auto* error = login.findChild<QLabel*>("errorLabel");
        assert(user && pass && button && error);
        assert(pass->echoMode() == QLineEdit::Password);

        QStringList logged;
        QObject::connect(&login, &LoginWindow::LoggedIn, [&](const QString& u) { logged << u; });

        button->click();                                   // để trống
        assert(logged.isEmpty() && !error->isHidden() && error->text().contains("Nhập"));

        user->setText(QString::fromStdString(staffID));
        pass->setText("sai");
        button->click();                                   // sai mật khẩu: báo lỗi, xóa ô mật khẩu
        assert(logged.isEmpty() && !error->isHidden() && error->text().contains("Sai"));
        assert(pass->text().isEmpty());

        user->setText("KHONGCO");
        pass->setText("KHONGCO");
        emit pass->returnPressed();                        // Enter ở ô mật khẩu, mã không tồn tại
        assert(logged.isEmpty() && error->text().contains("Sai"));

        user->setText("  " + QString::fromStdString(staffID) + " ");   // khoảng trắng thừa ở mã
        pass->setText(QString::fromStdString(staffID));
        emit pass->returnPressed();                        // Enter đăng nhập đúng
        assert(logged == QStringList{QString::fromStdString(staffID)});
        assert(error->isHidden());

        login.Reset();
        assert(pass->text().isEmpty() && error->isHidden());
        user->setText(QString::fromStdString(memberID));
        emit user->returnPressed();                        // Enter ở ô mã, chưa có mật khẩu: không đăng nhập
        assert(logged.size() == 1);
        pass->setText(QString::fromStdString(memberID));
        button->click();
        assert(logged.size() == 2 && logged.back() == QString::fromStdString(memberID));
    }

    // ---- MainWindow: menu theo vai trò, tên và mã người đăng nhập ----
    const QStringList staffPages = {"Quản lý khách hàng", "Gia hạn trực tiếp", "Duyệt yêu cầu gia hạn",
                                    "Thẻ sắp hết hạn", "Thống kê đăng ký", "Danh sách bài tập",
                                    "Gợi ý bài tập", "Đổi mật khẩu"};
    const QStringList memberPages = {"Thông tin của tôi", "Gửi yêu cầu gia hạn",
                                     "Gợi ý bài tập", "Đổi mật khẩu"};
    {
        MainWindow staffWindow(staffID);
        assert(NavTexts(staffWindow) == staffPages);
        assert(staffWindow.findChild<QStackedWidget*>("pageStack")->count() == staffPages.size());
        QString labels = AllLabels(staffWindow);
        assert(labels.contains("Tran Quan Ly") && labels.contains("NV001") && labels.contains("Nhân viên"));
        assert(labels.contains("NHÂN VIÊN") && labels.contains("CHUNG") && !labels.contains("HỘI VIÊN"));
        assert(labels.contains("Hôm nay: " + ToDisplayDate(today)));

        // Bấm nút menu thì stack đổi trang
        auto* stack = staffWindow.findChild<QStackedWidget*>("pageStack");
        staffWindow.findChildren<QPushButton*>("navButton")[3]->click();
        assert(stack->currentIndex() == 3);

        // Đăng xuất phát LogoutRequested
        int logouts = 0;
        QObject::connect(&staffWindow, &MainWindow::LogoutRequested, [&] { logouts++; });
        staffWindow.findChild<QPushButton*>("logoutButton")->click();
        assert(logouts == 1);
    }
    {
        MainWindow memberWindow(memberID);
        assert(NavTexts(memberWindow) == memberPages);
        QString labels = AllLabels(memberWindow);
        assert(labels.contains("Nguyen Van An") && labels.contains("KH000001") && labels.contains("Hội viên"));
        assert(labels.contains("HỘI VIÊN") && labels.contains("CHUNG") && !labels.contains("NHÂN VIÊN"));
    }

    // ---- Luồng ConnectLoginFlow: đăng nhập -> MainWindow -> Đăng xuất -> LoginWindow ----
    {
        LoginWindow login;
        ConnectLoginFlow(login);
        login.show();
        auto* user = login.findChild<QLineEdit*>("usernameEdit");
        auto* pass = login.findChild<QLineEdit*>("passwordEdit");
        auto* button = login.findChild<QPushButton*>("loginButton");

        user->setText("NV001");
        pass->setText("sai");
        button->click();
        assert(login.isVisible() && VisibleMainWindow() == nullptr);   // sai: vẫn ở màn hình đăng nhập
        SaveShot(login, "b3_login_error");

        pass->setText("NV001");
        button->click();
        QPointer<MainWindow> staffWindow = VisibleMainWindow();
        assert(staffWindow && login.isHidden());
        assert(NavTexts(*staffWindow) == staffPages);
        SaveShot(*staffWindow, "b3_main_staff");

        fs::remove(fs::path(dataDir) / "customers.txt");
        staffWindow->findChild<QPushButton*>("logoutButton")->click();
        assert(login.isVisible() && VisibleMainWindow() == nullptr);
        assert(pass->text().isEmpty() && user->text() == "NV001");    // Reset giữ mã, xóa mật khẩu
        assert(fs::exists(fs::path(dataDir) / "customers.txt"));       // đóng phiên thì SaveAll
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        assert(staffWindow.isNull());                                    // WA_DeleteOnClose
        SaveShot(login, "b3_login");

        user->setText(QString::fromStdString(memberID));
        pass->setText(QString::fromStdString(memberID));
        button->click();
        QPointer<MainWindow> memberWindow = VisibleMainWindow();
        assert(memberWindow && NavTexts(*memberWindow) == memberPages);
        SaveShot(*memberWindow, "b3_main_member");
        memberWindow->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        assert(memberWindow.isNull());
    }

    fs::remove_all(dataDir);
    cout << "test_gui: OK\n";
    return 0;
}
