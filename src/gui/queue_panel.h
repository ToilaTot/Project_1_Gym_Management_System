#pragma once
#include <QFrame>
#include <string>

class QLabel;
class QPushButton;

// Khung trạng thái hàng đợi gia hạn của admin (trang Duyệt yêu cầu và trang Gói tập): dòng
// "Hàng đợi: Đang mở / Đã đóng (N yêu cầu chờ)" và nút Đóng / Mở hàng đợi (hỏi xác nhận,
// SetRenewQueueOpen của core).
class QueuePanel : public QFrame {
    Q_OBJECT

public:
    explicit QueuePanel(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh();

signals:
    void QueueChanged();   // vừa đóng hoặc mở

private:
    void ToggleClicked();

    std::string actorID;
    QLabel* stateLabel;
    QPushButton* toggleButton;
};
