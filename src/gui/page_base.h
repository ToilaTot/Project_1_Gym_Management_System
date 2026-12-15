#pragma once
#include <QLabel>
#include <QString>
#include <QStyle>
#include <QWidget>

// Lớp cơ sở của các trang trong QStackedWidget của MainWindow.
// MainWindow gọi Refresh() mỗi khi trang được chọn, để trang đọc lại dữ liệu mới nhất
// (ví dụ danh sách khách vừa thêm ở trang khác).
class PageBase : public QWidget {
    Q_OBJECT

public:
    explicit PageBase(QWidget* parent = nullptr) : QWidget(parent) {}

    // Đọc lại dữ liệu từ core và vẽ lại, giữ lựa chọn hiện tại nếu còn hợp lệ.
    virtual void Refresh() {}

protected:
    // Dòng thông báo ở cuối trang (objectName "statusLabel"): kết quả thao tác hoặc lỗi.
    // Lỗi hiện màu cảnh báo; text rỗng thì ẩn dòng.
    static void ShowStatus(QLabel* label, const QString& text, bool isError) {
        label->setProperty("error", isError);
        label->style()->unpolish(label);
        label->style()->polish(label);
        label->setText(text);
        label->setVisible(!text.isEmpty());
    }
};
