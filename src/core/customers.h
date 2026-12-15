#pragma once
#include <string>

// Nhóm 5: khách hàng và nhân viên (A3 mới có GenerateCustomerID; A4 bổ sung phần còn lại).

// Tăng customerCounter, trả "KH" + 6 chữ số: KH000001, KH000002, ...
std::string GenerateCustomerID();
