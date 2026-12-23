#pragma once
#include <string>
#include <vector>

#include "auth.h"
#include "models.h"

// Nhóm 8: bài tập (phần xử lý, không in). ListExercises và phần in kết quả
// gợi ý nằm trong console/menus.

// Giới hạn một lần gợi ý: 1..1440 phút (một ngày), để bảng dp có kích thước hợp lý.
const int MAX_SESSION_MINUTES = 1440;

// Số bài tập tối đa: bảng dp của GoiYBaiTap là mảng tĩnh dp[101][1441].
const int MAX_EXERCISES = 100;

// MET và cân nặng tối đa, để dữ liệu nhập vô lý không làm tràn int khi tính calo.
// MET lớn nhất trong Compendium of Physical Activities khoảng 23.
const double MAX_MET = 30.0;
const double MAX_WEIGHT_KG = 300.0;

// Thời lượng tối đa (giờ) của một bài tập.
const double MAX_SESSION_HOURS = 24.0;

// Chỉ số trong exercises, -1 nếu không có (so tên chính xác).
int FindExercise(const std::string& name);

// Tên, MET, hours dùng được cho một bài tập: tên không rỗng và không chứa ký tự cấm; MET trong
// (0, MAX_MET]; hours trong (0, MAX_SESSION_HOURS] và làm tròn được ít nhất 1 phút.
// LoadExercises dùng để kiểm tra dữ liệu trong file.
bool IsValidExercise(const std::string& name, double MET, double hours);

// Ba hàm dưới chỉ admin gọi được (actorID là người đang thao tác).
// Thêm: INVALID_NAME, DUPLICATE_NAME, LIMIT_REACHED (đã đủ MAX_EXERCISES bài), INVALID_VALUES.
AdminError AddExercise(const std::string& actorID, const std::string& name, double MET, double hours);

// Sửa tên, MET, hours của bài tên name (newName = name thì giữ tên). NOT_FOUND nếu không có bài.
AdminError UpdateExercise(const std::string& actorID, const std::string& name,
                          const std::string& newName, double MET, double hours);

// Xóa theo tên. NOT_FOUND nếu không có.
AdminError RemoveExercise(const std::string& actorID, const std::string& name);

// round(MET × weight × hours).
int Calories(const Exercise& e, double weight);

// Một bài trong một tổ hợp gợi ý.
struct BaiTrongToHop {
    std::string ten;
    int phut;
    int calo;
};

// Một tổ hợp tối ưu: các bài theo thứ tự trong exercises.
struct ToHopBaiTap {
    std::vector<BaiTrongToHop> cacBai;
    int tongPhut = 0;
    int tongCalo = 0;
};

// Lượng calo lớn nhất và các tổ hợp cùng đạt lượng đó (tối đa 10 tổ hợp).
struct KetQuaGoiY {
    int caloLonNhat = 0;
    std::vector<ToHopBaiTap> cacToHop;
};

enum class LoiGoiY { OK, CAN_NANG_SAI, THOI_GIAN_SAI, QUA_NHIEU_BAI };

// Knapsack 0/1 trên exercises, truy vết nhiều tổ hợp tối ưu. Không in gì.
// kg phải trong (0, MAX_WEIGHT_KG], T trong [1, MAX_SESSION_MINUTES], tối đa MAX_EXERCISES bài.
// Trả OK và ghi kết quả vào ketQua (không bài nào vừa thì 0 tổ hợp); trả mã lỗi thì ketQua rỗng.
LoiGoiY GoiYBaiTap(double kg, int T, KetQuaGoiY& ketQua);
