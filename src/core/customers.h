#pragma once
#include <string>
#include <vector>

#include "models.h"

// Nhóm 5: khách hàng và nhân viên (ViewMyInfo làm ở bước sau).

// Chuỗi không được dùng làm họ tên, SĐT, mật khẩu, tên bài tập: chứa '|' (ký tự phân cách trong
// file), '\r' hoặc '\n' (làm vỡ bản ghi một dòng), hoặc đúng bằng "0" (dành cho lệnh quay lại).
bool HasForbiddenChar(const std::string& s);

// Tăng customerCounter, trả "KH" + 6 chữ số: KH000001, KH000002, ...
std::string GenerateCustomerID();

// Như AddCustomer nhưng trả customerID của khách mới; trả "" nếu không tạo được.
std::string CreateCustomer(const std::string& name, const std::string& phone,
                           const std::string& gymPackageID);

// Gói không tồn tại, hoặc name/phone chứa '|' hay xuống dòng: trả false, không tạo gì.
// Ngược lại: tạo khách (registerDate = expiryDate = today), tạo tài khoản MEMBER
// (mật khẩu = customerID), gọi RenewPackage để tính hạn, gọi AddRegistration.
bool AddCustomer(const std::string& name, const std::string& phone,
                 const std::string& gymPackageID);

// Trả con trỏ tới khách, nullptr nếu không có.
Customer* FindCustomer(const std::string& customerID);

// Sửa tên và SĐT; chuỗi rỗng thì giữ nguyên. Khách không tồn tại hoặc
// chuỗi chứa '|' / xuống dòng: trả false, không đổi gì.
bool UpdateCustomer(const std::string& customerID, const std::string& newName,
                    const std::string& newPhone);

// Ghi đè họ tên và SĐT đúng như truyền vào (Qt dùng cho hộp thoại Sửa): SĐT rỗng nghĩa là xóa SĐT.
// Khách không tồn tại, họ tên rỗng, hoặc chuỗi chứa '|' / xuống dòng / đúng bằng "0":
// trả false, không đổi gì.
bool SetCustomerInfo(const std::string& customerID, const std::string& name,
                     const std::string& phone);

// Xóa khỏi customers và accounts. Không sửa heap, prefixSum, renewRequests.
bool RemoveCustomer(const std::string& customerID);

// Tăng staffCounter, trả "NV" + 3 chữ số: NV001, NV002, ...
std::string GenerateStaffID();

// Tạo nhân viên và tài khoản STAFF (mật khẩu = staffID), trả staffID.
// Tên chứa '|' hoặc xuống dòng: trả "" và không tạo gì.
std::string AddStaff(const std::string& name);

// Mọi khách đang có trong customers (khách đã xóa không còn), sắp theo customerID tăng dần.
std::vector<Customer> GetAllCustomers();

// Số ngày còn lại của thẻ so với hôm nay: dương = còn, 0 = hết hạn hôm nay, âm = đã hết hạn.
int DaysLeft(const Customer& c);
