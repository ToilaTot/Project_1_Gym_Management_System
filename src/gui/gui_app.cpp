#include "gui_app.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QPalette>
#include <QStringList>
#include <QStyleFactory>

#include "auth.h"
#include "dialogs.h"
#include "globals.h"
#include "login_window.h"
#include "main_window.h"
#include "renewal.h"

// Bảng màu sáng cho những phần style.qss không phủ hết (hộp thoại chuẩn, lịch...).
// Hàm tạo hai màu suy ra các màu còn lại, nên không lẫn màu của Windows đang ở chế độ tối.
static QPalette LightPalette() {
    QPalette p(QColor("#e5e7eb"), QColor("#f9fafb"));
    p.setColor(QPalette::WindowText, QColor("#172554"));
    p.setColor(QPalette::Base, QColor("#ffffff"));
    p.setColor(QPalette::AlternateBase, QColor("#f9fafb"));
    p.setColor(QPalette::Text, QColor("#172554"));
    p.setColor(QPalette::PlaceholderText, QColor("#6b7280"));
    p.setColor(QPalette::ButtonText, QColor("#172554"));
    p.setColor(QPalette::Highlight, QColor("#3b82f6"));
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::ToolTipBase, QColor("#ffffff"));
    p.setColor(QPalette::ToolTipText, QColor("#172554"));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, QColor("#6b7280"));
    return p;
}

void ApplyAppStyle(QApplication& app) {
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(LightPalette());
    QFile qss(":/style.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
}

std::string FindDataDir() {
    QStringList starts = {QDir::currentPath(), QCoreApplication::applicationDirPath()};
    for (const QString& start : starts) {
        QDir dir(start);
        for (int level = 0; level <= 3; ++level) {
            if (dir.exists("data/gym_packages.txt"))
                return dir.absoluteFilePath("data").toLocal8Bit().toStdString();
            if (!dir.cdUp()) break;
        }
    }
    return "data";
}

void ConnectLoginFlow(LoginWindow& login) {
    QObject::connect(&login, &LoginWindow::LoggedIn, &login, [&login](const QString& username) {
        auto* window = new MainWindow(username.toStdString());
        window->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(window, &MainWindow::LogoutRequested, &login, [&login, window] {
            login.Reset();
            login.show();      // hiện LoginWindow trước để đóng MainWindow không làm thoát chương trình
            window->close();
        });
        window->show();
        login.hide();
        if (!renewQueueOpen && IsAdmin(username.toStdString()))
            ShowNotice(window, "Hàng đợi gia hạn đang đóng", QUEUE_CLOSED_ADMIN_TEXT);
    });
}
