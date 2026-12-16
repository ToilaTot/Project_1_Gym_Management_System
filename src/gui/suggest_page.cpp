#include "suggest_page.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cmath>

#include "exercises.h"
#include "globals.h"
#include "text_utils.h"

SuggestPage::SuggestPage(bool isStaff, QWidget* parent) : PageBase(parent), isStaff(isStaff) {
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
    suggestButton->setCursor(Qt::PointingHandCursor);
    connect(suggestButton, &QPushButton::clicked, this, &SuggestPage::SuggestClicked);
    for (QLineEdit* e : {weightEdit, minutesEdit})
        connect(e, &QLineEdit::returnPressed, suggestButton, &QPushButton::click);
    buttonRow->addWidget(suggestButton);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    table = new QTableWidget(0, 3, this);
    table->setObjectName("suggestTable");
    table->setHorizontalHeaderLabels({"Bài tập", "Thời lượng (phút)", "Calo (kcal)"});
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

    totalLabel = new QLabel(this);
    totalLabel->setObjectName("resultLabel");
    layout->addWidget(totalLabel);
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
    emptyLabel->setText(isStaff
        ? "Chưa có bài tập nào nên chưa gợi ý được. Thêm bài tập ở trang Quản lý bài tập."
        : "Chưa có bài tập nào nên chưa gợi ý được. Vui lòng liên hệ nhân viên phòng gym.");
    emptyLabel->setVisible(empty);
    weightEdit->setEnabled(!empty);
    minutesEdit->setEnabled(!empty);
    suggestButton->setEnabled(!empty);
    ClearResult();
}

void SuggestPage::ClearResult() {
    table->setRowCount(0);
    table->setVisible(false);
    totalLabel->clear();
    totalLabel->setVisible(false);
    ShowStatus(statusLabel, "", false);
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

    Recommendation r = SolveRecommendation(minutes, weight);
    if (r.chosen.empty()) {
        ShowStatus(statusLabel, QString("Không có bài tập nào vừa trong %1 phút.").arg(minutes), false);
        return;
    }

    table->setRowCount((int)r.chosen.size());
    for (int row = 0; row < (int)r.chosen.size(); row++) {
        const Exercise& e = exercises[r.chosen[row]];
        table->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(e.name)));
        table->setItem(row, 1, new QTableWidgetItem(QString::number(std::lround(e.hours * 60))));
        table->setItem(row, 2, new QTableWidgetItem(QString::number(Calories(e, weight))));
    }
    table->setVisible(true);
    totalLabel->setText(QString("Tổng thời gian: %1 phút   ·   Tổng calo: %2 kcal")
                            .arg(r.totalMinutes).arg(r.totalCalories));
    totalLabel->setVisible(true);
}
