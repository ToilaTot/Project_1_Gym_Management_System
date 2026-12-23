#pragma once
#include <string>

#include "page_base.h"

class QLabel;

// Trang Thông tin của tôi (hội viên): hai khung cạnh nhau, "Thông tin hội viên" và "Thẻ tập của tôi"
// (như ViewMyInfo của console). Chỉ nhận customerID của người đăng nhập.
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
    QLabel* statusTextLabel;
};
