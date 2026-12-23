#include "customers_page.h"

#include <QBrush>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include "customer_dialog.h"
#include "customers.h"
#include "dialogs.h"
#include "expiry_delegate.h"
#include "date_format.h"
#include "globals.h"
#include "renewal.h"
#include "text_utils.h"

namespace {

enum Column { COL_ID, COL_NAME, COL_PHONE, COL_REGISTER, COL_EXPIRY, COL_STATUS, COL_COUNT };


QString Q(const std::string& s) { return QString::fromStdString(s); }

}  // namespace

CustomersPage::CustomersPage(QWidget* parent) : PageBase(parent) {
    setObjectName("customersPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Quản lý khách hàng", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    searchEdit = new QLineEdit(this);
    searchEdit->setObjectName("searchEdit");
    searchEdit->setPlaceholderText("Tìm theo mã hoặc họ tên...");
    searchEdit->setClearButtonEnabled(true);
    toolbar->addWidget(searchEdit, 1);

    addButton = new QPushButton("Thêm", this);
    addButton->setObjectName("addButton");
    editButton = new QPushButton("Sửa", this);
    editButton->setObjectName("editButton");
    removeButton = new QPushButton("Xóa", this);
    removeButton->setObjectName("removeButton");
    for (QPushButton* b : {addButton, editButton, removeButton}) {
        b->setCursor(Qt::PointingHandCursor);
        toolbar->addWidget(b);
    }
    // Màu nút theo variant trong style.qss; Sửa là nút thường nên không đặt.
    addButton->setProperty("variant", "primary");
    removeButton->setProperty("variant", "danger");
    layout->addLayout(toolbar);

    table = new QTableWidget(0, COL_COUNT, this);
    table->setObjectName("customerTable");
    table->setItemDelegate(new ExpiryDelegate(table));
    table->setHorizontalHeaderLabels(
        {"Mã", "Họ tên", "SĐT", "Ngày đăng ký", "Ngày hết hạn", "Trạng thái"});
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setAlternatingRowColors(true);
    table->setFocusPolicy(Qt::StrongFocus);
    QHeaderView* header = table->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->verticalHeader()->setDefaultSectionSize(36);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    layout->addWidget(table, 1);

    auto* footer = new QHBoxLayout();
    countLabel = new QLabel(this);
    countLabel->setObjectName("hintLabel");
    auto* legend = new QLabel(
        QString("Dòng tô đỏ: thẻ còn từ 0 đến %1 ngày. Chữ mờ: thẻ đã hết hạn.")
            .arg(EXPIRING_SOON_DAYS), this);
    legend->setObjectName("hintLabel");
    footer->addWidget(countLabel);
    footer->addStretch();
    footer->addWidget(legend);
    layout->addLayout(footer);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);

    connect(searchEdit, &QLineEdit::textChanged, this, [this] { Populate(SelectedID()); });
    connect(table, &QTableWidget::itemSelectionChanged, this, &CustomersPage::UpdateButtons);
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { EditClicked(); });
    connect(addButton, &QPushButton::clicked, this, &CustomersPage::AddClicked);
    connect(editButton, &QPushButton::clicked, this, &CustomersPage::EditClicked);
    connect(removeButton, &QPushButton::clicked, this, &CustomersPage::RemoveClicked);

    Refresh();
}

void CustomersPage::Refresh() {
    if (renewQueueOpen && statusLabel->text() == QUEUE_CLOSED_CUSTOMER_TEXT)
        ShowStatus(statusLabel, "", false);   // hàng đợi đã mở lại: thông báo cũ không còn đúng
    Populate(SelectedID());
}

std::string CustomersPage::SelectedID() const {
    QList<QTableWidgetItem*> items = table->selectedItems();
    if (items.isEmpty()) return "";
    return table->item(items.first()->row(), COL_ID)->data(Qt::UserRole).toString().toStdString();
}

void CustomersPage::Populate(const std::string& keepID) {
    QString query = FoldForSearch(searchEdit->text().trimmed());
    std::vector<Customer> all = GetAllCustomers();   // đã sắp theo mã tăng dần

    QSignalBlocker blocker(table);   // không phát itemSelectionChanged giữa chừng
    table->setUpdatesEnabled(false);
    table->clearContents();
    table->setRowCount(0);

    int shown = 0;
    for (const Customer& c : all) {
        if (!query.isEmpty() && !FoldForSearch(Q(c.customerID)).contains(query) &&
            !FoldForSearch(Q(c.name)).contains(query))
            continue;
        int row = table->rowCount();
        table->insertRow(row);

        int left = DaysLeft(c);
        bool soon = left >= 0 && left <= EXPIRING_SOON_DAYS;
        bool expired = left < 0;
        QStringList cells = {Q(c.customerID), Q(c.name), c.phone.empty() ? "(không có)" : Q(c.phone),
                             ToDisplayDate(c.registerDate), ToDisplayDate(c.expiryDate),
                             ExpiryStatusText(left)};
        for (int col = 0; col < COL_COUNT; col++) {
            auto* item = new QTableWidgetItem(cells[col]);
            if (col == COL_ID) item->setData(Qt::UserRole, Q(c.customerID));
            if (col == COL_PHONE && c.phone.empty()) item->setForeground(QColor("#6b7280"));
            if (soon) {
                item->setBackground(ExpiryDelegate::RowBackground());
                item->setForeground(ExpiryDelegate::WarningColor());
                item->setData(ExpiryDelegate::SOON_ROLE, true);
            }
            if (expired) item->setForeground(QColor("#6b7280"));
            if (col == COL_STATUS && !soon && !expired) item->setForeground(ExpiryDelegate::ValidColor());
            if (col == COL_STATUS && soon) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
            }
            table->setItem(row, col, item);
        }
        shown++;
    }
    table->setUpdatesEnabled(true);
    blocker.unblock();

    if (all.empty()) countLabel->setText("Chưa có khách hàng nào.");
    else if (shown == 0) countLabel->setText("Không có khách nào khớp \"" + searchEdit->text().trimmed() + "\".");
    else countLabel->setText(QString("Hiển thị %1 / %2 khách").arg(shown).arg(all.size()));

    SelectCustomer(keepID);
    UpdateButtons();
}

void CustomersPage::SelectCustomer(const std::string& customerID) {
    table->clearSelection();
    if (customerID.empty()) return;
    for (int row = 0; row < table->rowCount(); row++) {
        if (table->item(row, COL_ID)->data(Qt::UserRole).toString().toStdString() == customerID) {
            table->selectRow(row);
            table->scrollToItem(table->item(row, COL_ID));
            return;
        }
    }
}

void CustomersPage::UpdateButtons() {
    bool hasSelection = !SelectedID().empty();
    editButton->setEnabled(hasSelection);
    removeButton->setEnabled(hasSelection);
}

void CustomersPage::AddClicked() {
    if (!renewQueueOpen) {   // thêm khách có mua gói nên cũng tạm dừng
        ShowStatus(statusLabel, QUEUE_CLOSED_CUSTOMER_TEXT, true);
        return;
    }
    CustomerDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;

    std::string id = CreateCustomer(dialog.Name().toStdString(), dialog.Phone().toStdString(),
                                    dialog.PackageID().toStdString());
    if (id.empty()) {
        ShowStatus(statusLabel, "Không thêm được khách: gói tập không tồn tại hoặc dữ liệu không hợp lệ.", true);
        return;
    }
    {
        QSignalBlocker blocker(searchEdit);   // xóa ô tìm để khách mới chắc chắn hiện ra
        searchEdit->clear();
    }
    Populate(id);
    const Customer& c = customers.at(id);
    ShowStatus(statusLabel,
               QString("Đã thêm khách %1 - %2. Hạn thẻ: %3. Mật khẩu đăng nhập mặc định là mã khách.")
                   .arg(Q(id), Q(c.name), ToDisplayDate(c.expiryDate)),
               false);
}

void CustomersPage::EditClicked() {
    std::string id = SelectedID();
    if (id.empty()) return;
    Customer before = customers.at(id);

    CustomerDialog dialog(Q(id), this);
    if (dialog.exec() != QDialog::Accepted) return;

    if (!SetCustomerInfo(id, dialog.Name().toStdString(), dialog.Phone().toStdString())) {
        ShowStatus(statusLabel, "Không sửa được: dữ liệu không hợp lệ.", true);
        return;
    }
    Populate(id);
    const Customer& after = customers.at(id);
    bool changed = after.name != before.name || after.phone != before.phone;
    ShowStatus(statusLabel,
               changed ? QString("Đã cập nhật khách %1.").arg(Q(id))
                       : QString("Khách %1 không có thay đổi.").arg(Q(id)),
               false);
}

void CustomersPage::RemoveClicked() {
    std::string id = SelectedID();
    if (id.empty()) return;
    const Customer c = customers.at(id);

    QString text = QString("Xóa khách %1 - %2?\n\nTài khoản đăng nhập của khách cũng bị xóa. "
                           "Thao tác này không hoàn tác được.").arg(Q(id), Q(c.name));
    if (renewRequests.count(id))
        text += "\n\nKhách đang có yêu cầu gia hạn chờ duyệt; yêu cầu đó sẽ chỉ bị bỏ khi nhân viên duyệt tới.";
    if (!AskConfirm(this, "Xóa khách hàng", text, "Xóa", true)) return;

    if (!RemoveCustomer(id)) {
        ShowStatus(statusLabel, "Không xóa được: khách không còn tồn tại.", true);
    } else {
        ShowStatus(statusLabel, QString("Đã xóa khách %1 - %2.").arg(Q(id), Q(c.name)), false);
    }
    Populate("");
}
