#pragma once
// Dựng nhanh tài khoản nhân viên, admin cho test, không qua các hàm có kiểm tra quyền.
#include <string>

#include "customers.h"
#include "globals.h"

inline std::string AddTestStaff(const std::string& name) {
    std::string id = GenerateStaffID();
    staffs[id] = {id, name};
    accounts[id] = {id, id, Role::STAFF};
    return id;
}

// Thêm tài khoản admin/admin123 và trả tên đăng nhập.
inline std::string AddTestAdmin() {
    staffs["admin"] = {"admin", "Quan tri"};
    accounts["admin"] = {"admin", "admin123", Role::ADMIN};
    return "admin";
}
