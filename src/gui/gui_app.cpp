#include "gui_app.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QPalette>
#include <QStringList>
#include <QStyleFactory>

#include "login_window.h"
#include "main_window.h"

// Bảng màu tối cho các hộp thoại chuẩn (QMessageBox...) mà style.qss không phủ hết.
static QPalette DarkPalette() {
    QPalette p;
    p.setColor(QPalette::Window, QColor("#111827"));
    p.setColor(QPalette::WindowText, QColor("#f9fafb"));
    p.setColor(QPalette::Base, QColor("#1e293b"));
    p.setColor(QPalette::AlternateBase, QColor("#243247"));
    p.setColor(QPalette::Text, QColor("#f9fafb"));
    p.setColor(QPalette::PlaceholderText, QColor("#9ca3af"));
    p.setColor(QPalette::Button, QColor("#1e293b"));
    p.setColor(QPalette::ButtonText, QColor("#f9fafb"));
    p.setColor(QPalette::Highlight, QColor("#8b5cf6"));
    p.setColor(QPalette::HighlightedText, QColor("#f9fafb"));
    p.setColor(QPalette::ToolTipBase, QColor("#1e293b"));
    p.setColor(QPalette::ToolTipText, QColor("#f9fafb"));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor("#6b7280"));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#6b7280"));
    return p;
}

void ApplyAppStyle(QApplication& app) {
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(DarkPalette());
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
    });
}
