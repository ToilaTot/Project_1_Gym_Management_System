#pragma once
#include <string>

#include "models.h"
#include "page_base.h"

class QLabel;
class QPushButton;
class QTimer;
class QueuePanel;

// Trang Duyệt yêu cầu gia hạn (nhân viên): hiện yêu cầu đầu hàng đợi (PeekNextRequest) kèm hạn
// hiện tại và hạn mới dự kiến nếu đồng ý (PreviewRenewal). Ba nút:
//   Đồng ý   : ProcessNextRequest(true).
//   Từ chối  : hỏi xác nhận rồi ProcessNextRequest(false). Khách đã bị xóa thì nút là "Bỏ yêu cầu".
//   Quay lại : phát BackRequested, không xử lý; yêu cầu vẫn ở đầu hàng đợi.
// Sau mỗi lần xử lý, Đồng ý và Từ chối bị khóa trong LOCK_MS để một cú bấm đúp không xử lý
// luôn yêu cầu kế tiếp. Admin có thêm khung đóng/mở hàng đợi (QueuePanel).
class ReviewPage : public PageBase {
    Q_OBJECT

public:
    static constexpr int LOCK_MS = 700;

    explicit ReviewPage(const std::string& actorID = "", QWidget* parent = nullptr);

    void Refresh() override;

signals:
    void BackRequested();

private:
    void ApproveClicked();
    void RejectClicked();
    void UpdateButtons();

    // Đầu hàng đợi có còn đúng là yêu cầu đang hiển thị không. Không thì đọc lại và báo lỗi.
    bool ShownIsStillHead();

    // Yêu cầu đang hiển thị (kết quả của lần Refresh gần nhất).
    RequestStatus shownStatus = RequestStatus::EMPTY;
    std::string shownCustomerID;
    std::string shownPackageID;
    bool canApprove = false;

    QueuePanel* queuePanel = nullptr;   // chỉ có khi người đăng nhập là admin
    QLabel* countLabel;
    QLabel* customerLabel;
    QLabel* currentExpiryLabel;
    QLabel* packageLabel;
    QLabel* newExpiryLabel;
    QLabel* noteLabel;
    QPushButton* approveButton;
    QPushButton* rejectButton;
    QLabel* statusLabel;
    QTimer* lockTimer;
};
