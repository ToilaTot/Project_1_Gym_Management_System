#pragma once
#include <string>

// Nhóm 1: ngày tháng. Ngày dạng "d_m_y"; số ngày tính từ 1_1_2000 (ngày đó = 0).

bool IsLeap(int year);
int DaysInMonth(int month, int year);

// "d_m_y" -> số ngày kể từ 1_1_2000; trả -1 nếu không đọc được hoặc năm < 2000.
int ConvertToDays(const std::string& date);

// Hàm ngược của ConvertToDays; trả "" nếu days < 0.
std::string ToDateString(int days);

// Ngày hệ thống dạng "d_m_y".
std::string GetToday();

// Đúng dạng d_m_y, chỉ gồm chữ số, tháng 1-12, ngày có thật.
// Không chặn năm < 2000 (CountRegistered sẽ báo việc đó).
bool IsValidDate(const std::string& s);
