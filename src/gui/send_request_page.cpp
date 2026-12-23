#include "send_request_page.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "customers.h"
#include "date_format.h"
#include "globals.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

SendRequestPage::SendRequestPage(const std::string& customerID, QWidget* parent)
    : PageBase(parent), customerID(customerID) {
    setObjectName("sendRequestPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Gửi yêu cầu gia hạn", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Chọn gói tập rồi gửi. Thẻ chỉ được gia hạn sau khi nhân viên duyệt.", this);
    intro->setObjectName("hintLabel");
    layout->addWidget(intro);
    closedLabel = new QLabel(QUEUE_CLOSED_REQUEST_TEXT, this);
    closedLabel->setObjectName("queueClosedLabel");
    closedLabel->setWordWrap(true);
    layout->addWidget(closedLabel);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    packageCombo = new QComboBox(this);
    packageCombo->setObjectName("requestPackageCombo");
    packageCombo->setPlaceholderText("Chọn gói tập...");
    form->addRow("Gói tập", packageCombo);
    layout->addLayout(form);

    auto* card = new QFrame(this);
    card->setObjectName("infoCard");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(6);
    auto* cardTitle = new QLabel("Xem trước", card);
    cardTitle->setObjectName("sectionTitle");
    currentExpiryLabel = new QLabel(card);
    currentExpiryLabel->setObjectName("currentExpiryLabel");
    newExpiryLabel = new QLabel(card);
    newExpiryLabel->setObjectName("newExpiryLabel");
    noteLabel = new QLabel(card);
    noteLabel->setObjectName("hintLabel");
    noteLabel->setTextFormat(Qt::PlainText);
    noteLabel->setWordWrap(true);
    for (QLabel* l : {cardTitle, currentExpiryLabel, newExpiryLabel, noteLabel}) cardLayout->addWidget(l);
    layout->addWidget(card);

    auto* buttonRow = new QHBoxLayout();
    sendButton = new QPushButton("Gửi yêu cầu", this);
    sendButton->setObjectName("sendRequestButton");
    sendButton->setProperty("variant", "primary");
    sendButton->setCursor(Qt::PointingHandCursor);
    buttonRow->addWidget(sendButton);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);
    layout->addStretch();

    connect(packageCombo, &QComboBox::currentIndexChanged, this, [this] {
        ShowStatus(statusLabel, "", false);
        UpdatePreview();
    });
    connect(sendButton, &QPushButton::clicked, this, &SendRequestPage::SendClicked);

    Refresh();
}

void SendRequestPage::Refresh() {
    ShowStatus(statusLabel, "", false);
    auto pending = renewRequests.find(customerID);
    PopulatePackages(pending != renewRequests.end() ? pending->second : CurrentPackageID());
}

std::string SendRequestPage::CurrentPackageID() const {
    return packageCombo->currentData().toString().toStdString();
}

void SendRequestPage::PopulatePackages(const std::string& keepID) {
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

void SendRequestPage::UpdatePreview() {
    const Customer* c = FindCustomer(customerID);
    auto pending = renewRequests.find(customerID);
    bool isPending = pending != renewRequests.end();
    std::string packageID = isPending ? pending->second : CurrentPackageID();
    bool hasPackage = gymPackages.count(packageID) > 0;

    currentExpiryLabel->setText(c ? "Hạn hiện tại: " + ToDisplayDate(c->expiryDate) + " (" +
                                        ExpiryStatusText(DaysLeft(*c)) + ")"
                                  : QString("Hạn hiện tại: -"));
    newExpiryLabel->setText(c && hasPackage
        ? "Hạn mới dự kiến: " + ToDisplayDate(PreviewRenewal(customerID, packageID))
        : QString("Hạn mới dự kiến: -"));

    if (!c) {
        noteLabel->setText("Không tìm thấy thông tin hội viên.");
    } else if (isPending) {
        noteLabel->setText("Bạn đang có yêu cầu gói " + Q(packageID) + " chờ nhân viên duyệt. "
                           "Gửi được yêu cầu mới sau khi yêu cầu này được xử lý.");
    } else if (hasPackage) {
        noteLabel->setText("Hạn trên tính theo trường hợp yêu cầu được duyệt trong hôm nay.");
    } else {
        noteLabel->setText("Chọn gói tập để xem hạn mới dự kiến.");
    }
    closedLabel->setVisible(!renewQueueOpen);
    packageCombo->setEnabled(c && !isPending && renewQueueOpen);
    sendButton->setEnabled(c && !isPending && hasPackage && renewQueueOpen);
}

void SendRequestPage::SendClicked() {
    std::string packageID = CurrentPackageID();
    if (!SendRenewRequest(customerID, packageID)) {
        Refresh();
        if (!renewQueueOpen) return;   // closedLabel đã báo lý do
        ShowStatus(statusLabel, "Không gửi được: bạn đã có yêu cầu chờ duyệt hoặc gói tập không còn tồn tại.", true);
        return;
    }
    UpdatePreview();
    ShowStatus(statusLabel, "Đã gửi yêu cầu gia hạn gói " + Q(packageID) + ". Vui lòng chờ nhân viên duyệt.", false);
}
