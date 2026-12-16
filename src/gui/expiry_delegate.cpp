#include "expiry_delegate.h"

void ExpiryDelegate::initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const {
    QStyledItemDelegate::initStyleOption(option, index);
    if (!(option->state & QStyle::State_Selected) || !index.data(SOON_ROLE).toBool()) return;
    // Bỏ cờ chọn để style không tô selection-background-color, rồi tự đặt nền và màu chữ.
    option->state &= ~QStyle::State_Selected;
    option->backgroundBrush = SelectedBackground();
    option->palette.setColor(QPalette::Text, WarningColor());
}
