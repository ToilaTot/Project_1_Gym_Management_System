#include "form_dialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

FormDialog::FormDialog(const QString& title, const QString& okText, QWidget* parent) : QDialog(parent) {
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
    layout->addLayout(form);

    errorLabel = new QLabel(this);
    errorLabel->setObjectName("errorLabel");
    errorLabel->setTextFormat(Qt::PlainText);
    errorLabel->setWordWrap(true);
    errorLabel->setVisible(false);
    layout->addWidget(errorLabel);

    auto* buttons = new QDialogButtonBox(this);
    auto* ok = buttons->addButton(okText, QDialogButtonBox::AcceptRole);
    ok->setObjectName("okButton");
    ok->setProperty("variant", "primary");
    auto* cancel = buttons->addButton("Hủy", QDialogButtonBox::RejectRole);
    cancel->setObjectName("secondaryButton");
    ok->setDefault(true);
    // objectName và property đặt sau khi nút đã được tạo: cho style áp lại luật theo selector.
    for (QPushButton* b : {ok, cancel}) {
        b->setCursor(Qt::PointingHandCursor);
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &FormDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

QLineEdit* FormDialog::AddLine(const QString& label, const char* objectName, const QString& value) {
    auto* edit = new QLineEdit(value, this);
    edit->setObjectName(objectName);
    connect(edit, &QLineEdit::textEdited, errorLabel, &QLabel::hide);
    AddRow(label, edit);
    return edit;
}

void FormDialog::AddRow(const QString& label, QWidget* field) {
    if (form->rowCount() == 0) field->setFocus();
    form->addRow(label, field);
}

void FormDialog::SetSubmit(std::function<QString()> f) { submit = std::move(f); }

void FormDialog::accept() {
    QString error = submit ? submit() : QString();
    if (!error.isEmpty()) {
        errorLabel->setText(error);
        errorLabel->show();
        return;
    }
    QDialog::accept();
}
