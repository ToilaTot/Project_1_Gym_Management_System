#include "suggest_page.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "exercises.h"
#include "globals.h"
#include "text_utils.h"

SuggestPage::SuggestPage(bool canManage, QWidget* parent) : PageBase(parent), canManage(canManage) {
    setObjectName("suggestPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Gợi ý bài tập", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Chọn các bài đốt được nhiều calo nhất trong thời gian bạn có, "
                             "mỗi bài tập một lần.", this);
    intro->setObjectName("hintLabel");
    intro->setWordWrap(true);
    layout->addWidget(intro);

    emptyLabel = new QLabel(this);
    emptyLabel->setObjectName("noExercisesLabel");
    emptyLabel->setWordWrap(true);
    layout->addWidget(emptyLabel);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    weightEdit = new QLineEdit(this);
    weightEdit->setObjectName("weightEdit");
    weightEdit->setPlaceholderText(QString("Lớn hơn 0, tối đa %1").arg(MAX_WEIGHT_KG));
    minutesEdit = new QLineEdit(this);
    minutesEdit->setObjectName("minutesEdit");
    minutesEdit->setPlaceholderText(QString("Số nguyên từ 1 đến %1").arg(MAX_SESSION_MINUTES));
    for (QLineEdit* e : {weightEdit, minutesEdit}) {
        e->setFixedWidth(260);
        connect(e, &QLineEdit::textChanged, this, &SuggestPage::ClearResult);
    }
    form->addRow("Cân nặng (kg)", weightEdit);
    form->addRow("Thời gian tập (phút)", minutesEdit);
    layout->addLayout(form);

    auto* buttonRow = new QHBoxLayout();
    suggestButton = new QPushButton("Gợi ý", this);
    suggestButton->setObjectName("suggestButton");
    suggestButton->setProperty("variant", "primary");
    suggestButton->setCursor(Qt::PointingHandCursor);
    connect(suggestButton, &QPushButton::clicked, this, &SuggestPage::SuggestClicked);
    for (QLineEdit* e : {weightEdit, minutesEdit})
        connect(e, &QLineEdit::returnPressed, suggestButton, &QPushButton::click);
    buttonRow->addWidget(suggestButton);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    totalLabel = new QLabel(this);
    totalLabel->setObjectName("resultLabel");
    layout->addWidget(totalLabel);
    indexLabel = new QLabel(this);
    indexLabel->setObjectName("combinationLabel");
    layout->addWidget(indexLabel);

    table = new QTableWidget(0, 3, this);
    table->setObjectName("suggestTable");
    table->setHorizontalHeaderLabels({"Tên bài", "Thời gian (phút)", "Calo"});
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setAlternatingRowColors(true);
    QHeaderView* header = table->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    layout->addWidget(table, 1);

    auto* nextRow = new QHBoxLayout();
    nextButton = new QPushButton("Hiển thị kết quả khác", this);
    nextButton->setObjectName("nextButton");
    nextButton->setProperty("variant", "primary");
    nextButton->setCursor(Qt::PointingHandCursor);
    nextButton->setAutoDefault(false);
    connect(nextButton, &QPushButton::clicked, this, &SuggestPage::NextClicked);
    nextRow->addWidget(nextButton);
    nextRow->addStretch();
    layout->addLayout(nextRow);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    layout->addWidget(statusLabel);
    layout->addStretch();

    Refresh();
}

// Danh sách bài tập có thể đã đổi: bỏ kết quả cũ, giữ cân nặng và số phút đã nhập.
void SuggestPage::Refresh() {
    bool empty = exercises.empty();
    emptyLabel->setText(canManage
        ? "Chưa có bài tập nào nên chưa gợi ý được. Thêm bài tập ở trang Quản lý bài tập."
        : "Chưa có bài tập nào nên chưa gợi ý được. Vui lòng liên hệ quản trị viên phòng gym.");
    emptyLabel->setVisible(empty);
    weightEdit->setEnabled(!empty);
    minutesEdit->setEnabled(!empty);
    suggestButton->setEnabled(!empty);
    ClearResult();
}

void SuggestPage::ClearResult() {
    ketQua = KetQuaGoiY();
    current = 0;
    table->setRowCount(0);
    table->setVisible(false);
    totalLabel->clear();
    totalLabel->setVisible(false);
    indexLabel->clear();
    indexLabel->setVisible(false);
    nextButton->setVisible(false);
    ShowStatus(statusLabel, "", false);
}

void SuggestPage::ShowCombination() {
    const ToHopBaiTap& toHop = ketQua.cacToHop[current];
    int n = (int)toHop.cacBai.size();
    table->setRowCount(n + 1);
    auto setRow = [this](int row, const QString& name, int minutes, int calories, bool bold) {
        QStringList cells = {name, QString::number(minutes), QString::number(calories)};
        for (int col = 0; col < 3; col++) {
            auto* item = new QTableWidgetItem(cells[col]);
            if (bold) {
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
            }
            table->setItem(row, col, item);
        }
    };
    for (int row = 0; row < n; row++) {
        const BaiTrongToHop& b = toHop.cacBai[row];
        setRow(row, QString::fromStdString(b.ten), b.phut, b.calo, false);
    }
    setRow(n, "Tổng", toHop.tongPhut, toHop.tongCalo, true);
    indexLabel->setText(QString("Tổ hợp %1/%2").arg(current + 1).arg(ketQua.cacToHop.size()));
}

void SuggestPage::NextClicked() {
    if (ketQua.cacToHop.size() < 2) return;
    current = (current + 1) % (int)ketQua.cacToHop.size();
    ShowCombination();
}

void SuggestPage::SuggestClicked() {
    ClearResult();
    if (exercises.empty()) return;

    double weight = 0;
    if (!ParseDecimal(weightEdit->text(), weight) || weight <= 0 || weight > MAX_WEIGHT_KG) {
        ShowStatus(statusLabel, QString("Cân nặng phải là một số lớn hơn 0 và không quá %1 kg.")
                                    .arg(MAX_WEIGHT_KG), true);
        return;
    }
    bool isInt = false;
    int minutes = minutesEdit->text().trimmed().toInt(&isInt);
    if (!isInt || minutes < 1 || minutes > MAX_SESSION_MINUTES) {
        ShowStatus(statusLabel, QString("Thời gian phải là số nguyên từ 1 đến %1 phút.")
                                    .arg(MAX_SESSION_MINUTES), true);
        return;
    }

    LoiGoiY loi = GoiYBaiTap(weight, minutes, ketQua);
    if (loi != LoiGoiY::OK) {
        // Cân nặng và số phút đã kiểm tra ở trên, nên chỉ còn lỗi quá nhiều bài.
        ShowStatus(statusLabel, QString("Danh sách có hơn %1 bài tập, chưa gợi ý được.").arg(MAX_EXERCISES), true);
        return;
    }
    if (ketQua.cacToHop.empty()) {
        ShowStatus(statusLabel, QString("Không tìm được bài tập nào trong %1 phút.").arg(minutes), false);
        return;
    }

    totalLabel->setText(QString("Tìm được %1 tổ hợp bài tập (%2 kcal)")
                            .arg(ketQua.cacToHop.size()).arg(ketQua.caloLonNhat));
    totalLabel->setVisible(true);
    ShowCombination();
    indexLabel->setVisible(true);
    table->setVisible(true);
    nextButton->setVisible(ketQua.cacToHop.size() >= 2);
}
