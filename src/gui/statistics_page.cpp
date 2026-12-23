#include "statistics_page.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "admin_table.h"
#include "renewal.h"
#include "statistics.h"
#include "text_utils.h"

namespace {
enum Column { COL_ID, COL_NAME, COL_MEMBERS, COL_ACTIVE, COL_SALES, COL_REVENUE, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }

// Một ô số liệu: chữ chú thích nhỏ ở trên, giá trị lớn ở dưới. Trả nhãn giá trị.
QLabel* AddCard(QHBoxLayout* row, QWidget* parent, const QString& caption, const char* objectName) {
    auto* card = new QFrame(parent);
    card->setObjectName("infoCard");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);
    auto* captionLabel = new QLabel(caption, card);
    captionLabel->setObjectName("hintLabel");
    captionLabel->setWordWrap(true);
    auto* value = new QLabel(card);
    value->setObjectName(objectName);
    value->setProperty("role", "statValue");
    layout->addWidget(captionLabel);
    layout->addWidget(value);
    row->addWidget(card, 1);
    return value;
}
}  // namespace

StatisticsPage::StatisticsPage(const std::string& actorID, QWidget* parent)
    : PageBase(parent), actorID(actorID) {
    setObjectName("statisticsPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Thống kê", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto* memberRow = new QHBoxLayout();
    memberRow->setSpacing(12);
    totalValue = AddCard(memberRow, this, "Tổng số hội viên", "totalValue");
    activeValue = AddCard(memberRow, this, "Còn hạn", "activeValue");
    soonValue = AddCard(memberRow, this,
                        QString("Sắp hết hạn (%1 ngày)").arg(EXPIRING_SOON_DAYS), "soonValue");
    expiredValue = AddCard(memberRow, this, "Đã hết hạn", "expiredValue");
    layout->addLayout(memberRow);

    auto* revenueRow = new QHBoxLayout();
    revenueRow->setSpacing(12);
    revenueValue = AddCard(revenueRow, this, "Doanh thu tổng", "revenueValue");
    monthValue = AddCard(revenueRow, this, "Doanh thu tháng này", "monthValue");
    layout->addLayout(revenueRow);

    table = MakeTable(this, "statisticsTable",
                      {"Gói", "Tên gói", "Hội viên", "Còn hạn", "Lượt mua", "Doanh thu"}, COL_NAME);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(table, 1);

    auto* note = new QLabel("Hội viên được tính vào gói của lần mua gần nhất; \"Còn hạn\" gồm cả thẻ "
                            "sắp hết hạn. Doanh thu là tổng giá tại thời điểm mua, kể cả của hội viên "
                            "đã bị xóa.", this);
    note->setObjectName("hintLabel");
    note->setWordWrap(true);
    layout->addWidget(note);

    Refresh();
}

void StatisticsPage::Refresh() {
    Statistics s;
    ComputeStatistics(actorID, s);
    totalValue->setText(QString::number(s.totalMembers));
    activeValue->setText(QString::number(s.activeMembers));
    soonValue->setText(QString::number(s.expiringSoon));
    expiredValue->setText(QString::number(s.expired));
    revenueValue->setText(FormatPrice(s.totalRevenue));
    monthValue->setText(FormatPrice(s.monthRevenue));

    table->clearContents();
    table->setRowCount((int)s.packages.size());
    for (int row = 0; row < (int)s.packages.size(); row++) {
        const PackageStats& p = s.packages[row];
        QStringList cells = {p.gymPackageID.empty() ? "-" : Q(p.gymPackageID), Q(p.name),
                             QString::number(p.members), QString::number(p.activeMembers),
                             QString::number(p.sales), FormatPrice(p.revenue)};
        for (int col = 0; col < COL_COUNT; col++)
            table->setItem(row, col, new QTableWidgetItem(cells[col]));
    }
}
