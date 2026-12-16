#pragma once
#include <QColor>
#include <QStyledItemDelegate>

// Delegate cho các bảng có dòng "thẻ sắp hết hạn". Ô nào đặt SOON_ROLE = true thì khi dòng được
// chọn sẽ vẽ chữ màu cảnh báo trên nền tím đậm, thay cho nền tím sáng mặc định (vốn che mất
// màu cảnh báo). Dòng không chọn và các ô khác vẽ như bình thường.
class ExpiryDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    static constexpr int SOON_ROLE = Qt::UserRole + 1;

    static QColor WarningColor() { return QColor("#ef4444"); }
    static QColor SelectedBackground() { return QColor("#31205a"); }

    // Nền của dòng sắp hết hạn khi không chọn: màu cảnh báo, trong suốt một phần để chữ vẫn rõ.
    static QColor RowBackground() {
        QColor c = WarningColor();
        c.setAlpha(70);
        return c;
    }

    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override;
};
