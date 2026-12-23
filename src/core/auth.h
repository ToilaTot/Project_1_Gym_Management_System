#pragma once
#include <string>

#include "models.h"

// Nhóm 4: đăng nhập và phân quyền (phần lõi, không đọc bàn phím). Login và ChangePassword
// có hỏi nhập nằm trong console/menus.

// LOCKED chỉ trả về khi mật khẩu đúng, để người không biết mật khẩu không dò được trạng thái.
enum class LoginResult { OK, WRONG_CREDENTIALS, LOCKED };

// Trả OK khi tài khoản tồn tại, mật khẩu khớp và không bị khóa; khi đó gán role cho tham số.
LoginResult CheckLogin(const std::string& username, const std::string& password, Role& role);

// Đúng khi tài khoản tồn tại, có vai trò ADMIN và không bị khóa. Mọi hàm quản trị kiểm tra bằng hàm này.
bool IsAdmin(const std::string& username);

// Mật khẩu hợp lệ: không rỗng, không chứa '|', '\r', '\n'.
bool IsValidPassword(const std::string& password);

// Đổi mật khẩu: false nếu tài khoản không tồn tại, mật khẩu cũ sai hoặc mật khẩu mới không hợp lệ.
bool SetPassword(const std::string& username, const std::string& oldPassword,
                 const std::string& newPassword);
