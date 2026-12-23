#pragma once
#include <string>
#include <utility>
#include <vector>

#include "models.h"

// Nhóm 7: thẻ hết hạn và gia hạn (phần xử lý, không in, không đọc bàn phím).
// Phần in (ListExpiringSoon, PrintSoon, ListGymPackages, ReviewNextRequest) nằm trong console/menus.

// Hạn mới = max(hạn cũ, hôm nay) + durationDays; ghi expiryDate, đẩy phần tử mới vào heap và ghi
// một Transaction (mọi lần mua gói đều đi qua hàm này).
// Khách hoặc gói không tồn tại: trả false, không đổi gì.
bool RenewPackage(const std::string& customerID, const std::string& gymPackageID);

// Thẻ "sắp hết hạn": còn từ 0 đến EXPIRING_SOON_DAYS ngày.
const int EXPIRING_SOON_DAYS = 7;

// Hạn mới dự kiến (d_m_y) nếu gia hạn gói này cho khách này hôm nay, không đổi gì.
// Cùng công thức với RenewPackage. Khách hoặc gói không tồn tại: trả "".
std::string PreviewRenewal(const std::string& customerID, const std::string& gymPackageID);

// Các gói tập sắp theo durationDays tăng dần (bằng nhau thì theo ID), để chọn trong danh sách.
std::vector<GymPackage> GetGymPackages();

// Phần tính của ListExpiringSoon: lấy từ heap các phần tử có expiryDays <= T + 7,
// bỏ phần tử cũ (khách đã xóa, đã gia hạn, hoặc bản trùng) và thẻ đã hết hạn (< T),
// đẩy lại các phần tử hợp lệ. Trả (customerID, số ngày còn lại), sắp theo ngày còn lại tăng dần.
std::vector<std::pair<std::string, int>> CollectExpiringSoon();

// Hội viên gửi yêu cầu gia hạn. Chặn (trả false) nếu khách hoặc gói không tồn tại,
// hoặc khách đã có yêu cầu đang chờ. Đúng thì đẩy vào cả renewRequests và renewQueue.
bool SendRenewRequest(const std::string& customerID, const std::string& gymPackageID);

// Xem yêu cầu đầu hàng đợi, không lấy ra. EMPTY: hàng đợi rỗng (không gán tham số);
// CUSTOMER_DELETED: khách đã bị xóa; OK: hợp lệ.
RequestStatus PeekNextRequest(std::string& customerID, std::string& gymPackageID);

// Lấy yêu cầu đầu ra khỏi queue và map trong cả hai trường hợp.
// Chỉ khi approve = true và khách còn tồn tại mới gọi RenewPackage. Trả true khi đã gia hạn.
bool ProcessNextRequest(bool approve);
