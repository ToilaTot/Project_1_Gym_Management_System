#include "review_page.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "auth.h"
#include "customers.h"
#include "date_format.h"
#include "dialogs.h"
#include "globals.h"
#include "queue_panel.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ReviewPage::ReviewPage(const std::string& actorID, QWidget* parent) : PageBase(parent) {
    setObjectName("reviewPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Duyệt yêu cầu gia hạn", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    if (IsAdmin(actorID)) {
        queuePanel = new QueuePanel(actorID, this);
        layout->addWidget(queuePanel);
    }
    countLabel = new QLabel(this);
    countLabel->setObjectName("requestCountLabel");
    layout->addWidget(countLabel);

    auto* card = new QFrame(this);
    card->setObjectName("infoCard");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(6);
    auto* cardTitle = new QLabel("Yêu cầu đầu hàng đợi", card);
    cardTitle->setObjectName("sectionTitle");
    cardLayout->addWidget(cardTitle);
    auto makeLabel = [&](const char* name) {
        auto* l = new QLabel(card);
        l->setObjectName(name);
        l->setTextFormat(Qt::PlainText);   // họ tên, tên gói là dữ liệu, không diễn giải HTML
        l->setWordWrap(true);
        cardLayout->addWidget(l);
        return l;
    };
    customerLabel = makeLabel("requestCustomerLabel");
    currentExpiryLabel = makeLabel("currentExpiryLabel");
    packageLabel = makeLabel("packageInfoLabel");
    newExpiryLabel = makeLabel("newExpiryLabel");
    noteLabel = makeLabel("hintLabel");
    layout->addWidget(card);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(8);
    approveButton = new QPushButton("Đồng ý", this);
    approveButton->setObjectName("approveButton");
    approveButton->setProperty("variant", "primary");
    rejectButton = new QPushButton("Từ chối", this);
    rejectButton->setObjectName("rejectButton");
    rejectButton->setProperty("variant", "danger");
    auto* backButton = new QPushButton("Quay lại (không xử lý)", this);
    backButton->setObjectName("backButton");
    for (QPushButton* b : {approveButton, rejectButton, backButton}) {
        b->setCursor(Qt::PointingHandCursor);
        buttonRow->addWidget(b);
    }
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setTextFormat(Qt::PlainText);
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);
    layout->addStretch();

    lockTimer = new QTimer(this);
    lockTimer->setSingleShot(true);
    lockTimer->setInterval(LOCK_MS);
    connect(lockTimer, &QTimer::timeout, this, &ReviewPage::UpdateButtons);

    connect(approveButton, &QPushButton::clicked, this, &ReviewPage::ApproveClicked);
    connect(rejectButton, &QPushButton::clicked, this, &ReviewPage::RejectClicked);
    connect(backButton, &QPushButton::clicked, this, [this] {
        ShowStatus(statusLabel, "", false);
        emit BackRequested();
    });

    Refresh();
}

void ReviewPage::Refresh() {
    if (queuePanel) queuePanel->Refresh();   // số yêu cầu chờ đổi sau mỗi lần xử lý
    shownCustomerID.clear();
    shownPackageID.clear();
    shownStatus = PeekNextRequest(shownCustomerID, shownPackageID);
    canApprove = false;

    if (shownStatus == RequestStatus::EMPTY) {
        countLabel->setText("Không có yêu cầu nào chờ duyệt.");
        customerLabel->setText("Khách: -");
        currentExpiryLabel->setText("Hạn hiện tại: -");
        packageLabel->setText("Gói xin gia hạn: -");
        newExpiryLabel->setText("Hạn mới dự kiến: -");
        noteLabel->setText("Khi hội viên gửi yêu cầu, yêu cầu sẽ hiện ở đây theo thứ tự gửi.");
        UpdateButtons();
        return;
    }

    countLabel->setText(QString("Có %1 yêu cầu chờ duyệt, xử lý theo thứ tự gửi.").arg(renewQueue.size()));
    auto pit = gymPackages.find(shownPackageID);
    bool hasPackage = pit != gymPackages.end();
    packageLabel->setText(hasPackage
        ? QString("Gói xin gia hạn: %1 - %2 ngày - %3")
              .arg(Q(pit->second.name)).arg(pit->second.durationDays).arg(FormatPrice(pit->second.price))
        : "Gói xin gia hạn: " + Q(shownPackageID) + " (không còn tồn tại)");

    if (shownStatus == RequestStatus::CUSTOMER_DELETED) {
        customerLabel->setText("Khách: " + Q(shownCustomerID) + " (đã bị xóa)");
        currentExpiryLabel->setText("Hạn hiện tại: -");
        newExpiryLabel->setText("Hạn mới dự kiến: -");
        noteLabel->setText("Khách này đã bị xóa sau khi gửi yêu cầu, nên chỉ có thể bỏ yêu cầu.");
        UpdateButtons();
        return;
    }

    const Customer& c = customers.at(shownCustomerID);
    customerLabel->setText("Khách: " + Q(c.customerID) + " - " + Q(c.name) +
                           (c.phone.empty() ? QString() : " - " + Q(c.phone)));
    currentExpiryLabel->setText("Hạn hiện tại: " + ToDisplayDate(c.expiryDate) + " (" +
                                ExpiryStatusText(DaysLeft(c)) + ")");
    if (hasPackage) {
        canApprove = true;
        newExpiryLabel->setText("Hạn mới dự kiến: " +
                                ToDisplayDate(PreviewRenewal(shownCustomerID, shownPackageID)));
        noteLabel->setText(DaysLeft(c) >= 0
            ? "Thẻ còn hạn nên thời hạn của gói được cộng nối tiếp từ hạn hiện tại."
            : "Thẻ đã hết hạn nên thời hạn của gói được tính từ hôm nay (" + ToDisplayDate(today) + ").");
    } else {
        newExpiryLabel->setText("Hạn mới dự kiến: -");
        noteLabel->setText("Gói tập này không còn trong gym_packages.txt nên không thể đồng ý.");
    }
    UpdateButtons();
}

void ReviewPage::UpdateButtons() {
    bool unlocked = !lockTimer->isActive();
    approveButton->setEnabled(unlocked && canApprove);
    rejectButton->setEnabled(unlocked && shownStatus != RequestStatus::EMPTY);
    rejectButton->setText(shownStatus == RequestStatus::CUSTOMER_DELETED ? "Bỏ yêu cầu" : "Từ chối");
}

bool ReviewPage::ShownIsStillHead() {
    std::string customerID, packageID;
    RequestStatus status = PeekNextRequest(customerID, packageID);
    if (status == shownStatus && customerID == shownCustomerID && packageID == shownPackageID)
        return true;
    Refresh();
    ShowStatus(statusLabel, "Hàng đợi vừa thay đổi, chưa xử lý gì. Kiểm tra lại yêu cầu đang hiện.", true);
    return false;
}

void ReviewPage::ApproveClicked() {
    if (!canApprove || !ShownIsStillHead()) return;
    std::string id = shownCustomerID;
    bool renewed = ProcessNextRequest(true);
    lockTimer->start();
    Refresh();
    if (renewed) {
        const Customer& c = customers.at(id);
        ShowStatus(statusLabel,
                   QString("Đã duyệt yêu cầu của %1 - %2. Hạn mới: %3.")
                       .arg(Q(id), Q(c.name), ToDisplayDate(c.expiryDate)),
                   false);
    } else {
        ShowStatus(statusLabel, "Không gia hạn được: khách hoặc gói tập không còn tồn tại.", true);
    }
}

void ReviewPage::RejectClicked() {
    if (shownStatus == RequestStatus::EMPTY) return;
    bool deleted = shownStatus == RequestStatus::CUSTOMER_DELETED;
    QString id = Q(shownCustomerID);
    if (!deleted &&
        !AskConfirm(this, "Từ chối yêu cầu",
                    "Từ chối yêu cầu gia hạn của " + id + "?\n\nYêu cầu sẽ bị xóa khỏi hàng đợi "
                    "và hạn thẻ không đổi.", "Từ chối", true))
        return;
    if (!ShownIsStillHead()) return;
    ProcessNextRequest(false);
    lockTimer->start();
    Refresh();
    ShowStatus(statusLabel,
               deleted ? "Đã bỏ yêu cầu của khách đã bị xóa (" + id + ")."
                       : "Đã từ chối yêu cầu của " + id + ".",
               false);
}
