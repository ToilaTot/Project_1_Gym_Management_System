#include "accounts_page.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "admin_table.h"
#include "dialogs.h"
#include "form_dialog.h"

namespace {
enum Column { COL_USERNAME, COL_NAME, COL_ROLE, COL_STATE, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

AccountsPage::AccountsPage(const std::string& actorID, QWidget* parent)
    : PageBase(parent), actorID(actorID) {
    setObjectName("accountsPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Quản lý tài khoản", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Tài khoản nhân viên và quản trị viên. Mật khẩu ban đầu và mật khẩu "
                             "đặt lại đều bằng tên đăng nhập.", this);
    intro->setObjectName("hintLabel");
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    auto* addButton = new QPushButton("Thêm", this);
    addButton->setObjectName("addButton");
    addButton->setProperty("variant", "primary");
    lockButton = new QPushButton("Khóa", this);
    lockButton->setObjectName("lockButton");
    resetButton = new QPushButton("Đặt lại mật khẩu", this);
    resetButton->setObjectName("resetButton");
    removeButton = new QPushButton("Xóa", this);
    removeButton->setObjectName("removeButton");
    removeButton->setProperty("variant", "danger");
    toolbar->addStretch();
    for (QPushButton* b : {addButton, lockButton, resetButton, removeButton}) {
        b->setCursor(Qt::PointingHandCursor);
        toolbar->addWidget(b);
    }
    layout->addLayout(toolbar);

    table = MakeTable(this, "accountTable", {"Tên đăng nhập", "Họ tên", "Vai trò", "Trạng thái"}, COL_NAME);
    layout->addWidget(table, 1);

    countLabel = new QLabel(this);
    countLabel->setObjectName("accountCountLabel");
    layout->addWidget(countLabel);
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setTextFormat(Qt::PlainText);
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);

    connect(table, &QTableWidget::itemSelectionChanged, this, &AccountsPage::UpdateButtons);
    connect(addButton, &QPushButton::clicked, this, &AccountsPage::AddClicked);
    connect(lockButton, &QPushButton::clicked, this, &AccountsPage::LockClicked);
    connect(resetButton, &QPushButton::clicked, this, &AccountsPage::ResetClicked);
    connect(removeButton, &QPushButton::clicked, this, &AccountsPage::RemoveClicked);

    Refresh();
}

void AccountsPage::Refresh() {
    ShowStatus(statusLabel, "", false);
    Populate(SelectedKey(table));
}

const AccountInfo* AccountsPage::Selected() const {
    std::string username = SelectedKey(table).toStdString();
    for (const AccountInfo& a : list)
        if (a.username == username) return &a;
    return nullptr;
}

void AccountsPage::Populate(const QString& keepUsername) {
    ListAccounts(actorID, list);
    {
        QSignalBlocker blocker(table);
        table->clearSelection();
        table->clearContents();
        table->setRowCount((int)list.size());
        for (int row = 0; row < (int)list.size(); row++) {
            const AccountInfo& a = list[row];
            QStringList cells = {Q(a.username), Q(a.name),
                                 a.role == Role::ADMIN ? "Quản trị viên" : "Nhân viên",
                                 a.locked ? "Đã khóa" : "Hoạt động"};
            for (int col = 0; col < COL_COUNT; col++) {
                auto* item = new QTableWidgetItem(cells[col]);
                if (a.locked && col == COL_STATE) item->setForeground(QColor("#dc2626"));
                table->setItem(row, col, item);
            }
            if (cells[COL_USERNAME] == keepUsername) table->selectRow(row);
        }
    }
    countLabel->setText(QString("Tổng: %1 tài khoản").arg(list.size()));
    UpdateButtons();
}

void AccountsPage::UpdateButtons() {
    const AccountInfo* a = Selected();
    bool self = a && a->username == actorID;
    lockButton->setText(a && a->locked ? "Mở khóa" : "Khóa");
    lockButton->setEnabled(a && !self);
    removeButton->setEnabled(a && !self);
    resetButton->setEnabled(a);
    QString reason = self ? "Không thể tự khóa hoặc tự xóa tài khoản của chính mình." : "";
    lockButton->setToolTip(reason);
    removeButton->setToolTip(reason);
}

void AccountsPage::Report(AdminError error, const QString& success, const QString& keepUsername) {
    Populate(keepUsername);
    bool ok = error == AdminError::OK;
    ShowStatus(statusLabel, ok ? success : Q(AdminErrorText(error)), !ok);
}

void AccountsPage::AddClicked() {
    FormDialog dialog("Thêm tài khoản", "Thêm", this);
    auto* roleCombo = new QComboBox(&dialog);
    roleCombo->setObjectName("roleCombo");
    roleCombo->addItem("Nhân viên");
    roleCombo->addItem("Quản trị viên");
    dialog.AddRow("Vai trò", roleCombo);
    QLineEdit* nameEdit = dialog.AddLine("Họ tên", "accountNameEdit");
    QLineEdit* usernameEdit = dialog.AddLine("Tên đăng nhập", "accountUsernameEdit");
    auto updateHint = [=] {
        usernameEdit->setPlaceholderText(roleCombo->currentIndex() == 0 ? "Để trống: cấp mã NV tự động"
                                                                       : "Bắt buộc, không có khoảng trắng");
    };
    connect(roleCombo, &QComboBox::currentIndexChanged, &dialog, updateHint);
    updateHint();

    std::string created;
    dialog.SetSubmit([&] {
        Role role = roleCombo->currentIndex() == 0 ? Role::STAFF : Role::ADMIN;
        return Q(AdminErrorText(AddAccount(actorID, role, nameEdit->text().trimmed().toStdString(),
                                           usernameEdit->text().trimmed().toStdString(), created)));
    });
    if (dialog.exec() != QDialog::Accepted) return;
    Report(AdminError::OK, "Đã tạo tài khoản " + Q(created) + " (mật khẩu ban đầu: " + Q(created) + ").",
           Q(created));
}

void AccountsPage::LockClicked() {
    const AccountInfo* a = Selected();
    if (!a) return;
    QString username = Q(a->username);
    bool lock = !a->locked;
    if (lock && !AskConfirm(this, "Khóa tài khoản",
                            "Khóa tài khoản <b>" + username.toHtmlEscaped() + "</b> (" +
                                Q(a->name).toHtmlEscaped() + ")?<br><br>Tài khoản bị khóa không đăng nhập được.",
                            "Khóa", false))
        return;
    AdminError error = SetAccountLocked(actorID, username.toStdString(), lock);
    Report(error, (lock ? "Đã khóa tài khoản " : "Đã mở khóa tài khoản ") + username + ".", username);
}

void AccountsPage::ResetClicked() {
    const AccountInfo* a = Selected();
    if (!a) return;
    QString username = Q(a->username);
    if (!AskConfirm(this, "Đặt lại mật khẩu",
                    "Đặt lại mật khẩu của <b>" + username.toHtmlEscaped() + "</b> về lại bằng tên đăng nhập?",
                    "Đặt lại", false))
        return;
    AdminError error = ResetPassword(actorID, username.toStdString());
    Report(error, "Đã đặt lại mật khẩu của " + username + " (= tên đăng nhập).", username);
}

void AccountsPage::RemoveClicked() {
    const AccountInfo* a = Selected();
    if (!a) return;
    QString username = Q(a->username);
    if (!AskConfirm(this, "Xóa tài khoản",
                    "Xóa tài khoản <b>" + username.toHtmlEscaped() + "</b> (" + Q(a->name).toHtmlEscaped() +
                        ")?<br><br>Thao tác này không hoàn tác được.",
                    "Xóa", true))
        return;
    AdminError error = RemoveAccount(actorID, username.toStdString());
    Report(error, "Đã xóa tài khoản " + username + ".", "");
}
