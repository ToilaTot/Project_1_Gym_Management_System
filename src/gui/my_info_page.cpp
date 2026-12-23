#include "my_info_page.h"

#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

#include "customers.h"
#include "date_format.h"
#include "packages.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
QString Q(const std::string& s) { return QString::fromStdString(s); }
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

    auto* card = new QFrame(this);
    card->setObjectName("infoCard");
    auto* form = new QFormLayout(card);
    form->setContentsMargins(20, 16, 20, 16);
    form->setHorizontalSpacing(24);
    form->setVerticalSpacing(12);
    auto addRow = [&](const QString& caption, const char* name) {
        auto* key = new QLabel(caption, card);
        key->setObjectName("fieldLabel");
        auto* value = new QLabel(card);
        value->setObjectName(name);
        value->setTextFormat(Qt::PlainText);
        value->setWordWrap(true);
        form->addRow(key, value);
        return value;
    };
    idLabel = addRow("Mã hội viên", "myIdLabel");
    nameLabel = addRow("Họ tên", "myNameLabel");
    phoneLabel = addRow("SĐT", "myPhoneLabel");
    registerLabel = addRow("Ngày đăng ký", "myRegisterLabel");
    expiryLabel = addRow("Ngày hết hạn", "myExpiryLabel");
    packageLabel = addRow("Gói tập hiện tại", "myPackageLabel");
    durationLabel = addRow("Thời hạn gói", "myPackageDurationLabel");
    purchaseLabel = addRow("Ngày mua gần nhất", "myPurchaseDateLabel");
    priceLabel = addRow("Giá đã trả", "myPaidPriceLabel");
    statusTextLabel = addRow("Trạng thái thẻ", "myExpiryStatusLabel");
    layout->addWidget(card);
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
    CurrentPackage p = GetCurrentPackage(customerID);
    packageLabel->setText(c ? Q(CurrentPackageText(p, DaysLeft(*c) < 0)) : "-");
    durationLabel->setText(!c ? "-" : p.packageExists ? QString("%1 ngày").arg(p.durationDays) : "Chưa rõ");
    purchaseLabel->setText(!c ? "-" : p.hasTransaction ? ToDisplayDate(p.purchaseDate) : "Chưa rõ");
    priceLabel->setText(!c ? "-" : p.hasTransaction ? FormatPrice(p.price) : "Chưa rõ");
    statusTextLabel->setText(c ? ExpiryStatusText(DaysLeft(*c)) : "Không tìm thấy thông tin hội viên.");
    // Sắp hết hạn hoặc đã hết hạn: chữ màu cảnh báo (luật [warn="true"] trong style.qss).
    statusTextLabel->setProperty("warn", !c || DaysLeft(*c) <= EXPIRING_SOON_DAYS);
    statusTextLabel->style()->unpolish(statusTextLabel);
    statusTextLabel->style()->polish(statusTextLabel);
}
