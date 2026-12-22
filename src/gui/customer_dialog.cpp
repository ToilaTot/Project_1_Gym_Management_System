#include "customer_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "customers.h"
#include "globals.h"
#include "renewal.h"
#include "text_utils.h"

static const char* FORBIDDEN_TEXT =
    " không được chứa dấu | hoặc xuống dòng, và không được đúng bằng 0.";

CustomerDialog::CustomerDialog(QWidget* parent) : QDialog(parent), editMode(false) {
    BuildCommon("Thêm khách hàng");

    packageCombo = new QComboBox(this);
    packageCombo->setObjectName("packageCombo");
    for (const GymPackage& p : GetGymPackages()) {
        QString text = QString("%1 - %2 (%3 ngày, %4)")
                           .arg(QString::fromStdString(p.ID), QString::fromStdString(p.name))
                           .arg(p.durationDays)
                           .arg(FormatPrice(p.price));
        packageCombo->addItem(text, QString::fromStdString(p.ID));
    }

    form->addRow("Gói tập", packageCombo);

    auto* hint = new QLabel("Mã khách tự sinh; mật khẩu mặc định bằng mã khách. "
                            "Hạn thẻ tính từ hôm nay theo gói đã chọn.", this);
    hint->setObjectName("hintLabel");
    hint->setWordWrap(true);
    static_cast<QVBoxLayout*>(layout())->insertWidget(1, hint);
}

CustomerDialog::CustomerDialog(const QString& customerID, QWidget* parent)
    : QDialog(parent), editMode(true) {
    BuildCommon("Sửa thông tin khách " + customerID);

    auto it = customers.find(customerID.toStdString());
    if (it != customers.end()) {
        nameEdit->setText(QString::fromStdString(it->second.name));
        phoneEdit->setText(QString::fromStdString(it->second.phone));
    }

    auto* idLabel = new QLabel(customerID, this);
    idLabel->setObjectName("customerIdLabel");
    form->insertRow(0, "Mã khách", idLabel);

    auto* hint = new QLabel("Để trống ô SĐT để xóa số điện thoại "
                            "(mã khách và ngày hết hạn không sửa được ở đây).", this);
    hint->setObjectName("hintLabel");
    hint->setWordWrap(true);
    static_cast<QVBoxLayout*>(layout())->insertWidget(1, hint);
}

void CustomerDialog::BuildCommon(const QString& title) {
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(460);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    auto* heading = new QLabel(title, this);
    heading->setObjectName("dialogTitle");
    layout->addWidget(heading);

    form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    nameEdit = new QLineEdit(this);
    nameEdit->setObjectName("nameEdit");
    nameEdit->setPlaceholderText("Họ tên");
    phoneEdit = new QLineEdit(this);
    phoneEdit->setObjectName("phoneEdit");
    phoneEdit->setPlaceholderText("Số điện thoại");
    form->addRow("Họ tên", nameEdit);
    form->addRow("SĐT", phoneEdit);
    layout->addLayout(form);

    errorLabel = new QLabel(this);
    errorLabel->setObjectName("errorLabel");
    errorLabel->setWordWrap(true);
    errorLabel->setVisible(false);
    layout->addWidget(errorLabel);

    auto* buttons = new QDialogButtonBox(this);
    auto* ok = buttons->addButton(editMode ? "Lưu" : "Thêm", QDialogButtonBox::AcceptRole);
    ok->setObjectName("okButton");
    ok->setProperty("variant", "primary");
    auto* cancel = buttons->addButton("Hủy", QDialogButtonBox::RejectRole);
    cancel->setObjectName("secondaryButton");
    cancel->setProperty("variant", "danger");
    cancel->setCursor(Qt::PointingHandCursor);
    ok->setCursor(Qt::PointingHandCursor);
    ok->setDefault(true);
    // objectName và property đặt sau khi nút đã được tạo: cho style áp lại luật theo selector.
    for (QPushButton* b : {ok, cancel}) {
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &CustomerDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(nameEdit, &QLineEdit::textEdited, errorLabel, &QLabel::hide);
    connect(phoneEdit, &QLineEdit::textEdited, errorLabel, &QLabel::hide);
    nameEdit->setFocus();
}

QString CustomerDialog::Name() const { return nameEdit->text().trimmed(); }
QString CustomerDialog::Phone() const { return phoneEdit->text().trimmed(); }
QString CustomerDialog::PackageID() const {
    return packageCombo ? packageCombo->currentData().toString() : QString();
}

QString CustomerDialog::Validate() const {
    std::string name = Name().toStdString(), phone = Phone().toStdString();
    if (name.empty()) return "Nhập họ tên.";
    if (HasForbiddenChar(name)) return QString("Họ tên") + FORBIDDEN_TEXT;
    if (HasForbiddenChar(phone)) return QString("SĐT") + FORBIDDEN_TEXT;
    if (!editMode && PackageID().isEmpty())
        return "Chưa có gói tập nào để chọn (kiểm tra file gym_packages.txt).";
    return "";
}

void CustomerDialog::accept() {
    QString error = Validate();
    if (!error.isEmpty()) {
        errorLabel->setText(error);
        errorLabel->show();
        return;
    }
    QDialog::accept();
}
