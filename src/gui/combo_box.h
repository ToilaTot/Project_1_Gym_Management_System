#pragma once
#include <QComboBox>
#include <QStyledItemDelegate>

// Số dòng hiện cùng lúc trong danh sách xổ xuống; có nhiều hơn thì cuộn.
const int COMBO_VISIBLE_ITEMS = 4;

// Ô chọn dùng chung của app. Giới hạn số dòng chỉ có tác dụng nhờ "combobox-popup: 0" trong style.qss;
// luật đó cũng làm danh sách thả xuống ngay dưới ô thay vì phủ lên ô.
inline QComboBox* MakeComboBox(QWidget* parent, const char* objectName) {
    auto* combo = new QComboBox(parent);
    combo->setObjectName(objectName);
    combo->setMaxVisibleItems(COMBO_VISIBLE_ITEMS);
    combo->setItemDelegate(new QStyledItemDelegate(combo));   // để luật ::item trong style.qss áp dụng được
    return combo;
}
