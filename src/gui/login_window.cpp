#include "login_window.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "auth.h"

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setObjectName("loginWindow");
    setAttribute(Qt::WA_StyledBackground);   // lớp con của QWidget cần cờ này để vẽ nền theo style.qss
    setWindowTitle("Đăng nhập - Quản lý phòng gym");
    setFixedSize(440, 500);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(36, 36, 36, 36);

    auto* card = new QFrame(this);
    card->setObjectName("loginCard");
    outer->addWidget(card);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(8);

    auto* title = new QLabel("GYM MANAGER", card);
    title->setObjectName("appTitle");
    title->setAlignment(Qt::AlignCenter);
    auto* subtitle = new QLabel("Đăng nhập để tiếp tục", card);
    subtitle->setObjectName("appSubtitle");
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(18);

    auto* usernameLabel = new QLabel("Mã đăng nhập", card);
    usernameLabel->setObjectName("fieldLabel");
    usernameEdit = new QLineEdit(card);
    usernameEdit->setObjectName("usernameEdit");
    usernameEdit->setPlaceholderText("NV001 hoặc KH000001");
    layout->addWidget(usernameLabel);
    layout->addWidget(usernameEdit);
    layout->addSpacing(6);

    auto* passwordLabel = new QLabel("Mật khẩu", card);
    passwordLabel->setObjectName("fieldLabel");
    passwordEdit = new QLineEdit(card);
    passwordEdit->setObjectName("passwordEdit");
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText("Mật khẩu");
    layout->addWidget(passwordLabel);
    layout->addWidget(passwordEdit);

    errorLabel = new QLabel(card);
    errorLabel->setObjectName("errorLabel");
    errorLabel->setWordWrap(true);
    errorLabel->setVisible(false);
    layout->addSpacing(4);
    layout->addWidget(errorLabel);
    layout->addStretch();

    auto* loginButton = new QPushButton("Đăng nhập", card);
    loginButton->setObjectName("loginButton");
    loginButton->setProperty("variant", "primary");
    loginButton->setCursor(Qt::PointingHandCursor);
    layout->addWidget(loginButton);

    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::TryLogin);
    // Enter ở ô mã: chưa nhập mật khẩu thì chuyển sang ô mật khẩu, có rồi thì đăng nhập.
    connect(usernameEdit, &QLineEdit::returnPressed, this, [this] {
        if (!usernameEdit->text().trimmed().isEmpty() && passwordEdit->text().isEmpty())
            passwordEdit->setFocus();
        else
            TryLogin();
    });
    connect(passwordEdit, &QLineEdit::returnPressed, this, &LoginWindow::TryLogin);
    // Gõ lại thì ẩn thông báo lỗi cũ.
    connect(usernameEdit, &QLineEdit::textEdited, errorLabel, &QLabel::hide);
    connect(passwordEdit, &QLineEdit::textEdited, errorLabel, &QLabel::hide);

    usernameEdit->setFocus();
}

void LoginWindow::Reset() {
    passwordEdit->clear();
    errorLabel->hide();
    if (usernameEdit->text().isEmpty()) usernameEdit->setFocus();
    else passwordEdit->setFocus();
}

void LoginWindow::TryLogin() {
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text();
    if (username.isEmpty() || password.isEmpty()) {
        ShowError("Nhập mã đăng nhập và mật khẩu.");
        (username.isEmpty() ? usernameEdit : passwordEdit)->setFocus();
        return;
    }
    Role role;
    LoginResult result = CheckLogin(username.toStdString(), password.toStdString(), role);
    if (result != LoginResult::OK) {
        ShowError(result == LoginResult::LOCKED
                      ? "Tài khoản đã bị khóa. Liên hệ quản trị viên để mở khóa."
                      : "Sai mã hoặc mật khẩu.");
        passwordEdit->clear();
        passwordEdit->setFocus();
        return;
    }
    usernameEdit->setText(username);
    errorLabel->hide();
    emit LoggedIn(username);
}

void LoginWindow::ShowError(const QString& message) {
    errorLabel->setText(message);
    errorLabel->show();
}
