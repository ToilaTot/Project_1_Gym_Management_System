#pragma once
#include <QFrame>
#include <QString>

class QButtonGroup;
class QLabel;
class QVBoxLayout;

// Thanh menu bên trái: tiêu đề, các nhóm nút (mỗi nút ứng với một trang của
// QStackedWidget), dòng cuối ghi ngày hôm nay. Các nút nằm trong một QButtonGroup
// độc quyền nên luôn chỉ một nút được chọn.
class Sidebar : public QFrame {
    Q_OBJECT

public:
    explicit Sidebar(QWidget* parent = nullptr);

    // Thêm dòng tiêu đề nhóm (ví dụ "NHÂN VIÊN"); không bấm được.
    void AddSection(const QString& title);

    // Thêm một nút menu, id là chỉ số trang tương ứng trong QStackedWidget.
    void AddButton(const QString& text, int id);

    // Chọn nút có id (không phát PageSelected).
    void SelectButton(int id);

    // Dòng chữ nhỏ ở cuối thanh menu.
    void SetFooter(const QString& text);

signals:
    // Người dùng bấm nút có id.
    void PageSelected(int id);

private:
    QVBoxLayout* itemLayout;    // chứa tiêu đề nhóm và nút, theo thứ tự thêm vào
    QButtonGroup* buttonGroup;
    QLabel* footer;
};
