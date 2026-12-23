#pragma once

// Tài khoản của nhân viên và admin (tài khoản hội viên do customers.* tạo và xóa).

// Tài khoản admin mặc định, có sẵn trong dữ liệu mẫu và được tạo lại nếu không còn admin nào.
inline const char* const DEFAULT_ADMIN_USERNAME = "admin";
inline const char* const DEFAULT_ADMIN_PASSWORD = "admin123";

// Gọi sau khi nạp dữ liệu (LoadAll):
// - dữ liệu hoàn toàn mới (chưa cấp mã nhân viên nào) thì tạo sẵn nhân viên NV001;
// - không có tài khoản ADMIN nào thì tạo admin mặc định.
// Nhân viên đã bị admin xóa không được tạo lại, vì staffCounter lúc đó đã lớn hơn 0.
void EnsureDefaultAccounts();
