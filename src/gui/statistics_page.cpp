#include "statistics_page.h"

#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "admin_table.h"
#include "date_format.h"
#include "globals.h"
#include "statistics.h"
#include "text_utils.h"

namespace {
enum Column { COL_ID, COL_NAME, COL_MEMBERS, COL_SALES, COL_REVENUE, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }

// Một số liệu: chữ chú thích nhỏ ở trên, giá trị lớn ở dưới. Trả nhãn giá trị.
QLabel* AddValue(QVBoxLayout* layout, QWidget* parent, const QString& caption, const char* objectName) {
    auto* captionLabel = new QLabel(caption, parent);
    captionLabel->setObjectName("hintLabel");
    auto* value = new QLabel(parent);
    value->setObjectName(objectName);
    value->setProperty("role", "statValue");
    layout->addWidget(captionLabel);
    layout->addWidget(value);
    return value;
}

// Khung trắng chứa một số liệu.
QLabel* AddCard(QHBoxLayout* row, QWidget* parent, const QString& caption, const char* objectName) {
    auto* card = new QFrame(parent);
    card->setObjectName("infoCard");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);
    row->addWidget(card, 1);
    return AddValue(layout, card, caption, objectName);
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

    auto* totalRow = new QHBoxLayout();
    totalRow->setSpacing(12);
    totalValue = AddCard(totalRow, this, "Tổng số hội viên", "totalValue");
    revenueValue = AddCard(totalRow, this, "Doanh thu tổng", "revenueValue");
    layout->addLayout(totalRow);

    // Khung "Doanh thu theo tháng": tiêu đề, rồi ô chọn tháng, năm bên trái và hai số liệu bên phải.
    auto* monthCard = new QFrame(this);
    monthCard->setObjectName("infoCard");
    auto* monthLayout = new QVBoxLayout(monthCard);
    monthLayout->setContentsMargins(16, 12, 16, 12);
    monthLayout->setSpacing(8);
    auto* monthTitle = new QLabel("Doanh thu theo tháng", monthCard);
    monthTitle->setObjectName("dialogTitle");
    monthLayout->addWidget(monthTitle);

    auto* monthRow = new QHBoxLayout();
    monthRow->setSpacing(12);
    monthCombo = new QComboBox(monthCard);
    monthCombo->setObjectName("monthCombo");
    monthCombo->setFixedWidth(130);
    yearCombo = new QComboBox(monthCard);
    yearCombo->setObjectName("yearCombo");
    yearCombo->setFixedWidth(100);
    QDate now = ParseDataDate(today);
    for (int year = now.year(); year >= MIN_REVENUE_YEAR; year--)
        yearCombo->addItem(QString::number(year), year);
    FillMonths();
    monthCombo->setCurrentIndex(monthCombo->findData(now.month()));
    monthRow->addWidget(monthCombo);
    monthRow->addWidget(yearCombo);
    monthRow->addSpacing(16);
    auto* monthRevenueLayout = new QVBoxLayout();
    monthRevenueLayout->setSpacing(4);
    monthRevenueValue = AddValue(monthRevenueLayout, monthCard, "Doanh thu trong tháng", "monthRevenueValue");
    monthRow->addLayout(monthRevenueLayout, 1);
    auto* monthSalesLayout = new QVBoxLayout();
    monthSalesLayout->setSpacing(4);
    monthSalesValue = AddValue(monthSalesLayout, monthCard, "Lượt mua trong tháng", "monthSalesValue");
    monthRow->addLayout(monthSalesLayout, 1);
    monthLayout->addLayout(monthRow);
    layout->addWidget(monthCard);

    connect(monthCombo, &QComboBox::currentIndexChanged, this, &StatisticsPage::ShowMonthlyRevenue);
    connect(yearCombo, &QComboBox::currentIndexChanged, this, [this] {
        FillMonths();
        ShowMonthlyRevenue();
    });

    table = MakeTable(this, "statisticsTable",
                      {"Gói", "Tên gói", "Hội viên", "Lượt mua", "Doanh thu"}, COL_NAME);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(table, 1);

    auto* note = new QLabel("Hội viên được tính vào gói của lần mua gần nhất. Doanh thu là tổng giá tại "
                            "thời điểm mua, kể cả của hội viên đã bị xóa.", this);
    note->setObjectName("hintLabel");
    note->setWordWrap(true);
    layout->addWidget(note);

    Refresh();
}

void StatisticsPage::FillMonths() {
    QSignalBlocker blocker(monthCombo);
    int selected = monthCombo->currentData().toInt();   // 0 khi chưa có mục nào
    int year = yearCombo->currentData().toInt();
    monthCombo->clear();
    for (int month = 1; month <= 12; month++)
        if (IsValidRevenueMonth(month, year)) monthCombo->addItem(QString("Tháng %1").arg(month), month);
    // Tháng cũ không có trong năm mới chọn (sau tháng hiện tại): lùi về tháng cuối chọn được.
    int index = monthCombo->findData(selected);
    monthCombo->setCurrentIndex(index >= 0 ? index : monthCombo->count() - 1);
}

void StatisticsPage::ShowMonthlyRevenue() {
    MonthlyRevenue r;
    if (IsAdmin(actorID))
        r = GetMonthlyRevenue(monthCombo->currentData().toInt(), yearCombo->currentData().toInt());
    monthRevenueValue->setText(FormatPrice(r.revenue));
    monthSalesValue->setText(QString::number(r.sales));
}

void StatisticsPage::Refresh() {
    Statistics s;
    ComputeStatistics(actorID, s);
    totalValue->setText(QString::number(s.totalMembers));
    revenueValue->setText(FormatPrice(s.totalRevenue));
    ShowMonthlyRevenue();

    table->clearContents();
    table->setRowCount((int)s.packages.size());
    for (int row = 0; row < (int)s.packages.size(); row++) {
        const PackageStats& p = s.packages[row];
        QStringList cells = {p.gymPackageID.empty() ? "-" : Q(p.gymPackageID), Q(p.name),
                             QString::number(p.members), QString::number(p.sales),
                             FormatPrice(p.revenue)};
        for (int col = 0; col < COL_COUNT; col++)
            table->setItem(row, col, new QTableWidgetItem(cells[col]));
    }
}
