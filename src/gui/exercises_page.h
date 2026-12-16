#pragma once
#include <string>

#include "page_base.h"

class QLabel;
class QPushButton;
class QTableWidget;

// Trang Quản lý bài tập (nhân viên): bảng bài tập theo tên, nút Thêm / Sửa / Xóa.
// Thêm và Sửa dùng ExerciseDialog; Xóa hỏi xác nhận. Gọi Add/Update/RemoveExercise của core.
class ExercisesPage : public PageBase {
    Q_OBJECT

public:
    explicit ExercisesPage(QWidget* parent = nullptr);

    void Refresh() override;

private:
    void Populate(const std::string& keepName);
    std::string SelectedName() const;   // rỗng nếu không chọn dòng nào
    void UpdateButtons();
    void AddClicked();
    void EditClicked();
    void RemoveClicked();

    QTableWidget* table;
    QPushButton* editButton;
    QPushButton* removeButton;
    QLabel* countLabel;
    QLabel* statusLabel;
};
