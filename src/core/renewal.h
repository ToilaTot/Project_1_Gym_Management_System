#pragma once
#include <string>

// Nhóm 7: gia hạn thẻ (A4 mới có RenewPackage; A5 bổ sung heap và hàng đợi yêu cầu).

// Hạn mới = max(hạn cũ, hôm nay) + durationDays; ghi expiryDate và đẩy phần tử mới vào heap.
// Khách hoặc gói không tồn tại: trả false, không đổi gì.
bool RenewPackage(const std::string& customerID, const std::string& gymPackageID);
