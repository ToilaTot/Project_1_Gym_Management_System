#pragma once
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

// Gọi SolveRecommendation, in các bài được chọn và tổng calo.
// Trả tổng calo, -1 nếu S hoặc weight không hợp lệ.
int RecommendExercises(double S, double weight);

// Nhân viên: xem yêu cầu đầu hàng đợi, hỏi đồng ý (y/n), gọi ProcessNextRequest.
// Khách đã bị xóa thì chỉ bỏ yêu cầu, không hỏi.
void ReviewNextRequest();
