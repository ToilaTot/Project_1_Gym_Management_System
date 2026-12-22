#include "expiring_page.h"

#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

#include "customers.h"
#include "date_format.h"
#include "expiry_delegate.h"
#include "globals.h"
#include "renewal.h"
#include "text_utils.h"

namespace {
enum Column { COL_ID, COL_NAME, COL_PHONE, COL_EXPIRY, COL_STATUS, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ExpiringPage::ExpiringPage(QWidget* parent) : PageBase(parent) {
    setObjectName("expiringPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Thẻ sắp hết hạn", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel(
        QString("Thẻ còn từ 0 đến %1 ngày, sớm hết hạn nhất ở trên. Thẻ đã hết hạn không hiện ở đây.")
            .arg(EXPIRING_SOON_DAYS), this);
    intro->setObjectName("hintLabel");
    intro->setWordWrap(true);
    layout->addWidget(intro);

    table = new QTableWidget(0, COL_COUNT, this);
    table->setObjectName("expiringTable");
    table->setItemDelegate(new ExpiryDelegate(table));
    table->setHorizontalHeaderLabels({"Mã", "Họ tên", "SĐT", "Ngày hết hạn", "Trạng thái"});
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setWordWrap(false);
    QHeaderView* header = table->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    layout->addWidget(table, 1);

    countLabel = new QLabel(this);
    countLabel->setObjectName("expiringCountLabel");
    layout->addWidget(countLabel);

    Refresh();
}

void ExpiringPage::Refresh() {
    auto soon = CollectExpiringSoon();
    table->clearContents();
    table->setRowCount((int)soon.size());
    for (int row = 0; row < (int)soon.size(); row++) {
        const Customer& c = customers.at(soon[row].first);
        QStringList cells = {Q(c.customerID), Q(c.name), c.phone.empty() ? "(không có)" : Q(c.phone),
                             ToDisplayDate(c.expiryDate), ExpiryStatusText(soon[row].second)};
        for (int col = 0; col < COL_COUNT; col++) {
            auto* item = new QTableWidgetItem(cells[col]);
            item->setBackground(ExpiryDelegate::RowBackground());
            item->setForeground(ExpiryDelegate::WarningColor());
            item->setData(ExpiryDelegate::SOON_ROLE, true);
            if (col == COL_STATUS) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
            }
            table->setItem(row, col, item);
        }
    }
    countLabel->setText(soon.empty() ? QString("Không có thẻ nào sắp hết hạn.")
                                     : QString("Tổng: %1 khách").arg(soon.size()));
}
