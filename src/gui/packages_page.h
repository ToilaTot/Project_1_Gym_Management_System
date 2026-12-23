#pragma once
#include <string>

#include "auth.h"
#include "page_base.h"

class QLabel;
class QPushButton;
class QTableWidget;
class QueuePanel;

// Trang Gói tập (admin): bảng gói kèm số hội viên còn hạn đang dùng; thêm, sửa, xóa (hỏi xác nhận);
// khung đóng/mở hàng đợi gia hạn (QueuePanel).
class PackagesPage : public PageBase {
    Q_OBJECT

public:
    explicit PackagesPage(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void Populate(const QString& keepID);
    void UpdateButtons();
    void EditPackage(const QString& ID);   // ID rỗng: thêm gói mới
    void RemoveClicked();

    std::string actorID;
    QueuePanel* queuePanel;
    QTableWidget* table;
    QPushButton* editButton;
    QPushButton* removeButton;
    QLabel* countLabel;
    QLabel* statusLabel;
};
