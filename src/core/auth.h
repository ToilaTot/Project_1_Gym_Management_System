#pragma once
#include <string>

#include "models.h"

// Nhóm 4: đăng nhập (phần lõi, không đọc bàn phím). Login và ChangePassword
// có hỏi nhập nằm trong console/menus.

// Đúng khi tài khoản tồn tại và mật khẩu khớp; gán role cho tham số.
bool CheckLogin(const std::string& username, const std::string& password, Role& role);

// Mật khẩu hợp lệ: không rỗng, không chứa '|', '\r', '\n'.
bool IsValidPassword(const std::string& password);

// Đổi mật khẩu: false nếu tài khoản không tồn tại, mật khẩu cũ sai hoặc mật khẩu mới không hợp lệ.
bool SetPassword(const std::string& username, const std::string& oldPassword,
                 const std::string& newPassword);
