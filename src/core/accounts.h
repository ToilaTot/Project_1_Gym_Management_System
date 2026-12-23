#pragma once
#include <string>
#include <vector>

#include "auth.h"
#include "models.h"

// Nhóm 10: quản lý tài khoản nhân viên và admin (tài khoản hội viên do customers.* tạo và xóa).
// Mọi hàm quản lý chỉ admin gọi được; tài khoản hội viên coi như không tồn tại (NOT_FOUND).

// Tài khoản admin mặc định, có sẵn trong dữ liệu mẫu và được tạo lại nếu không còn admin nào.
inline const char* const DEFAULT_ADMIN_USERNAME = "admin";
inline const char* const DEFAULT_ADMIN_PASSWORD = "admin123";

struct AccountInfo {
    std::string username;
    std::string name;    // họ tên trong staffs
    Role role;           // STAFF hoặc ADMIN
    bool locked;
};

// Gọi sau khi nạp dữ liệu (LoadAll):
// - dữ liệu hoàn toàn mới (chưa cấp mã nhân viên nào) thì tạo sẵn nhân viên NV001;
// - không có tài khoản ADMIN nào thì tạo admin mặc định.
// Nhân viên đã bị admin xóa không được tạo lại, vì staffCounter lúc đó đã lớn hơn 0.
void EnsureDefaultAccounts();

// Mọi tài khoản STAFF và ADMIN, sắp theo tên đăng nhập.
AdminError ListAccounts(const std::string& actorID, std::vector<AccountInfo>& list);

// Thêm nhân viên hoặc admin; mật khẩu ban đầu = tên đăng nhập. role khác STAFF, ADMIN thì
// INVALID_VALUES. username rỗng: nhân viên được cấp mã NVxxx, admin bắt buộc nhập.
// username tự nhập không có khoảng trắng và không được có dạng KH<số> / NV<số> (trùng mã tự cấp).
// Thành công thì gán tên đăng nhập đã tạo cho createdUsername.
AdminError AddAccount(const std::string& actorID, Role role, const std::string& name,
                      const std::string& username, std::string& createdUsername);

// Khóa hoặc mở khóa. Khóa: không khóa admin cuối cùng (LAST_ADMIN), không tự khóa (SELF_ACTION).
AdminError SetAccountLocked(const std::string& actorID, const std::string& username, bool locked);

// Xóa tài khoản và hồ sơ trong staffs. Cùng ràng buộc như khóa.
AdminError RemoveAccount(const std::string& actorID, const std::string& username);

// Đặt mật khẩu về lại bằng tên đăng nhập.
AdminError ResetPassword(const std::string& actorID, const std::string& username);
