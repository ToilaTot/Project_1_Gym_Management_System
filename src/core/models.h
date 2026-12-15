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

struct Staff {
    std::string staffID;
    std::string name;
};

enum class Role { STAFF, MEMBER };

// username chính là staffID hoặc customerID. Mật khẩu lưu chuỗi thường.
struct Account {
    std::string username;
    std::string password;
    Role role;
};

// durationDays: số ngày cộng thêm khi gia hạn.
struct GymPackage {
    std::string ID;
    std::string name;
    int durationDays;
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
