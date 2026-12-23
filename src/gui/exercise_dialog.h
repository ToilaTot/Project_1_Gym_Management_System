#pragma once
#include <QDialog>
#include <QString>
#include <string>

#include "models.h"

class QLabel;
class QLineEdit;

// Hộp thoại thêm hoặc sửa bài tập. Kiểm tra cùng giới hạn với core (và bản console): tên không
// rỗng, không trùng, không chứa ký tự cấm; MET trong (0, MAX_MET]; giờ trong (0, MAX_SESSION_HOURS]
// và làm tròn được ít nhất 1 phút. Sai thì báo lỗi trong hộp thoại và không đóng.
class ExerciseDialog : public QDialog {
    Q_OBJECT

public:
    // Hộp thoại thêm bài tập.
    explicit ExerciseDialog(QWidget* parent = nullptr);

    // Hộp thoại sửa tên, MET và thời lượng của bài e, điền sẵn giá trị hiện tại.
    ExerciseDialog(const Exercise& e, QWidget* parent = nullptr);

    QString Name() const;    // đã cắt khoảng trắng hai đầu
    double MET() const;      // chỉ có nghĩa khi Validate() rỗng
    double Hours() const;    // chỉ có nghĩa khi Validate() rỗng

    // Kiểm tra các ô; trả chuỗi lỗi tiếng Việt, rỗng nếu hợp lệ.
    QString Validate() const;

    void accept() override;  // chỉ đóng khi Validate() rỗng

private:
    void Build(const QString& title);

    bool editMode;
    std::string originalName;   // tên đang sửa, được giữ nguyên mà không bị coi là trùng
    QLineEdit* nameEdit = nullptr;
    QLineEdit* metEdit = nullptr;
    QLineEdit* hoursEdit = nullptr;
    QLabel* errorLabel = nullptr;
};
