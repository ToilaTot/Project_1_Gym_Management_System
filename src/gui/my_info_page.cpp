#include "my_info_page.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "customers.h"
#include "date_format.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
QString Q(const std::string& s) { return QString::fromStdString(s); }

// Một khung trắng có tiêu đề, đặt vào hàng row; trả về form để thêm các dòng.
QFormLayout* AddCard(QHBoxLayout* row, QWidget* parent, const QString& title) {
    auto* card = new QFrame(parent);
    card->setObjectName("infoCard");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(12);
    auto* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("dialogTitle");
    cardLayout->addWidget(titleLabel);
    auto* form = new QFormLayout();
    form->setHorizontalSpacing(24);
    form->setVerticalSpacing(12);
    cardLayout->addLayout(form);
    row->addWidget(card, 1, Qt::AlignTop);          // hai khung rộng bằng nhau, căn đầu trên
    return form;
}

// Thêm dòng "caption  giá trị" vào form; giá trị dài thì tự xuống dòng.
QLabel* AddRow(QFormLayout* form, const QString& caption, const char* name) {
    QWidget* card = form->parentWidget();
    auto* key = new QLabel(caption, card);
    key->setObjectName("fieldLabel");
    auto* value = new QLabel(card);
    value->setObjectName(name);
    value->setTextFormat(Qt::PlainText);
    value->setWordWrap(true);
    form->addRow(key, value);
    return value;
}
}  // namespace

MyInfoPage::MyInfoPage(const std::string& customerID, QWidget* parent)
    : PageBase(parent), customerID(customerID) {
    setObjectName("myInfoPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Thông tin của tôi", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto* cards = new QHBoxLayout();
    cards->setSpacing(16);
    layout->addLayout(cards);

    QFormLayout* member = AddCard(cards, this, "Thông tin hội viên");
    idLabel = AddRow(member, "Mã hội viên", "myIdLabel");
    nameLabel = AddRow(member, "Họ tên", "myNameLabel");
    phoneLabel = AddRow(member, "SĐT", "myPhoneLabel");
    registerLabel = AddRow(member, "Ngày đăng ký", "myRegisterLabel");

    QFormLayout* membership = AddCard(cards, this, "Thẻ tập của tôi");
    expiryLabel = AddRow(membership, "Ngày hết hạn thẻ", "myExpiryLabel");
    statusTextLabel = AddRow(membership, "Số ngày còn lại", "myExpiryStatusLabel");
    layout->addStretch();

    Refresh();
}

void MyInfoPage::Refresh() {
    const Customer* c = FindCustomer(customerID);
    idLabel->setText(Q(customerID));
    nameLabel->setText(c ? Q(c->name) : "-");
    phoneLabel->setText(!c ? "-" : c->phone.empty() ? "(không có)" : Q(c->phone));
    registerLabel->setText(c ? ToDisplayDate(c->registerDate) : "-");
    expiryLabel->setText(c ? ToDisplayDate(c->expiryDate) : "-");
    statusTextLabel->setText(c ? ExpiryStatusText(DaysLeft(*c)) : "Không tìm thấy thông tin hội viên.");
    // Sắp hết hạn hoặc đã hết hạn: chữ màu cảnh báo (luật [warn="true"] trong style.qss).
    statusTextLabel->setProperty("warn", !c || DaysLeft(*c) <= EXPIRING_SOON_DAYS);
    statusTextLabel->style()->unpolish(statusTextLabel);
    statusTextLabel->style()->polish(statusTextLabel);
}
