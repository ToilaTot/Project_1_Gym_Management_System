#include "exercises.h"

#include <algorithm>
#include <cmath>

#include "customers.h"
#include "globals.h"

using namespace std;

// Giới hạn để dữ liệu nhập vô lý không làm tràn int khi tính calo.
// MET lớn nhất trong Compendium of Physical Activities khoảng 23.
static const double MAX_MET = 30.0;
static const double MAX_WEIGHT_KG = 300.0;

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

bool AddExercise(const string& name, double MET, double hours) {
    if (name.empty() || HasForbiddenChar(name)) return false;
    if (FindExercise(name) != -1) return false;         // trùng tên
    if (!ValidValues(MET, hours)) return false;
    exercises.push_back({name, MET, hours});
    return true;
}

bool UpdateExercise(const string& name, double MET, double hours) {
    int i = FindExercise(name);
    if (i == -1 || !ValidValues(MET, hours)) return false;
    exercises[i].MET = MET;
    exercises[i].hours = hours;
    return true;
}

bool RemoveExercise(const string& name) {
    int i = FindExercise(name);
    if (i == -1) return false;
    exercises.erase(exercises.begin() + i);              // giữ thứ tự các bài còn lại
    return true;
}

int Calories(const Exercise& e, double weight) {
    return (int)lround(e.MET * weight * e.hours);
}

Recommendation SolveRecommendation(double S, double weight) {
    Recommendation r;
    if (!isfinite(S) || S <= 0 || S > MAX_SESSION_HOURS ||
        !isfinite(weight) || weight <= 0 || weight > MAX_WEIGHT_KG) {
        r.totalCalories = -1;
        return r;
    }

    int n = (int)exercises.size();
    int sMinutes = (int)lround(S * 60);
    vector<int> t(n), c(n);
    for (int i = 0; i < n; i++) {
        t[i] = (int)lround(exercises[i].hours * 60);
        c[i] = Calories(exercises[i], weight);
    }

    // dp[i][j] = số calo lớn nhất khi chỉ dùng i bài đầu, tổng thời lượng không quá j phút.
    vector<vector<int>> dp(n + 1, vector<int>(sMinutes + 1, 0));
    for (int i = 1; i <= n; i++) {
        int ti = t[i - 1], ci = c[i - 1];
        for (int j = 0; j <= sMinutes; j++) {
            dp[i][j] = dp[i - 1][j];                               // không tập bài i
            if (ti <= j) dp[i][j] = max(dp[i][j], dp[i - 1][j - ti] + ci);  // tập bài i
        }
    }

    // Truy vết: dp[i][j] khác dp[i-1][j] nghĩa là bắt buộc phải chọn bài i.
    // Hòa thì không chọn bài i (có phương án cùng calo không cần bài i).
    int j = sMinutes;
    for (int i = n; i >= 1; i--) {
        if (dp[i][j] != dp[i - 1][j]) {
            r.chosen.push_back(i - 1);
            r.totalMinutes += t[i - 1];
            j -= t[i - 1];
        }
    }
    reverse(r.chosen.begin(), r.chosen.end());
    r.totalCalories = dp[n][sMinutes];
    return r;
}
