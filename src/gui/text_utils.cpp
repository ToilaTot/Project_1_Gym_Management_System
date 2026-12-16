#include "text_utils.h"

#include <QChar>
#include <cmath>

QString FoldForSearch(const QString& text) {
    QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString folded;
    folded.reserve(decomposed.size());
    for (QChar ch : decomposed) {
        if (ch.category() == QChar::Mark_NonSpacing) continue;   // dấu thanh, dấu mũ, dấu móc
        if (ch == QChar(0x0111) || ch == QChar(0x0110)) ch = QChar('d');   // đ, Đ không tách được
        folded.append(ch.toLower());
    }
    return folded;
}

QString FormatPrice(int price) {
    QString digits = QString::number(price < 0 ? -static_cast<long long>(price) : price);
    QString grouped;
    for (int i = 0; i < digits.size(); i++) {
        if (i > 0 && (digits.size() - i) % 3 == 0) grouped.append('.');
        grouped.append(digits[i]);
    }
    return (price < 0 ? "-" : "") + grouped + " VNĐ";
}

QString ExpiryStatusText(int daysLeft) {
    if (daysLeft > 0) return QString("Còn %1 ngày").arg(daysLeft);
    if (daysLeft == 0) return "Hết hạn hôm nay";
    return QString("Đã hết hạn %1 ngày").arg(-daysLeft);
}

bool ParseDecimal(const QString& text, double& value) {
    QString s = text.trimmed();
    s.replace(',', '.');
    bool ok = false;
    double v = s.toDouble(&ok);
    if (!ok || !std::isfinite(v)) return false;
    value = v;
    return true;
}
