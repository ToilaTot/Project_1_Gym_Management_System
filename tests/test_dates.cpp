#undef NDEBUG
#include <cassert>
#include <iostream>
#include <string>

#include "date_utils.h"

using namespace std;

int main() {
    // Mốc: 1_1_2000 = 0
    assert(ConvertToDays("1_1_2000") == 0);
    assert(ConvertToDays("2_1_2000") == 1);
    assert(ConvertToDays("1_1_2001") == 366);          // 2000 nhuận
    assert(ConvertToDays("1_3_2000") == 31 + 29);
    assert(ToDateString(0) == "1_1_2000");
    assert(ToDateString(-1) == "");

    // Năm < 2000 hoặc chuỗi không đọc được
    assert(ConvertToDays("31_12_1999") == -1);
    assert(ConvertToDays("abc") == -1);
    assert(ConvertToDays("") == -1);

    // Năm nhuận
    assert(IsLeap(2000) && IsLeap(2024) && !IsLeap(1900) && !IsLeap(2023) && !IsLeap(2100));
    assert(DaysInMonth(2, 2024) == 29 && DaysInMonth(2, 2023) == 28);
    assert(DaysInMonth(4, 2026) == 30 && DaysInMonth(12, 2026) == 31);

    // 29_2_2024 vòng đi vòng về, và ngày sau là 1_3_2024
    int leapDay = ConvertToDays("29_2_2024");
    assert(ToDateString(leapDay) == "29_2_2024");
    assert(ToDateString(leapDay + 1) == "1_3_2024");

    // Vòng ConvertToDays <-> ToDateString cho mọi ngày 2000..2100,
    // và mỗi ngày liền sau hơn ngày trước đúng 1.
    int prev = -1, count = 0;
    for (int y = 2000; y <= 2100; y++) {
        for (int m = 1; m <= 12; m++) {
            for (int d = 1; d <= DaysInMonth(m, y); d++) {
                string s = to_string(d) + "_" + to_string(m) + "_" + to_string(y);
                int days = ConvertToDays(s);
                assert(days == prev + 1);
                assert(ToDateString(days) == s);
                prev = days;
                count++;
            }
        }
    }
    assert(count == 101 * 365 + 25);                  // 25 năm nhuận: 2000, 2004, ..., 2096 (2100 không nhuận)

    // IsValidDate: hợp lệ
    assert(IsValidDate("29_2_2024"));
    assert(IsValidDate("31_12_2026"));
    assert(IsValidDate("1_1_1999"));                    // không chặn năm < 2000

    // IsValidDate: không hợp lệ
    assert(!IsValidDate("29_2_2023"));
    assert(!IsValidDate("32_1_2026"));
    assert(!IsValidDate("0_1_2026"));
    assert(!IsValidDate("1_13_2026"));
    assert(!IsValidDate("1_0_2026"));
    assert(!IsValidDate("31_4_2026"));
    assert(!IsValidDate("1_1_2026x"));
    assert(!IsValidDate(" 1_1_2026"));
    assert(!IsValidDate("1_1_2026 "));
    assert(!IsValidDate("1-1-2026"));
    assert(!IsValidDate("1_1"));
    assert(!IsValidDate("1__2026"));
    assert(!IsValidDate("-1_1_2026"));
    assert(!IsValidDate("1_1_20260"));
    assert(!IsValidDate(""));

    // GetToday phải ra ngày hợp lệ và >= 1_1_2000
    string t = GetToday();
    assert(IsValidDate(t));
    assert(ConvertToDays(t) > 0);

    cout << "test_dates: tat ca deu dat (" << count << " ngay)\n";
    return 0;
}
