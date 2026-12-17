#include "exercises_page.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "dialogs.h"
#include "exercise_dialog.h"
#include "exercises.h"
#include "globals.h"

namespace {
enum Column { COL_NAME, COL_MET, COL_HOURS, COL_MINUTES, COL_COUNT };
QString Q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ExercisesPage::ExercisesPage(QWidget* parent) : PageBase(parent) {
    setObjectName("exercisesPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Quản lý bài tập", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(8);
    auto* addButton = new QPushButton("Thêm", this);
    addButton->setObjectName("addButton");
    editButton = new QPushButton("Sửa", this);
    editButton->setObjectName("editButton");
    editButton->setProperty("variant", "secondary");
    removeButton = new QPushButton("Xóa", this);
    removeButton->setObjectName("removeButton");
    removeButton->setProperty("variant", "danger");
    toolbar->addStretch();
    for (QPushButton* b : {addButton, editButton, removeButton}) {
        b->setCursor(Qt::PointingHandCursor);
        toolbar->addWidget(b);
    }
    layout->addLayout(toolbar);

    table = new QTableWidget(0, COL_COUNT, this);
    table->setObjectName("exerciseTable");
    table->setHorizontalHeaderLabels({"Tên bài tập", "MET", "Thời lượng (giờ)", "Thời lượng (phút)"});
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setAlternatingRowColors(true);
    QHeaderView* header = table->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    layout->addWidget(table, 1);

    countLabel = new QLabel(this);
    countLabel->setObjectName("exerciseCountLabel");
    layout->addWidget(countLabel);
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setTextFormat(Qt::PlainText);
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);

    connect(table, &QTableWidget::itemSelectionChanged, this, &ExercisesPage::UpdateButtons);
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { EditClicked(); });
    connect(addButton, &QPushButton::clicked, this, &ExercisesPage::AddClicked);
    connect(editButton, &QPushButton::clicked, this, &ExercisesPage::EditClicked);
    connect(removeButton, &QPushButton::clicked, this, &ExercisesPage::RemoveClicked);

    Refresh();
}

void ExercisesPage::Refresh() { Populate(SelectedName()); }

std::string ExercisesPage::SelectedName() const {
    QList<QTableWidgetItem*> items = table->selectedItems();
    if (items.isEmpty()) return "";
    return table->item(items.first()->row(), COL_NAME)->text().toStdString();
}

void ExercisesPage::Populate(const std::string& keepName) {
    std::vector<Exercise> list = exercises;   // bản sao để sắp, không đổi thứ tự trong core
    std::sort(list.begin(), list.end(), [](const Exercise& a, const Exercise& b) {
        return Q(a.name).localeAwareCompare(Q(b.name)) < 0;
    });
    {
        QSignalBlocker blocker(table);
        table->clearSelection();
        table->clearContents();
        table->setRowCount((int)list.size());
        for (int row = 0; row < (int)list.size(); row++) {
            const Exercise& e = list[row];
            QStringList cells = {Q(e.name), QString::number(e.MET), QString::number(e.hours),
                                 QString::number(std::lround(e.hours * 60))};
            for (int col = 0; col < COL_COUNT; col++)
                table->setItem(row, col, new QTableWidgetItem(cells[col]));
            if (e.name == keepName) table->selectRow(row);
        }
    }
    countLabel->setText(list.empty() ? QString("Chưa có bài tập nào. Bấm Thêm để tạo bài đầu tiên.")
                                     : QString("Tổng: %1 bài tập").arg(list.size()));
    UpdateButtons();
}

void ExercisesPage::UpdateButtons() {
    bool hasSelection = !SelectedName().empty();
    editButton->setEnabled(hasSelection);
    removeButton->setEnabled(hasSelection);
}

void ExercisesPage::AddClicked() {
    if ((int)exercises.size() >= MAX_EXERCISES) {
        ShowStatus(statusLabel, QString("Đã đủ %1 bài tập, hãy xóa bớt trước khi thêm.").arg(MAX_EXERCISES), true);
        return;
    }
    ExerciseDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;

    std::string name = dialog.Name().toStdString();
    if (!AddExercise(name, dialog.MET(), dialog.Hours())) {
        ShowStatus(statusLabel, "Không thêm được bài tập: dữ liệu không hợp lệ hoặc trùng tên.", true);
        return;
    }
    Populate(name);
    ShowStatus(statusLabel, "Đã thêm bài tập " + Q(name) + ".", false);
}

void ExercisesPage::EditClicked() {
    std::string name = SelectedName();
    int index = FindExercise(name);
    if (index < 0) return;

    ExerciseDialog dialog(exercises[index], this);
    if (dialog.exec() != QDialog::Accepted) return;

    if (!UpdateExercise(name, dialog.MET(), dialog.Hours())) {
        ShowStatus(statusLabel, "Không sửa được: bài tập không còn tồn tại hoặc dữ liệu không hợp lệ.", true);
        return;
    }
    Populate(name);
    ShowStatus(statusLabel, "Đã cập nhật bài tập " + Q(name) + ".", false);
}

void ExercisesPage::RemoveClicked() {
    std::string name = SelectedName();
    if (name.empty()) return;
    if (!AskConfirm(this, "Xóa bài tập",
                    "Xóa bài tập \"" + Q(name).toHtmlEscaped() + "\"?<br><br>Thao tác này không hoàn tác được.",
                    "Xóa", true))
        return;

    if (RemoveExercise(name)) ShowStatus(statusLabel, "Đã xóa bài tập " + Q(name) + ".", false);
    else ShowStatus(statusLabel, "Không xóa được: bài tập không còn tồn tại.", true);
    Populate("");
}
