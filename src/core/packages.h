#pragma once
#include <string>
#include <unordered_map>

#include "auth.h"

// Nhóm 11: quản lý gói tập (chỉ admin). Danh sách để hiển thị lấy bằng GetGymPackages (renewal.h).

const int MAX_PACKAGE_DAYS = 3650;               // 10 năm
const int MAX_PACKAGE_PRICE = 1000000000;        // đồng

// Thêm gói. INVALID_ID, DUPLICATE_ID, INVALID_NAME, INVALID_VALUES (durationDays ngoài
// 1..MAX_PACKAGE_DAYS hoặc price ngoài 0..MAX_PACKAGE_PRICE).
AdminError AddPackage(const std::string& actorID, const std::string& ID, const std::string& name,
                      int durationDays, int price);

// Sửa tên, thời hạn, giá; mã gói không đổi. Không ảnh hưởng hạn thẻ và doanh thu đã ghi.
// PACKAGE_IN_REQUEST: đổi thời hạn hoặc giá khi gói còn yêu cầu gia hạn chờ duyệt (khách đã xin theo
// thời hạn và giá cũ); báo bằng PackageChangeBlockedText. Chỉ đổi tên thì vẫn được.
AdminError UpdatePackage(const std::string& actorID, const std::string& ID, const std::string& name,
                         int durationDays, int price);

// Xóa gói. PACKAGE_IN_REQUEST: còn yêu cầu gia hạn chờ duyệt chọn gói này.
// PACKAGE_IN_USE: có hội viên còn hạn mà lần mua gần nhất là gói này.
AdminError RemovePackage(const std::string& actorID, const std::string& ID);

// Số yêu cầu gia hạn chờ duyệt đang chọn gói này.
int CountPendingRequests(const std::string& ID);

// "Gói đang có N yêu cầu gia hạn chờ duyệt. Hãy đóng hàng đợi, ..."
std::string PackageChangeBlockedText(const std::string& ID);

// Đóng (false) hoặc mở (true) hàng đợi gia hạn. Trạng thái lưu trong settings.txt khi SaveAll.
AdminError SetRenewQueueOpen(const std::string& actorID, bool open);

// Gói mỗi hội viên đang dùng = gói của lần mua gần nhất: customerID -> mã gói.
// Khách không có lịch sử mua (dữ liệu cũ) thì không có trong kết quả.
std::unordered_map<std::string, std::string> CurrentPackageIDs();
