#pragma once
#include <QDialog>
#include <QString>
#include <functional>

class QFormLayout;
class QLabel;
class QLineEdit;

// Hộp thoại nhập liệu của các trang quản trị: tiêu đề, các dòng nhập, nút xác nhận và Hủy.
// Bấm xác nhận thì gọi submit; submit gọi core và trả chuỗi lỗi. Lỗi hiện ngay trong hộp thoại,
// rỗng thì đóng hộp thoại. Nhờ vậy quy tắc kiểm tra chỉ nằm ở core.
class FormDialog : public QDialog {
    Q_OBJECT

public:
    FormDialog(const QString& title, const QString& okText, QWidget* parent = nullptr);

    QLineEdit* AddLine(const QString& label, const char* objectName, const QString& value = QString());
    void AddRow(const QString& label, QWidget* field);
    void SetSubmit(std::function<QString()> submit);

    void accept() override;

private:
    QFormLayout* form;
    QLabel* errorLabel;
    std::function<QString()> submit;
};
