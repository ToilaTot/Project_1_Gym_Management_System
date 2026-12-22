#include "change_password_page.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "auth.h"

ChangePasswordPage::ChangePasswordPage(const std::string& username, QWidget* parent)
    : PageBase(parent), username(username) {
    setObjectName("changePasswordPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Đổi mật khẩu", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    auto makeField = [&](const QString& caption, const char* name) {
        auto* e = new QLineEdit(this);
        e->setObjectName(name);
        e->setEchoMode(QLineEdit::Password);
        e->setFixedWidth(320);
        form->addRow(caption, e);
        return e;
    };
    oldEdit = makeField("Mật khẩu cũ", "oldPasswordEdit");
    newEdit = makeField("Mật khẩu mới", "newPasswordEdit");
    confirmEdit = makeField("Nhập lại mật khẩu mới", "confirmPasswordEdit");
    layout->addLayout(form);

    auto* buttonRow = new QHBoxLayout();
    auto* submit = new QPushButton("Đổi mật khẩu", this);
    submit->setObjectName("changePasswordButton");
    submit->setProperty("variant", "primary");
    submit->setCursor(Qt::PointingHandCursor);
    connect(submit, &QPushButton::clicked, this, &ChangePasswordPage::SubmitClicked);
    buttonRow->addWidget(submit);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);
    layout->addStretch();

    for (QLineEdit* e : {oldEdit, newEdit, confirmEdit}) {
        connect(e, &QLineEdit::returnPressed, submit, &QPushButton::click);
        connect(e, &QLineEdit::textEdited, this, [this] { ShowStatus(statusLabel, "", false); });
    }
}

// Mở lại trang thì không để sót mật khẩu đã gõ dở.
void ChangePasswordPage::Refresh() {
    for (QLineEdit* e : {oldEdit, newEdit, confirmEdit}) e->clear();
    ShowStatus(statusLabel, "", false);
}

void ChangePasswordPage::SubmitClicked() {
    std::string oldPassword = oldEdit->text().toStdString();
    std::string newPassword = newEdit->text().toStdString();
    if (oldPassword.empty()) {
        ShowStatus(statusLabel, "Nhập mật khẩu cũ.", true);
        return;
    }
    if (!IsValidPassword(newPassword)) {
        ShowStatus(statusLabel, "Mật khẩu mới không được rỗng, không chứa dấu | và không được đúng bằng 0.", true);
        return;
    }
    if (confirmEdit->text() != newEdit->text()) {
        ShowStatus(statusLabel, "Mật khẩu nhập lại không khớp.", true);
        return;
    }
    if (!SetPassword(username, oldPassword, newPassword)) {
        ShowStatus(statusLabel, "Mật khẩu cũ sai.", true);
        return;
    }
    Refresh();
    ShowStatus(statusLabel, "Đã đổi mật khẩu.", false);
}
