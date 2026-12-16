#pragma once
#include <string>
#include <vector>

#include "models.h"

// Nhóm 8: bài tập (phần xử lý, không in). ListExercises và phần in của
// RecommendExercises nằm trong console/menus.

// Giới hạn một lần gợi ý: 1..1440 phút (một ngày), để bảng dp có kích thước hợp lý.
const int MAX_SESSION_MINUTES = 1440;

// MET và cân nặng tối đa, để dữ liệu nhập vô lý không làm tràn int khi tính calo.
// MET lớn nhất trong Compendium of Physical Activities khoảng 23.
const double MAX_MET = 30.0;
const double MAX_WEIGHT_KG = 300.0;

// Thời lượng tối đa (giờ) của một bài tập.
const double MAX_SESSION_HOURS = 24.0;

// Chỉ số trong exercises, -1 nếu không có (so tên chính xác).
int FindExercise(const std::string& name);

// Trả false nếu tên rỗng, trùng, chứa '|' / xuống dòng, hoặc MET, hours không > 0.
bool AddExercise(const std::string& name, double MET, double hours);

// Sửa MET và hours của bài đã có. Trả false nếu không có bài hoặc MET, hours không > 0.
bool UpdateExercise(const std::string& name, double MET, double hours);

// Xóa theo tên. Trả false nếu không có.
bool RemoveExercise(const std::string& name);

// round(MET × weight × hours).
int Calories(const Exercise& e, double weight);

// Kết quả knapsack: chỉ số các bài được chọn (theo thứ tự trong exercises),
// tổng calo, tổng phút. totalCalories = -1 nếu sMinutes hoặc weight không hợp lệ.
struct Recommendation {
    std::vector<int> chosen;
    int totalCalories = 0;
    int totalMinutes = 0;
};

// Phần tính của RecommendExercises: knapsack 0/1, sức chứa sMinutes (phút, nhập thẳng),
// t_i = round(hours × 60), c_i = Calories. Bảng dp hai chiều để truy vết. O(n × sMinutes).
// sMinutes phải trong [1, MAX_SESSION_MINUTES], weight trong (0, MAX_WEIGHT_KG].
Recommendation SolveRecommendation(int sMinutes, double weight);
