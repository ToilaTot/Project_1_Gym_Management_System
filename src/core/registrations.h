#pragma once
#include <string>

// Nhóm 6: đếm khách đăng ký bằng prefixSum.

// Kéo dài prefixSum đến ngày T; mỗi ngày mới lặp lại giá trị của ngày trước.
void ExtendPrefixSum(int T);

// Có khách mới hôm nay: ExtendPrefixSum(hôm nay) rồi prefixSum[hôm nay]++. O(1).
void AddRegistration();

// Số khách đăng ký từ ngày A đến ngày B (tính cả hai đầu), O(1).
// Ngày sai thì in thông báo và trả -1:
//   A trước 1_1_2000        -> "Ngày bắt đầu không hợp lệ"
//   B sau hôm nay           -> "Ngày kết thúc chỉ được tính đến ngày hôm nay"
//   (hai lỗi trên in cả hai nếu sai cả hai)
//   A sau B                 -> "Ngày nhập vào không hợp lệ"
int CountRegistered(const std::string& A, const std::string& B);
