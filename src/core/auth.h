#pragma once
#include <string>

#include "models.h"

// Nhóm 4: đăng nhập và phân quyền (phần lõi, không đọc bàn phím). Login và ChangePassword
// có hỏi nhập nằm trong console/menus.

// LOCKED chỉ trả về khi mật khẩu đúng, để người không biết mật khẩu không dò được trạng thái.
enum class LoginResult { OK, WRONG_CREDENTIALS, LOCKED };

// Trả OK khi tài khoản tồn tại, mật khẩu khớp và không bị khóa; khi đó gán role cho tham số.
LoginResult CheckLogin(const std::string& username, const std::string& password, Role& role);

// Kết quả của các hàm quản trị. Mọi hàm quản trị nhận actorID (người đang thao tác) và trả
// NO_PERMISSION nếu người đó không phải admin; khác OK thì dữ liệu không đổi.
enum class AdminError {
    OK,
    NO_PERMISSION,
    NOT_FOUND,
    INVALID_NAME,
    INVALID_USERNAME,
    USERNAME_TAKEN,
    SELF_ACTION,
    LAST_ADMIN,
    INVALID_VALUES,
    DUPLICATE_NAME,
    LIMIT_REACHED,
    INVALID_ID,
    DUPLICATE_ID,
    PACKAGE_IN_USE,
    PACKAGE_IN_REQUEST
};

// Câu báo lỗi tiếng Việt, console và Qt dùng chung; OK trả chuỗi rỗng.
std::string AdminErrorText(AdminError error);

// Đúng khi tài khoản tồn tại, có vai trò ADMIN và không bị khóa. Mọi hàm quản trị kiểm tra bằng hàm này.
bool IsAdmin(const std::string& username);

// Mật khẩu hợp lệ: không rỗng, không chứa '|', '\r', '\n'.
bool IsValidPassword(const std::string& password);

// Đổi mật khẩu: false nếu tài khoản không tồn tại, mật khẩu cũ sai hoặc mật khẩu mới không hợp lệ.
bool SetPassword(const std::string& username, const std::string& oldPassword,
                 const std::string& newPassword);
