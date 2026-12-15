#include "date_utils.h"

#include <cstdio>
#include <ctime>

using namespace std;

bool IsLeap(int year) {
    if (year % 4 == 0 && year % 100 != 0) return true;
    else if (year % 400 == 0) return true;
    return false;
}

int DaysInMonth(int month, int year) {
    // Các tháng có 31 ngày
    int arr[] = {1, 3, 5, 7, 8, 10, 12};
    for (int i = 0; i < 7; i++) {
        if (month == arr[i]) {
            return 31;
        }
    }

    // Tháng 2
    if (month == 2) {
        if (IsLeap(year)) {
            return 29;
        }
        else return 28;
    }
    // Các tháng còn lại
    return 30;
}

int ConvertToDays(const string& date) {
    int day, month, year;
    if (sscanf(date.c_str(), "%d_%d_%d", &day, &month, &year) != 3) return -1;
    if (year < 2000) return -1;
    int days = 0;

    // Cộng ngày trong tháng
    for (int m = 1; m < month; m++) {
        days += DaysInMonth(m, year);
    }

    // Cộng ngày trong năm
    for (int y = 2000; y < year; y++) {
        days += IsLeap(y) ? 366 : 365;
    }

    // Cộng nốt ngày
    days += day - 1;
    return days;
}

string ToDateString(int days) {
    // Quy đổi ra chuỗi ngày định dạng d_m_y khi biết số ngày kể từ 1_1_2000
    if (days < 0) return "";

    // Tìm năm
    int y = 2000;
    while (1) {
        int daysInYear = (IsLeap(y)) ? 366 : 365;
        if (days < daysInYear) break;
        days -= daysInYear;
        y++;
    }

    // Tìm tháng
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (IsLeap(y)) daysInMonth[1] = 29;
    int m = 1;
    while (days >= daysInMonth[m - 1]) {
        days -= daysInMonth[m - 1];
        m++;
    }

    // Tìm ngày
    int d = days + 1;
    return to_string(d) + "_" + to_string(m) + "_" + to_string(y);
}

string GetToday() {
    time_t now = time(0);            // lấy thời điểm hiện tại
    tm* t = localtime(&now);         // đổi sang ngày giờ theo múi giờ máy

    int d = t->tm_mday;              // ngày: 1-31
    int m = t->tm_mon + 1;           // tháng: tm_mon chạy 0-11 nên phải +1
    int y = t->tm_year + 1900;       // năm: tm_year tính từ 1900 nên phải +1900

    return to_string(d) + "_" + to_string(m) + "_" + to_string(y);
}

// Đọc một dãy chữ số (1 đến maxLen chữ số) từ vị trí pos; không có thì trả false.
static bool ReadNumber(const string& s, size_t& pos, size_t maxLen, int& value) {
    size_t start = pos;
    value = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
        if (pos - start >= maxLen) return false;   // quá dài
        value = value * 10 + (s[pos] - '0');
        pos++;
    }
    return pos > start;
}

bool IsValidDate(const string& s) {
    size_t pos = 0;
    int d, m, y;
    if (!ReadNumber(s, pos, 2, d)) return false;
    if (pos >= s.size() || s[pos++] != '_') return false;
    if (!ReadNumber(s, pos, 2, m)) return false;
    if (pos >= s.size() || s[pos++] != '_') return false;
    if (!ReadNumber(s, pos, 4, y)) return false;
    if (pos != s.size()) return false;             // dư ký tự

    if (m < 1 || m > 12) return false;
    if (y < 1) return false;
    return d >= 1 && d <= DaysInMonth(m, y);
}
