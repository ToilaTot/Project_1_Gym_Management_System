#pragma once
#include "page_base.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Trang Gợi ý bài tập (nhân viên và hội viên): nhập cân nặng và số phút, hiện các bài được chọn
// (SolveRecommendation) kèm tổng calo và tổng thời gian. Chưa có bài tập nào thì báo rõ và khóa nút.
class SuggestPage : public PageBase {
    Q_OBJECT

public:
    // isStaff chỉ đổi lời hướng dẫn khi chưa có bài tập (nhân viên tự thêm được).
    explicit SuggestPage(bool isStaff, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void SuggestClicked();
    void ClearResult();

    bool isStaff;
    QLabel* emptyLabel;
    QLineEdit* weightEdit;
    QLineEdit* minutesEdit;
    QPushButton* suggestButton;
    QTableWidget* table;
    QLabel* totalLabel;
    QLabel* statusLabel;
};
