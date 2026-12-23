#include "exercises.h"

#include <algorithm>
#include <cmath>

#include "customers.h"
#include "globals.h"

using namespace std;


// MET và hours hợp lệ: hữu hạn, > 0, trong giới hạn, và thời lượng làm tròn được ít nhất 1 phút
// (bài 0 phút sẽ được knapsack chọn "miễn phí", vô nghĩa).
static bool ValidValues(double MET, double hours) {
    if (!isfinite(MET) || !isfinite(hours)) return false;
    if (MET <= 0 || MET > MAX_MET) return false;
    if (hours <= 0 || hours > MAX_SESSION_HOURS) return false;
    return lround(hours * 60) >= 1;
}

int FindExercise(const string& name) {
    for (size_t i = 0; i < exercises.size(); i++)
        if (exercises[i].name == name) return (int)i;
    return -1;
}

bool IsValidExercise(const string& name, double MET, double hours) {
    return !name.empty() && !HasForbiddenChar(name) && ValidValues(MET, hours);
}

AdminError AddExercise(const string& actorID, const string& name, double MET, double hours) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    if (name.empty() || HasForbiddenChar(name)) return AdminError::INVALID_NAME;
    if (FindExercise(name) != -1) return AdminError::DUPLICATE_NAME;
    if ((int)exercises.size() >= MAX_EXERCISES) return AdminError::LIMIT_REACHED;
    if (!ValidValues(MET, hours)) return AdminError::INVALID_VALUES;
    exercises.push_back({name, MET, hours});
    return AdminError::OK;
}

AdminError UpdateExercise(const string& actorID, const string& name, const string& newName,
                          double MET, double hours) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    int i = FindExercise(name);
    if (i == -1) return AdminError::NOT_FOUND;
    if (newName.empty() || HasForbiddenChar(newName)) return AdminError::INVALID_NAME;
    if (newName != name && FindExercise(newName) != -1) return AdminError::DUPLICATE_NAME;
    if (!ValidValues(MET, hours)) return AdminError::INVALID_VALUES;
    exercises[i] = {newName, MET, hours};
    return AdminError::OK;
}

AdminError RemoveExercise(const string& actorID, const string& name) {
    if (!IsAdmin(actorID)) return AdminError::NO_PERMISSION;
    int i = FindExercise(name);
    if (i == -1) return AdminError::NOT_FOUND;
    exercises.erase(exercises.begin() + i);              // giữ thứ tự các bài còn lại
    return AdminError::OK;
}

int Calories(const Exercise& e, double weight) {
    return (int)lround(e.MET * weight * e.hours);
}

namespace {

int dp[101][1441];
int calo[101];
int tg[101];

vector<int> toHopHienTai;
vector<vector<int>> toHopCacBaiTapTimDuoc;
const int GIOI_HAN = 10;

static_assert(MAX_EXERCISES < 101 && MAX_SESSION_MINUTES < 1441, "dp[101][1441] phải đủ chỗ");

// dp[i][t] = max(dp[i-1][t], dp[i-1][t - tg[i]] + calo[i]); dp[0][t] = 0
void TimLuongCaloNhieuNhat(int n, int T, double kg){
    for (int i = 1; i <= n; i++){
        calo[i] = round(exercises[i-1].MET * exercises[i-1].hours * kg);
        tg[i]   = round(exercises[i-1].hours * 60);
    }
    for (int i = 1; i <= n; i++){
        for (int t = 0; t <= T; t++){
            dp[i][t] = dp[i-1][t];
            if (t >= tg[i]) dp[i][t] = max(dp[i][t], dp[i-1][t - tg[i]] + calo[i]);
        }
    }
}

void TimCacToHopBaiTap(int i, int t){
    if (toHopCacBaiTapTimDuoc.size() >= GIOI_HAN) return;
    if (i == 0){
        toHopCacBaiTapTimDuoc.push_back(vector<int>(toHopHienTai.rbegin(), toHopHienTai.rend()));
        return;
    }
    if (dp[i][t] == dp[i-1][t]) TimCacToHopBaiTap(i-1, t);                 // Nhánh 1: không chọn bài i
    // Nhánh 2: chọn bài i. Cần calo[i] > 0: với bài 0 kcal đẳng thức dp luôn có thể đúng,
    // sẽ sinh tổ hợp thừa chỉ khác ở bài đó.
    if (calo[i] > 0 && t >= tg[i] && dp[i][t] == dp[i-1][t-tg[i]] + calo[i]){
        toHopHienTai.push_back(i);
        TimCacToHopBaiTap(i-1, t - tg[i]);
        toHopHienTai.pop_back();
    }
}

}  // namespace

LoiGoiY GoiYBaiTap(double kg, int T, KetQuaGoiY& ketQua) {
    ketQua = KetQuaGoiY();
    if (!isfinite(kg) || kg <= 0 || kg > MAX_WEIGHT_KG) return LoiGoiY::CAN_NANG_SAI;
    if (T < 1 || T > MAX_SESSION_MINUTES) return LoiGoiY::THOI_GIAN_SAI;
    if ((int)exercises.size() > MAX_EXERCISES) return LoiGoiY::QUA_NHIEU_BAI;

    toHopHienTai.clear();
    toHopCacBaiTapTimDuoc.clear();
    int n = (int)exercises.size();
    TimLuongCaloNhieuNhat(n, T, kg);
    if (dp[n][T] == 0) return LoiGoiY::OK;
    TimCacToHopBaiTap(n, T);

    ketQua.caloLonNhat = dp[n][T];
    for (const vector<int>& chiSo : toHopCacBaiTapTimDuoc) {
        ToHopBaiTap toHop;
        for (int i : chiSo) {
            toHop.cacBai.push_back({exercises[i-1].name, tg[i], calo[i]});
            toHop.tongPhut += tg[i];
            toHop.tongCalo += calo[i];
        }
        ketQua.cacToHop.push_back(toHop);
    }
    return LoiGoiY::OK;
}
