#pragma once
#include <string>
#include <vector>

#include "accounts.h"
#include "page_base.h"

class QLabel;
class QPushButton;
class QTableWidget;

// Trang Tài khoản (admin): tài khoản nhân viên và admin; thêm, khóa / mở khóa, đặt lại mật khẩu,
// xóa. Khóa, đặt lại và xóa đều hỏi xác nhận. Không tự khóa, tự xóa được (nút bị mờ).
class AccountsPage : public PageBase {
    Q_OBJECT

public:
    explicit AccountsPage(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void Populate(const QString& keepUsername);
    const AccountInfo* Selected() const;   // nullptr nếu không chọn dòng nào
    void UpdateButtons();
    void AddClicked();
    void LockClicked();
    void ResetClicked();
    void RemoveClicked();
    // Hiện kết quả của một thao tác rồi đọc lại bảng.
    void Report(AdminError error, const QString& success, const QString& keepUsername);

    std::string actorID;
    std::vector<AccountInfo> list;
    QTableWidget* table;
    QPushButton* lockButton;
    QPushButton* resetButton;
    QPushButton* removeButton;
    QLabel* countLabel;
    QLabel* statusLabel;
};
