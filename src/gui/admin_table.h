#pragma once
#include <QHeaderView>
#include <QStringList>
#include <QTableWidget>

// Bảng chỉ đọc, chọn cả dòng, cùng kiểu với các bảng khác; cột stretchColumn giãn hết chỗ trống.
inline QTableWidget* MakeTable(QWidget* parent, const char* objectName, const QStringList& headers,
                               int stretchColumn) {
    auto* table = new QTableWidget(0, headers.size(), parent);
    table->setObjectName(objectName);
    table->setHorizontalHeaderLabels(headers);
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
    header->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
    return table;
}

// Giá trị cột đầu của dòng đang chọn, rỗng nếu không chọn dòng nào.
inline QString SelectedKey(const QTableWidget* table) {
    QList<QTableWidgetItem*> items = table->selectedItems();
    return items.isEmpty() ? QString() : table->item(items.first()->row(), 0)->text();
}
