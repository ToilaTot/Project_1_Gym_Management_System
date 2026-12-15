#pragma once
#include <QDate>
#include <QString>
#include <string>

// Đổi ngày giữa dạng lưu trữ d_m_y (core, file .txt) và dạng hiển thị dd/mm/yyyy (giao diện).
// Mọi ngày hiện trên giao diện Qt đều đi qua các hàm này; dữ liệu bên trong vẫn là d_m_y.

// Định dạng hiển thị, dùng cho QDateEdit::setDisplayFormat.
inline const QString DISPLAY_DATE_FORMAT = "dd/MM/yyyy";

// "d_m_y" -> QDate. Chuỗi sai dạng hoặc ngày không có thật: QDate không hợp lệ.
QDate ParseDataDate(const std::string& dmy);

// QDate -> "d_m_y" (không có số 0 đầu, ví dụ "5_1_2026"). QDate không hợp lệ: chuỗi rỗng.
std::string ToDataDate(const QDate& date);

// "d_m_y" -> "dd/mm/yyyy" (ví dụ "5_1_2026" -> "05/01/2026").
// Chuỗi không đọc được thì trả nguyên văn, để không giấu dữ liệu lỗi.
QString ToDisplayDate(const std::string& dmy);
