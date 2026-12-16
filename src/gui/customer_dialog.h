#pragma once
#include <QDialog>
#include <QString>

class QComboBox;
class QLabel;
class QFormLayout;
class QLineEdit;

// Hộp thoại thêm hoặc sửa khách. Kiểm tra dữ liệu bằng HasForbiddenChar của core;
// sai thì báo lỗi ngay trong hộp thoại và không đóng.
//   Thêm: họ tên (bắt buộc), SĐT (có thể trống), gói tập (bắt buộc).
//   Sửa : mã khách (chỉ xem), họ tên (bắt buộc), SĐT; ghi đè bằng SetCustomerInfo, SĐT trống là xóa SĐT.
class CustomerDialog : public QDialog {
    Q_OBJECT

public:
    // Hộp thoại thêm khách. Danh sách gói lấy từ GetGymPackages().
    explicit CustomerDialog(QWidget* parent = nullptr);

    // Hộp thoại sửa khách có customerID này, điền sẵn họ tên và SĐT hiện tại.
    CustomerDialog(const QString& customerID, QWidget* parent = nullptr);

    QString Name() const;        // đã cắt khoảng trắng hai đầu
    QString Phone() const;       // đã cắt khoảng trắng hai đầu
    QString PackageID() const;   // chỉ có nghĩa ở chế độ thêm

    // Kiểm tra các ô; trả chuỗi lỗi tiếng Việt, rỗng nếu hợp lệ.
    QString Validate() const;

    void accept() override;      // chỉ đóng khi Validate() rỗng

private:
    void BuildCommon(const QString& title);

    bool editMode;
    QFormLayout* form = nullptr;
    QLineEdit* nameEdit = nullptr;
    QLineEdit* phoneEdit = nullptr;
    QComboBox* packageCombo = nullptr;
    QLabel* errorLabel = nullptr;
};
