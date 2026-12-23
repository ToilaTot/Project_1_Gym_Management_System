#pragma once
#include <QFrame>
#include <QString>

class QButtonGroup;
class QLabel;
class QVBoxLayout;

// Thanh menu bên trái: tiêu đề, người đang đăng nhập, các nhóm nút (mỗi nút ứng với một
// trang của QStackedWidget), dòng ngày hôm nay và nút Đăng xuất ở cuối. Các nút menu nằm
// trong một QButtonGroup độc quyền nên luôn chỉ một nút được chọn.
class Sidebar : public QFrame {
    Q_OBJECT

public:
    explicit Sidebar(QWidget* parent = nullptr);

    // Hiện tên, mã và vai trò của người đang đăng nhập.
    void SetUser(const QString& name, const QString& ID, const QString& roleText);

    // Xếp các mục sát hơn để menu dài (admin) vẫn hiện đủ ở cửa sổ cao 700. Gọi trước khi thêm mục.
    void SetCompact();

    // Thêm dòng tiêu đề nhóm (ví dụ "NHÂN VIÊN"); không bấm được.
    void AddSection(const QString& title);

    // Thêm một nút menu, id là chỉ số trang tương ứng trong QStackedWidget.
    void AddButton(const QString& text, int id);

    // Chọn nút có id (không phát PageSelected).
    void SelectButton(int id);

    // Dòng chữ nhỏ phía trên nút Đăng xuất.
    void SetFooter(const QString& text);

signals:
    // Người dùng bấm nút menu có id.
    void PageSelected(int id);

    // Người dùng bấm Đăng xuất.
    void LogoutClicked();

private:
    QLabel* userNameLabel;
    QLabel* userInfoLabel;
    QVBoxLayout* itemLayout;    // chứa tiêu đề nhóm và nút, theo thứ tự thêm vào
    QButtonGroup* buttonGroup;
    QLabel* footer;
};
