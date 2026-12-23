#pragma once
#include <string>

#include "page_base.h"

class QLabel;

// Trang Thông tin của tôi (hội viên): thông tin, gói tập hiện tại (GetCurrentPackage) và số ngày
// còn lại của thẻ của chính mình (như ViewMyInfo của console). Chỉ nhận customerID của người đăng nhập.
class MyInfoPage : public PageBase {
    Q_OBJECT

public:
    explicit MyInfoPage(const std::string& customerID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    std::string customerID;
    QLabel* idLabel;
    QLabel* nameLabel;
    QLabel* phoneLabel;
    QLabel* registerLabel;
    QLabel* expiryLabel;
    QLabel* packageLabel;
    QLabel* durationLabel;
    QLabel* purchaseLabel;
    QLabel* priceLabel;
    QLabel* statusTextLabel;
};
