#include <QApplication>

#include "gui_app.h"
#include "login_window.h"
#include "storage.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Quản lý phòng gym");
    ApplyAppStyle(app);

    dataDir = FindDataDir();
    LoadAll();

    LoginWindow login;
    ConnectLoginFlow(login);   // đăng nhập -> MainWindow -> đăng xuất -> LoginWindow
    login.show();

    int code = app.exec();
    SaveAll();   // cả khi đóng LoginWindow mà chưa đăng nhập (LoadAll có thể đã tạo NV001)
    return code;
}
