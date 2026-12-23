#include "packages_page.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <map>

#include "admin_table.h"
#include "dialogs.h"
#include "form_dialog.h"
#include "globals.h"
#include "packages.h"
#include "queue_panel.h"
#include "renewal.h"
#include "statistics.h"
#include "text_utils.h"

namespace {
enum Column { COL_ID, COL_NAME, COL_DAYS, COL_PRICE, COL_MEMBERS, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }

// Số tiền: chữ số liền, hoặc nhóm ba chữ số ngăn bằng dấu chấm như trên bảng ("1.500.000").
bool ParsePrice(const QString& text, int& price) {
    static const QRegularExpression pattern("^(\\d+|\\d{1,3}(\\.\\d{3})+)$");
    QString s = text.trimmed();
    if (!pattern.match(s).hasMatch()) return false;
    bool ok = false;
    price = s.remove('.').toInt(&ok);
    return ok;
}
}  // namespace

PackagesPage::PackagesPage(const std::string& actorID, QWidget* parent)
    : PageBase(parent), actorID(actorID) {
    setObjectName("packagesPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Quản lý gói tập", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Không xóa được gói đang có hội viên còn hạn hoặc đang chờ duyệt gia hạn. "
                             "Đổi giá không làm đổi doanh thu đã ghi. Gói đang có yêu cầu chờ duyệt: đóng hàng "
                             "đợi, duyệt hoặc từ chối hết yêu cầu rồi mới đổi thời hạn, giá; xong thì mở lại.",
                             this);
    intro->setObjectName("hintLabel");
    intro->setWordWrap(true);
    layout->addWidget(intro);

    queuePanel = new QueuePanel(actorID, this);
    layout->addWidget(queuePanel);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    auto* addButton = new QPushButton("Thêm", this);
    addButton->setObjectName("addButton");
    addButton->setProperty("variant", "primary");
    editButton = new QPushButton("Sửa", this);
    editButton->setObjectName("editButton");
    removeButton = new QPushButton("Xóa", this);
    removeButton->setObjectName("removeButton");
    removeButton->setProperty("variant", "danger");
    toolbar->addStretch();
    for (QPushButton* b : {addButton, editButton, removeButton}) {
        b->setCursor(Qt::PointingHandCursor);
        toolbar->addWidget(b);
    }
    layout->addLayout(toolbar);

    table = MakeTable(this, "packageTable",
                      {"Mã", "Tên gói", "Thời hạn (ngày)", "Giá", "Hội viên còn hạn"}, COL_NAME);
    layout->addWidget(table, 1);

    countLabel = new QLabel(this);
    countLabel->setObjectName("packageCountLabel");
    layout->addWidget(countLabel);
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setTextFormat(Qt::PlainText);
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);

    connect(table, &QTableWidget::itemSelectionChanged, this, &PackagesPage::UpdateButtons);
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { EditPackage(SelectedKey(table)); });
    connect(addButton, &QPushButton::clicked, this, [this] { EditPackage(""); });
    connect(editButton, &QPushButton::clicked, this, [this] { EditPackage(SelectedKey(table)); });
    connect(removeButton, &QPushButton::clicked, this, &PackagesPage::RemoveClicked);

    Refresh();
}

void PackagesPage::Refresh() {
    ShowStatus(statusLabel, "", false);
    queuePanel->Refresh();
    Populate(SelectedKey(table));
}

void PackagesPage::Populate(const QString& keepID) {
    Statistics statistics;
    ComputeStatistics(actorID, statistics);
    std::map<std::string, int> activeMembers;
    for (const PackageStats& s : statistics.packages) activeMembers[s.gymPackageID] = s.activeMembers;

    std::vector<GymPackage> list = GetGymPackages();
    {
        QSignalBlocker blocker(table);
        table->clearSelection();
        table->clearContents();
        table->setRowCount((int)list.size());
        for (int row = 0; row < (int)list.size(); row++) {
            const GymPackage& p = list[row];
            QStringList cells = {Q(p.ID), Q(p.name), QString::number(p.durationDays), FormatPrice(p.price),
                                 QString::number(activeMembers[p.ID])};
            for (int col = 0; col < COL_COUNT; col++)
                table->setItem(row, col, new QTableWidgetItem(cells[col]));
            if (cells[COL_ID] == keepID) table->selectRow(row);
        }
    }
    countLabel->setText(list.empty() ? QString("Chưa có gói tập nào. Bấm Thêm để tạo gói đầu tiên.")
                                     : QString("Tổng: %1 gói").arg(list.size()));
    UpdateButtons();
}

void PackagesPage::UpdateButtons() {
    bool hasSelection = !SelectedKey(table).isEmpty();
    editButton->setEnabled(hasSelection);
    removeButton->setEnabled(hasSelection);
}

void PackagesPage::EditPackage(const QString& ID) {
    bool adding = ID.isEmpty();
    auto it = gymPackages.find(ID.toStdString());
    if (!adding && it == gymPackages.end()) return;
    GymPackage old = adding ? GymPackage{"", "", 0, 0} : it->second;

    FormDialog dialog(adding ? "Thêm gói tập" : "Sửa gói tập " + ID, adding ? "Thêm" : "Lưu", this);
    QLineEdit* idEdit = adding ? dialog.AddLine("Mã gói", "packageIdEdit") : nullptr;
    QLineEdit* nameEdit = dialog.AddLine("Tên gói", "packageNameEdit", Q(old.name));
    QLineEdit* daysEdit = dialog.AddLine("Thời hạn (ngày)", "packageDaysEdit",
                                         adding ? QString() : QString::number(old.durationDays));
    QLineEdit* priceEdit = dialog.AddLine("Giá (VNĐ)", "packagePriceEdit",
                                          adding ? QString() : QString::number(old.price));
    if (idEdit) idEdit->setPlaceholderText("Ví dụ: 2M");
    daysEdit->setPlaceholderText(QString("Từ 1 đến %1").arg(MAX_PACKAGE_DAYS));
    priceEdit->setPlaceholderText("Ví dụ: 300000");

    std::string id = ID.toStdString();
    dialog.SetSubmit([&]() -> QString {
        bool ok = false;
        int days = daysEdit->text().trimmed().toInt(&ok), price = 0;
        if (!ok) return "Thời hạn phải là số nguyên (số ngày).";
        if (!ParsePrice(priceEdit->text(), price)) return "Giá phải là số nguyên không âm (đồng).";
        std::string name = nameEdit->text().trimmed().toStdString();
        if (idEdit) id = idEdit->text().trimmed().toStdString();
        AdminError error = adding ? AddPackage(actorID, id, name, days, price)
                                  : UpdatePackage(actorID, id, name, days, price);
        if (!adding && error == AdminError::PACKAGE_IN_REQUEST) return Q(PackageChangeBlockedText(id));
        return Q(AdminErrorText(error));
    });
    if (dialog.exec() != QDialog::Accepted) return;

    Populate(Q(id));
    ShowStatus(statusLabel, (adding ? "Đã thêm gói " : "Đã cập nhật gói ") + Q(id) + ".", false);
}

void PackagesPage::RemoveClicked() {
    QString ID = SelectedKey(table);
    auto it = gymPackages.find(ID.toStdString());
    if (it == gymPackages.end()) return;
    if (!AskConfirm(this, "Xóa gói tập",
                    "Xóa gói <b>" + ID.toHtmlEscaped() + "</b> (" + Q(it->second.name).toHtmlEscaped() +
                        ")?<br><br>Thao tác này không hoàn tác được.",
                    "Xóa", true))
        return;
    AdminError error = RemovePackage(actorID, ID.toStdString());
    Populate(error == AdminError::OK ? QString() : ID);
    bool ok = error == AdminError::OK;
    ShowStatus(statusLabel, ok ? "Đã xóa gói " + ID + "." : Q(AdminErrorText(error)), !ok);
}
