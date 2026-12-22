#pragma once
#include <QColor>
#include <QStyledItemDelegate>

// Delegate cho các bảng có dòng "thẻ sắp hết hạn". Ô nào đặt SOON_ROLE = true thì khi dòng được
// chọn vẫn giữ chữ màu cảnh báo trên nền chọn, thay cho màu chữ chọn mặc định (vốn che mất
// màu cảnh báo). Dòng không chọn và các ô khác vẽ như bình thường.
class ExpiryDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    static constexpr int SOON_ROLE = Qt::UserRole + 1;

    static QColor WarningColor() { return QColor("#dc2626"); }
    static QColor ValidColor() { return QColor("#65a30d"); }           // trạng thái "còn hạn"
    static QColor SelectedBackground() { return QColor("#dbeafe"); }   // như dòng thường được chọn

    // Nền của dòng sắp hết hạn khi không chọn: màu cảnh báo, rất nhạt để chữ đỏ vẫn rõ.
    static QColor RowBackground() {
        QColor c = WarningColor();
        c.setAlpha(24);
        return c;
    }

    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override;
};
