#pragma once
#include <string>

// Một hội viên. phone có thể rỗng. expiryDate do RenewPackage tính.
// Ngày lưu dạng chuỗi d_m_y, ví dụ "9_12_2026".
struct Customer {
    std::string customerID;
    std::string name;
    std::string phone;
    std::string registerDate;
    std::string expiryDate;
};

// Nhân viên hoặc admin (phân biệt bằng Account.role).
struct Staff {
    std::string staffID;
    std::string name;
};

// ADMIN làm được mọi việc của STAFF, thêm quyền quản trị.
enum class Role { STAFF, MEMBER, ADMIN };

// username là staffID, customerID hoặc tên do admin đặt. Mật khẩu lưu chuỗi thường.
// Tài khoản bị khóa (locked) không đăng nhập được.
struct Account {
    std::string username;
    std::string password;
    Role role;
    bool locked = false;
};

// durationDays: số ngày cộng thêm khi gia hạn.
struct GymPackage {
    std::string ID;
    std::string name;
    int durationDays;
    int price;
};

// Một lần mua gói (đăng ký mới, gia hạn trực tiếp hoặc duyệt yêu cầu). price là giá lúc mua.
struct Transaction {
    std::string date;           // d_m_y
    std::string customerID;
    std::string gymPackageID;
    int price;
};

// Dùng cho bài toán chọn bài đốt nhiều calo trong S giờ.
struct Exercise {
    std::string name;
    double MET;
    double hours;
};

// Kết quả khi xem yêu cầu đầu hàng đợi mà không lấy ra.
enum class RequestStatus { EMPTY, CUSTOMER_DELETED, OK };
