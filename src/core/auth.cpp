#include "auth.h"

#include "customers.h"
#include "globals.h"

using namespace std;

LoginResult CheckLogin(const string& username, const string& password, Role& role) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.password != password) return LoginResult::WRONG_CREDENTIALS;
    if (it->second.locked) return LoginResult::LOCKED;
    role = it->second.role;
    return LoginResult::OK;
}

bool IsAdmin(const string& username) {
    auto it = accounts.find(username);
    return it != accounts.end() && it->second.role == Role::ADMIN && !it->second.locked;
}

bool IsValidPassword(const string& password) {
    return !password.empty() && !HasForbiddenChar(password);
}

bool SetPassword(const string& username, const string& oldPassword, const string& newPassword) {
    auto it = accounts.find(username);
    if (it == accounts.end() || it->second.password != oldPassword) return false;
    if (!IsValidPassword(newPassword)) return false;
    it->second.password = newPassword;
    return true;
}

string AdminErrorText(AdminError error) {
    switch (error) {
        case AdminError::OK: return "";
        case AdminError::NO_PERMISSION: return "Bạn không đủ quyền thực hiện thao tác này.";
        case AdminError::NOT_FOUND: return "Không tìm thấy mục cần thao tác.";
        case AdminError::INVALID_NAME:
            return "Tên không hợp lệ: không được rỗng, không chứa dấu | hoặc xuống dòng, không đúng bằng 0.";
        case AdminError::INVALID_USERNAME:
            return "Tên đăng nhập không hợp lệ: không rỗng, không có khoảng trắng hoặc dấu |, "
                   "không đúng bằng 0, không trùng dạng mã KH... / NV....";
        case AdminError::USERNAME_TAKEN: return "Tên đăng nhập đã tồn tại.";
        case AdminError::SELF_ACTION: return "Không thể tự khóa hoặc tự xóa tài khoản của chính mình.";
        case AdminError::LAST_ADMIN: return "Không thể khóa hoặc xóa quản trị viên cuối cùng.";
        case AdminError::INVALID_VALUES: return "Giá trị không hợp lệ hoặc ngoài giới hạn cho phép.";
        case AdminError::DUPLICATE_NAME: return "Tên này đã được dùng.";
        case AdminError::LIMIT_REACHED: return "Đã đủ số lượng tối đa, hãy xóa bớt trước khi thêm.";
        case AdminError::INVALID_ID: return "Mã không hợp lệ: không rỗng, không có khoảng trắng hoặc dấu |, không đúng bằng 0.";
        case AdminError::DUPLICATE_ID: return "Mã này đã tồn tại.";
        case AdminError::PACKAGE_IN_USE: return "Không xóa được: gói đang có hội viên còn hạn sử dụng.";
        case AdminError::PACKAGE_IN_REQUEST: return "Không xóa được: gói đang nằm trong yêu cầu gia hạn chờ duyệt.";
    }
    return "";
}
