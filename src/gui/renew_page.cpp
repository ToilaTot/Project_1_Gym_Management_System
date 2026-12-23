#include "renew_page.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "customers.h"
#include "date_format.h"
#include "date_utils.h"
#include "globals.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

RenewPage::RenewPage(QWidget* parent) : PageBase(parent) {
    setObjectName("renewPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Gia hạn trực tiếp", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Chọn khách và gói tập, kiểm tra hạn mới dự kiến rồi xác nhận.", this);
    intro->setObjectName("hintLabel");
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    searchEdit = new QLineEdit(this);
    searchEdit->setObjectName("renewSearchEdit");
    searchEdit->setPlaceholderText("Gõ mã hoặc họ tên để lọc danh sách khách...");
    searchEdit->setClearButtonEnabled(true);
    customerCombo = new QComboBox(this);
    customerCombo->setObjectName("customerCombo");
    packageCombo = new QComboBox(this);
    packageCombo->setObjectName("packageCombo");
    packageCombo->setPlaceholderText("Chọn gói tập...");
    form->addRow("Tìm khách", searchEdit);
    form->addRow("Khách", customerCombo);
    form->addRow("Gói tập", packageCombo);
    layout->addLayout(form);

    // Khung xem trước
    auto* card = new QFrame(this);
    card->setObjectName("infoCard");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(6);
    auto* cardTitle = new QLabel("Xem trước", card);
    cardTitle->setObjectName("sectionTitle");
    currentExpiryLabel = new QLabel(card);
    currentExpiryLabel->setObjectName("currentExpiryLabel");
    packageInfoLabel = new QLabel(card);
    packageInfoLabel->setObjectName("packageInfoLabel");
    newExpiryLabel = new QLabel(card);
    newExpiryLabel->setObjectName("newExpiryLabel");
    baseNoteLabel = new QLabel(card);
    baseNoteLabel->setObjectName("hintLabel");
    baseNoteLabel->setWordWrap(true);
    for (QLabel* l : {cardTitle, currentExpiryLabel, packageInfoLabel, newExpiryLabel, baseNoteLabel})
        cardLayout->addWidget(l);
    layout->addWidget(card);

    auto* buttonRow = new QHBoxLayout();
    confirmButton = new QPushButton("Xác nhận gia hạn", this);
    confirmButton->setObjectName("confirmRenewButton");
    confirmButton->setProperty("variant", "primary");
    confirmButton->setCursor(Qt::PointingHandCursor);
    buttonRow->addWidget(confirmButton);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);
    closedLabel = new QLabel(QUEUE_CLOSED_RENEW_TEXT, this);
    closedLabel->setObjectName("queueClosedLabel");
    closedLabel->setWordWrap(true);
    layout->addWidget(closedLabel);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);
    layout->addStretch();

    connect(searchEdit, &QLineEdit::textChanged, this, [this] { PopulateCustomers(CurrentCustomerID()); });
    // Người dùng đổi khách hoặc gói: thông báo của lần gia hạn trước không còn phù hợp, ẩn đi.
    auto onSelectionChanged = [this] {
        ShowStatus(statusLabel, "", false);
        UpdatePreview();
    };
    connect(customerCombo, &QComboBox::currentIndexChanged, this, onSelectionChanged);
    connect(packageCombo, &QComboBox::currentIndexChanged, this, onSelectionChanged);
    connect(confirmButton, &QPushButton::clicked, this, &RenewPage::ConfirmClicked);

    PopulatePackages("");
    PopulateCustomers("");
}

void RenewPage::Refresh() {
    PopulatePackages(CurrentPackageID());
    PopulateCustomers(CurrentCustomerID());
}

std::string RenewPage::CurrentCustomerID() const {
    return customerCombo->currentData().toString().toStdString();
}

std::string RenewPage::CurrentPackageID() const {
    return packageCombo->currentData().toString().toStdString();
}

void RenewPage::PopulateCustomers(const std::string& keepID) {
    QString query = FoldForSearch(searchEdit->text().trimmed());
    {
        QSignalBlocker blocker(customerCombo);
        customerCombo->clear();
        int matches = 0;
        for (const Customer& c : GetAllCustomers()) {
            if (!query.isEmpty() && !FoldForSearch(Q(c.customerID)).contains(query) &&
                !FoldForSearch(Q(c.name)).contains(query))
                continue;
            customerCombo->addItem(Q(c.customerID) + " - " + Q(c.name), Q(c.customerID));
            matches++;
        }
        customerCombo->setPlaceholderText(matches == 0 ? "Không có khách nào khớp"
                                                       : "Chọn khách...");
        int index = keepID.empty() ? -1 : customerCombo->findData(Q(keepID));
        if (index < 0 && matches == 1) index = 0;     // chỉ một khách khớp: chọn luôn
        customerCombo->setCurrentIndex(index);
    }
    UpdatePreview();
}

void RenewPage::PopulatePackages(const std::string& keepID) {
    {
        QSignalBlocker blocker(packageCombo);
        packageCombo->clear();
        for (const GymPackage& p : GetGymPackages()) {
            packageCombo->addItem(QString("%1 - %2 (%3 ngày, %4)")
                                      .arg(Q(p.ID), Q(p.name)).arg(p.durationDays).arg(FormatPrice(p.price)),
                                  Q(p.ID));
        }
        packageCombo->setCurrentIndex(keepID.empty() ? -1 : packageCombo->findData(Q(keepID)));
    }
    UpdatePreview();
}

void RenewPage::UpdatePreview() {
    std::string customerID = CurrentCustomerID(), packageID = CurrentPackageID();
    auto cit = customers.find(customerID);
    auto pit = gymPackages.find(packageID);
    bool hasCustomer = cit != customers.end();
    bool hasPackage = pit != gymPackages.end();

    if (hasCustomer) {
        const Customer& c = cit->second;
        currentExpiryLabel->setText("Hạn hiện tại: " + ToDisplayDate(c.expiryDate) + " (" +
                                    ExpiryStatusText(DaysLeft(c)) + ")");
    } else {
        currentExpiryLabel->setText("Hạn hiện tại: chưa chọn khách");
    }
    if (hasPackage) {
        const GymPackage& p = pit->second;
        packageInfoLabel->setText(QString("Gói gia hạn: %1 - %2 ngày - %3")
                                      .arg(Q(p.name)).arg(p.durationDays).arg(FormatPrice(p.price)));
    } else {
        packageInfoLabel->setText("Gói gia hạn: chưa chọn gói");
    }

    if (hasCustomer && hasPackage) {
        std::string preview = PreviewRenewal(customerID, packageID);
        newExpiryLabel->setText("Hạn mới dự kiến: " + ToDisplayDate(preview));
        bool stillValid = DaysLeft(cit->second) >= 0;
        baseNoteLabel->setText(stillValid
            ? "Thẻ còn hạn nên thời hạn của gói được cộng nối tiếp từ hạn hiện tại."
            : "Thẻ đã hết hạn nên thời hạn của gói được tính từ hôm nay (" + ToDisplayDate(today) + ").");
    } else {
        newExpiryLabel->setText("Hạn mới dự kiến: -");
        baseNoteLabel->setText("Chọn khách và gói tập để xem hạn mới dự kiến.");
    }
    closedLabel->setVisible(!renewQueueOpen);
    confirmButton->setEnabled(hasCustomer && hasPackage && renewQueueOpen);
}

void RenewPage::ConfirmClicked() {
    std::string customerID = CurrentCustomerID(), packageID = CurrentPackageID();
    auto cit = customers.find(customerID);
    if (cit == customers.end() || !gymPackages.count(packageID)) {
        // Dữ liệu đổi sau khi xem trước (ví dụ khách vừa bị xóa): báo lỗi rồi đọc lại danh sách.
        Refresh();
        ShowStatus(statusLabel, "Không gia hạn được: khách hoặc gói tập không còn tồn tại.", true);
        return;
    }
    QString name = Q(cit->second.name);

    if (!renewQueueOpen) {   // vừa bị đóng sau khi xem trước
        UpdatePreview();
        return;
    }
    if (!RenewPackage(customerID, packageID)) {
        ShowStatus(statusLabel, "Không gia hạn được: khách hoặc gói tập không còn tồn tại.", true);
        return;
    }
    QString newExpiry = ToDisplayDate(cit->second.expiryDate);
    ShowStatus(statusLabel,
               QString("Đã gia hạn gói %1 cho %2 - %3. Hạn mới: %4.")
                   .arg(Q(packageID), Q(customerID), name, newExpiry),
               false);
    // Về trạng thái chưa chọn gói: bấm lần nữa phải chọn lại gói, tránh cộng hạn hai lần.
    {
        QSignalBlocker blocker(packageCombo);
        packageCombo->setCurrentIndex(-1);
    }
    UpdatePreview();
}
