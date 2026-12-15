#include "date_format.h"

#include <cstdio>

#include "date_utils.h"

QDate ParseDataDate(const std::string& dmy) {
    if (!IsValidDate(dmy)) return QDate();
    int d = 0, m = 0, y = 0;
    if (sscanf(dmy.c_str(), "%d_%d_%d", &d, &m, &y) != 3) return QDate();
    return QDate(y, m, d);
}

std::string ToDataDate(const QDate& date) {
    if (!date.isValid()) return "";
    return std::to_string(date.day()) + "_" + std::to_string(date.month()) + "_" +
           std::to_string(date.year());
}

QString ToDisplayDate(const std::string& dmy) {
    QDate date = ParseDataDate(dmy);
    return date.isValid() ? date.toString(DISPLAY_DATE_FORMAT) : QString::fromStdString(dmy);
}
