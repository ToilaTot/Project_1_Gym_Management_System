#pragma once
#include <string>
#include <utility>
#include <vector>

#include "models.h"

// Nhóm 7: thẻ hết hạn và gia hạn (phần xử lý, không in, không đọc bàn phím).
// Phần in (ListExpiringSoon, PrintSoon, ListGymPackages, ReviewNextRequest) nằm trong console/menus.

// Hạn mới = max(hạn cũ, hôm nay) + durationDays; ghi expiryDate, đẩy phần tử mới vào heap và ghi
// một Transaction. Dùng cho gia hạn trực tiếp và khách mới (duyệt yêu cầu: ProcessNextRequest).
// Khách hoặc gói không tồn tại, hoặc hàng đợi đang đóng: trả false, không đổi gì.
bool RenewPackage(const std::string& customerID, const std::string& gymPackageID);

// ---- Hàng đợi đóng (renewQueueOpen = false) ----
// Admin đóng hàng đợi trước khi đổi thời hạn hoặc giá gói (SetRenewQueueOpen, packages.h). Khi đóng,
// SendRenewRequest, RenewPackage, CreateCustomer và AddCustomer đều từ chối; yêu cầu đã có trong hàng
// đợi vẫn duyệt hoặc từ chối được. Các câu thông báo dưới đây console và Qt dùng chung.
const char* const QUEUE_CLOSED_REQUEST_TEXT =
    "Phòng gym tạm ngừng nhận yêu cầu gia hạn, vui lòng thử lại sau";
const char* const QUEUE_CLOSED_RENEW_TEXT =
    "Hàng đợi đang đóng để cập nhật gói tập, tạm thời không gia hạn được.";
const char* const QUEUE_CLOSED_CUSTOMER_TEXT =
    "Hàng đợi đang đóng để cập nhật gói tập, tạm thời không thêm khách hàng mới được.";
const char* const QUEUE_CLOSED_ADMIN_TEXT =
    "Hàng đợi gia hạn đang đóng. Hội viên không gửi được yêu cầu và không gia hạn được. "
    "Nhớ mở lại sau khi cập nhật gói tập.";
const char* const QUEUE_CLOSED_STAFF_TEXT =
    "Hàng đợi gia hạn đang đóng để cập nhật gói tập. Tạm thời không gia hạn trực tiếp và không thêm "
    "khách hàng mới được; các yêu cầu đang chờ vẫn duyệt được.";

// "Hàng đợi: Đang mở (N yêu cầu chờ)" hoặc "Hàng đợi: Đã đóng (N yêu cầu chờ)".
std::string QueueStatusText();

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
// khách đã có yêu cầu đang chờ, hoặc hàng đợi đang đóng. Đúng thì đẩy vào cả renewRequests và renewQueue.
bool SendRenewRequest(const std::string& customerID, const std::string& gymPackageID);

// Xem yêu cầu đầu hàng đợi, không lấy ra. EMPTY: hàng đợi rỗng (không gán tham số);
// CUSTOMER_DELETED: khách đã bị xóa; OK: hợp lệ.
RequestStatus PeekNextRequest(std::string& customerID, std::string& gymPackageID);

// Lấy yêu cầu đầu ra khỏi queue và map trong cả hai trường hợp.
// Chỉ khi approve = true và khách còn tồn tại mới gia hạn (như RenewPackage, nhưng làm được cả khi
// hàng đợi đang đóng). Trả true khi đã gia hạn.
bool ProcessNextRequest(bool approve);
