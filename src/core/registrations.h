#pragma once
#include <string>

// Nhóm 6: đếm khách đăng ký bằng prefixSum (phần xử lý, không in).
// Phần in của CountRegistered nằm trong console/menus.

// Kéo dài prefixSum đến ngày T; mỗi ngày mới lặp lại giá trị của ngày trước.
void ExtendPrefixSum(int T);

// Có khách mới hôm nay: ExtendPrefixSum(hôm nay) rồi prefixSum[hôm nay]++. O(1).
void AddRegistration();

// Kết quả đếm khách đăng ký từ A đến B. count = -1 nếu có ít nhất một lỗi.
struct RegisteredCount {
    bool badStart = false;   // A trước 1_1_2000
    bool badEnd = false;     // B sau hôm nay
    bool badOrder = false;   // A sau B (chỉ xét khi hai lỗi trên không có)
    int count = -1;
};

// Phần tính của CountRegistered: số khách đăng ký từ ngày A đến ngày B (tính cả hai đầu), O(1).
// Sai cả badStart và badEnd thì bật cả hai cờ.
RegisteredCount ComputeRegistered(const std::string& A, const std::string& B);
