#pragma once
#include <string>

#include "page_base.h"

class QComboBox;
class QLabel;
class QPushButton;

// Trang Gửi yêu cầu gia hạn (hội viên): chọn gói, xem hạn mới dự kiến nếu được duyệt hôm nay,
// bấm gửi (SendRenewRequest). Đang có yêu cầu chờ duyệt thì hiện gói đã xin và khóa việc gửi.
// Hàng đợi đang đóng thì hiện thông báo tạm ngừng và khóa việc gửi.
class SendRequestPage : public PageBase {
    Q_OBJECT

public:
    explicit SendRequestPage(const std::string& customerID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void PopulatePackages(const std::string& keepID);
    void UpdatePreview();
    void SendClicked();
    std::string CurrentPackageID() const;

    std::string customerID;
    QLabel* closedLabel;
    QComboBox* packageCombo;
    QLabel* currentExpiryLabel;
    QLabel* newExpiryLabel;
    QLabel* noteLabel;
    QPushButton* sendButton;
    QLabel* statusLabel;
};
