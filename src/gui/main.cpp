#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QPalette>
#include <QStringList>
#include <QStyleFactory>

#include "main_window.h"
#include "storage.h"

// Tìm thư mục data chứa gym_packages.txt: thư mục hiện tại trước (giống bản console,
// chạy từ thư mục gốc dự án), rồi thư mục chứa exe và tối đa 3 cấp cha (mở thẳng
// build\gym_gui.exe hoặc chạy từ VS Code). Không thấy thì dùng "data" trong thư mục hiện tại.
static std::string FindDataDir() {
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

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Quản lý phòng gym");
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(DarkPalette());

    QFile qss(":/style.qss");
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    dataDir = FindDataDir();
    LoadAll();

    MainWindow window;   // đóng cửa sổ thì MainWindow gọi SaveAll
    window.show();
    return app.exec();
}
