#pragma once
#include <exception>
#include <string>

// Nhóm 2: nhập liệu an toàn từ bàn phím. Hết dữ liệu (Ctrl+Z / hết file) thì exit(0).
//
// Chế độ cho phép hủy (allowCancel = true): dòng nhập đúng "0" nghĩa là hủy và ném
// InputCancelled; prompt được thêm gợi ý "(0 = quay lại)". Menu bắt exception này
// và quay về. Mặc định (false): "0" chỉ là một giá trị bình thường.
class InputCancelled : public std::exception {
public:
    const char* what() const noexcept override { return "input cancelled"; }
};

// In prompt, đọc cả một dòng.
std::string ReadLine(const std::string& prompt, bool allowCancel = false);

// Đọc số nguyên; sai (chữ, dư ký tự, quá lớn) thì báo và hỏi lại.
int ReadInt(const std::string& prompt, bool allowCancel = false);

// Đọc số thực; sai (hoặc nan/inf) thì báo và hỏi lại.
double ReadDouble(const std::string& prompt, bool allowCancel = false);

// Hỏi lại đến khi IsValidDate đúng.
std::string ReadDate(const std::string& prompt, bool allowCancel = false);
