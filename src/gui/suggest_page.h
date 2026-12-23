#pragma once
#include "exercises.h"
#include "page_base.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Trang Gợi ý bài tập (nhân viên và hội viên): nhập cân nặng và số phút, hiện số tổ hợp tối ưu
// (GoiYBaiTap) và từng tổ hợp dạng bảng, chuyển tổ hợp bằng nút "Hiển thị kết quả khác".
// Chưa có bài tập nào thì báo rõ và khóa nút.
class SuggestPage : public PageBase {
    Q_OBJECT

public:
    // canManage chỉ đổi lời hướng dẫn khi chưa có bài tập (admin tự thêm được).
    explicit SuggestPage(bool canManage, QWidget* parent = nullptr);

    void Refresh() override;

private:
    void SuggestClicked();
    void ClearResult();
    void ShowCombination();
    void NextClicked();

    KetQuaGoiY ketQua;
    int current = 0;   // tổ hợp đang xem, tính từ 0

    bool canManage;
    QLabel* emptyLabel;
    QLineEdit* weightEdit;
    QLineEdit* minutesEdit;
    QPushButton* suggestButton;
    QTableWidget* table;
    QLabel* totalLabel;
    QLabel* indexLabel;
    QPushButton* nextButton;
    QLabel* statusLabel;
};
