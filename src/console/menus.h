#pragma once
#include <string>

#include "models.h"

// Nhóm 9 và các hàm in ra màn hình (các menu sẽ thêm ở bước A8).

// In một khách trên một dòng.
void PrintCustomer(const Customer& c);

// In một khách sắp hết hạn kèm số ngày còn lại.
void PrintSoon(const Customer& c, int daysLeft);

// In các thẻ còn từ 0 đến 7 ngày (gọi CollectExpiringSoon). Trả số khách.
int ListExpiringSoon();

// In các gói tập, sắp theo số ngày tăng dần, để người dùng chọn.
void ListGymPackages();

// In toàn bộ bài tập.
void ListExercises();

// Gọi ComputeRegistered; ngày sai thì in thông báo và trả -1:
//   A trước 1_1_2000        -> "Ngày bắt đầu không hợp lệ"
//   B sau hôm nay           -> "Ngày kết thúc chỉ được tính đến ngày hôm nay"
//   (hai lỗi trên in cả hai nếu sai cả hai)
//   A sau B                 -> "Ngày nhập vào không hợp lệ"
// Đúng thì trả số khách đăng ký từ A đến B (không in, DoCountRegistered in kết quả).
int CountRegistered(const std::string& A, const std::string& B);

// Nhân viên: xem yêu cầu đầu hàng đợi, hỏi đồng ý (y/n), gọi ProcessNextRequest.
// Khách đã bị xóa thì chỉ bỏ yêu cầu, không hỏi.
void ReviewNextRequest();

// Nhóm 4: nhập mã và mật khẩu, so với accounts; đúng thì gán username và trả true.
bool Login(std::string& username);

// Hỏi mật khẩu cũ, nhập mới hai lần (không rỗng, không chứa '|'). Trả true nếu đã đổi.
bool ChangePassword(const std::string& username);

// Hội viên xem thông tin của chính mình, in thành hai phần: THÔNG TIN HỘI VIÊN và THẺ TẬP CỦA TÔI
// (ngày hết hạn, số ngày còn lại hoặc đã hết hạn bao nhiêu ngày).
void ViewMyInfo(const std::string& customerID);

// Admin: xem, thêm, sửa, xóa bài tập. Người khác: chỉ in danh sách.
void ExerciseMenu(const std::string& actorID);

// Nhập cân nặng (kg) và tổng thời gian tập (phút, 1..1440), gọi GoiYBaiTap và in tổ hợp 1.
// Có từ 2 tổ hợp thì lặp: k = in tổ hợp tiếp theo (vòng lại), 0 = ném InputCancelled.
// Dùng chung cho nhân viên và hội viên.
void SuggestExercises();

// Các chức năng riêng của admin (người khác gọi thì chỉ in báo không đủ quyền).
// Lỗi từ core in bằng AdminErrorText; xóa và khóa đều hỏi xác nhận y/n.
void AccountMenu(const std::string& actorID);    // danh sách, thêm, khóa, mở khóa, xóa, đặt lại mật khẩu
void PackageMenu(const std::string& actorID);    // danh sách, thêm, sửa, xóa gói tập
void QueueMenu(const std::string& actorID);      // trạng thái hàng đợi gia hạn, đóng hoặc mở
void ShowStatistics(const std::string& actorID); // hội viên, gói, doanh thu tổng và theo tháng

// Menu của nhân viên và admin (12 chức năng chung, admin thêm 4). Thoát (0) thì trở về MainMenu.
// Hàng đợi gia hạn đang đóng thì in thông báo ngay khi vào.
void StaffMenu(const std::string& staffID);

// 4 chức năng của hội viên; chỉ làm việc trên customerID của chính mình.
void MemberMenu(const std::string& customerID);

// Lặp: đăng nhập, rẽ nhánh theo Role, SaveAll sau mỗi phiên.
void MainMenu();

// Nhân viên: in mọi khách dạng bảng (mã, họ tên, SĐT, ngày đăng ký, ngày hết hạn, trạng thái)
// và tổng số khách. Trả số khách đã in.
int ListAllCustomers();
