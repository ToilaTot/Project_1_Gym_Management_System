#include "stats_page.h"

#include <QCalendarWidget>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include "date_format.h"
#include "globals.h"
#include "registrations.h"

StatsPage::StatsPage(QWidget* parent) : PageBase(parent) {
    setObjectName("statsPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Thống kê đăng ký", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Đếm số khách đăng ký từ ngày A đến ngày B, tính cả hai ngày.", this);
    intro->setObjectName("hintLabel");
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    QDate now = ParseDataDate(today);
    startEdit = new QDateEdit(QDate(now.year(), now.month(), 1), this);
    startEdit->setObjectName("startDateEdit");
    endEdit = new QDateEdit(now, this);
    endEdit->setObjectName("endDateEdit");
    for (QDateEdit* e : {startEdit, endEdit}) {
        e->setDisplayFormat(DISPLAY_DATE_FORMAT);
        e->setCalendarPopup(true);
        // Lịch bật ra bằng tiếng Việt. Popup là cửa sổ riêng nên không thừa hưởng locale của ô ngày.
        e->calendarWidget()->setLocale(QLocale(QLocale::Vietnamese, QLocale::Vietnam));
        e->setFixedWidth(200);
        connect(e, &QDateEdit::dateChanged, this, &StatsPage::ClearResult);
    }
    form->addRow("Từ ngày (A)", startEdit);
    form->addRow("Đến ngày (B)", endEdit);
    layout->addLayout(form);

    auto* buttonRow = new QHBoxLayout();
    auto* computeButton = new QPushButton("Tính", this);
    computeButton->setObjectName("computeButton");
    computeButton->setProperty("variant", "primary");
    computeButton->setCursor(Qt::PointingHandCursor);
    connect(computeButton, &QPushButton::clicked, this, &StatsPage::ComputeClicked);
    buttonRow->addWidget(computeButton);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    resultLabel = new QLabel(this);
    resultLabel->setObjectName("resultLabel");
    resultLabel->setWordWrap(true);
    layout->addWidget(resultLabel);
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    layout->addWidget(statusLabel);
    layout->addStretch();

    ClearResult();
}

// Số khách có thể đã đổi từ lần xem trước: không giữ kết quả cũ.
void StatsPage::Refresh() { ClearResult(); }

void StatsPage::ClearResult() {
    resultLabel->clear();
    resultLabel->setVisible(false);
    ShowStatus(statusLabel, "", false);
}

void StatsPage::ComputeClicked() {
    ClearResult();
    RegisteredCount r = ComputeRegistered(ToDataDate(startEdit->date()), ToDataDate(endEdit->date()));
    QStringList errors;
    if (r.badStart) errors << "Ngày bắt đầu không hợp lệ";
    if (r.badEnd) errors << "Ngày kết thúc chỉ được tính đến ngày hôm nay";
    if (r.badOrder) errors << "Ngày nhập vào không hợp lệ";
    if (!errors.isEmpty()) {
        ShowStatus(statusLabel, errors.join("\n"), true);
        return;
    }
    resultLabel->setText(QString("Có %1 khách đăng ký từ %2 đến %3.")
                             .arg(r.count)
                             .arg(startEdit->date().toString(DISPLAY_DATE_FORMAT),
                                  endEdit->date().toString(DISPLAY_DATE_FORMAT)));
    resultLabel->setVisible(true);
}
