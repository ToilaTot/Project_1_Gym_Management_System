#pragma once
#include <string>

// Nhóm 2: nhập liệu an toàn từ bàn phím. Hết dữ liệu (Ctrl+Z / hết file) thì exit(0).

// In prompt, đọc cả một dòng.
std::string ReadLine(const std::string& prompt);

// Đọc số nguyên; sai (chữ, dư ký tự, quá lớn) thì báo và hỏi lại.
int ReadInt(const std::string& prompt);

// Đọc số thực; sai (hoặc nan/inf) thì báo và hỏi lại.
double ReadDouble(const std::string& prompt);

// Hỏi lại đến khi IsValidDate đúng.
std::string ReadDate(const std::string& prompt);
