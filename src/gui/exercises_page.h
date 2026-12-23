#pragma once
#include <string>

#include "page_base.h"

class QLabel;
class QPushButton;
class QTableWidget;

// Trang bài tập: bảng bài tập theo tên. Admin có thêm nút Thêm / Sửa / Xóa; nhân viên chỉ xem.
// Thêm và Sửa dùng ExerciseDialog; Xóa hỏi xác nhận. Gọi Add/Update/RemoveExercise của core.
class ExercisesPage : public PageBase {
    Q_OBJECT

public:
    // actorID: người đăng nhập.
    explicit ExercisesPage(const std::string& actorID, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void Populate(const std::string& keepName);
    std::string SelectedName() const;   // rỗng nếu không chọn dòng nào
    void UpdateButtons();
    void AddClicked();
    void EditClicked();
    void RemoveClicked();

    std::string actorID;
    bool canEdit;
    QTableWidget* table;
    QPushButton* editButton = nullptr;     // nullptr khi chỉ xem
    QPushButton* removeButton = nullptr;
    QLabel* countLabel;
    QLabel* statusLabel;
};
