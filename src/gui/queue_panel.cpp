#include "queue_panel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>

#include "dialogs.h"
#include "globals.h"
#include "packages.h"
#include "renewal.h"

QueuePanel::QueuePanel(const std::string& actorID, QWidget* parent) : QFrame(parent), actorID(actorID) {
    setObjectName("queuePanel");
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 10, 16, 10);
    stateLabel = new QLabel(this);
    stateLabel->setObjectName("queueStateLabel");
    toggleButton = new QPushButton(this);
    toggleButton->setObjectName("queueToggleButton");
    toggleButton->setCursor(Qt::PointingHandCursor);
    layout->addWidget(stateLabel, 1);
    layout->addWidget(toggleButton);
    connect(toggleButton, &QPushButton::clicked, this, &QueuePanel::ToggleClicked);
    Refresh();
}

void QueuePanel::Refresh() {
    stateLabel->setText(QString::fromStdString(QueueStatusText()));
    stateLabel->setProperty("warn", !renewQueueOpen);
    toggleButton->setText(renewQueueOpen ? "Đóng hàng đợi" : "Mở hàng đợi");
    toggleButton->setProperty("variant", renewQueueOpen ? "" : "primary");
    for (QWidget* w : {static_cast<QWidget*>(stateLabel), static_cast<QWidget*>(toggleButton)}) {
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
}

void QueuePanel::ToggleClicked() {
    bool open = !renewQueueOpen;
    QString text = open
        ? QString("Mở lại hàng đợi gia hạn?\n\nHội viên gửi được yêu cầu, nhân viên gia hạn trực tiếp và "
                  "thêm khách mới được theo thời hạn và giá hiện tại của các gói tập.")
        : QString("Đóng hàng đợi gia hạn?\n\nTrong lúc đóng: hội viên không gửi được yêu cầu mới, không gia hạn "
                  "trực tiếp và không thêm khách hàng mới được. %1 yêu cầu đang chờ vẫn duyệt hoặc từ chối được.")
              .arg(renewQueue.size());
    if (!AskConfirm(this, open ? "Mở hàng đợi" : "Đóng hàng đợi", text,
                    open ? "Mở hàng đợi" : "Đóng hàng đợi", false))
        return;
    SetRenewQueueOpen(actorID, open);
    Refresh();
    emit QueueChanged();
}
