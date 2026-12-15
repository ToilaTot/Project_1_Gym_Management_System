#undef NDEBUG
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "exercises.h"
#include "globals.h"
#include "menus.h"

using namespace std;

template <class F>
static string Capture(F f) {
    ostringstream out;
    streambuf* old = cout.rdbuf(out.rdbuf());
    f();
    cout.rdbuf(old);
    return out.str();
}

// Vét cạn mọi tập con để đối chiếu với knapsack (chỉ dùng khi n nhỏ).
static int BruteForce(int sMinutes, double weight) {
    int n = (int)exercises.size(), cap = sMinutes, best = 0;
    for (int mask = 0; mask < (1 << n); mask++) {
        int minutes = 0, cal = 0;
        for (int i = 0; i < n; i++)
            if (mask >> i & 1) {
                minutes += (int)lround(exercises[i].hours * 60);
                cal += Calories(exercises[i], weight);
            }
        if (minutes <= cap) best = max(best, cal);
    }
    return best;
}

// Kiểm tra kết quả tự nhất quán: các bài chọn vừa thời lượng và cộng đúng tổng calo.
static void CheckConsistent(const Recommendation& r, int sMinutes, double weight) {
    int minutes = 0, cal = 0, prev = -1;
    for (int i : r.chosen) {
        assert(i > prev && i < (int)exercises.size());   // tăng dần, không lặp bài
        prev = i;
        minutes += (int)lround(exercises[i].hours * 60);
        cal += Calories(exercises[i], weight);
    }
    assert(minutes == r.totalMinutes && minutes <= sMinutes);
    assert(cal == r.totalCalories);
}

int main() {
    // ---- Add / Find / Update / Remove ----
    exercises.clear();
    assert(AddExercise("Chay bo", 9.8, 1.0));
    assert(AddExercise("Dap xe", 7.5, 0.5));
    assert(FindExercise("Chay bo") == 0 && FindExercise("Dap xe") == 1);
    assert(FindExercise("Boi") == -1);
    assert(!AddExercise("Chay bo", 5, 1));               // trùng tên
    assert(!AddExercise("Boi", 0, 1));                   // MET <= 0
    assert(!AddExercise("Boi", -3, 1));
    assert(!AddExercise("Boi", 8, 0));                   // hours <= 0
    assert(!AddExercise("Boi", 8, -0.5));
    assert(!AddExercise("Boi", 8, 0.005));               // 0.3 phút, làm tròn thành 0 phút
    assert(!AddExercise("Boi", NAN, 1));
    assert(!AddExercise("Boi", 8, INFINITY));
    assert(!AddExercise("Boi", 31, 1));                  // MET vượt giới hạn
    assert(!AddExercise("Boi", 8, 25));                  // dài hơn một ngày
    assert(!AddExercise("", 8, 1));                      // tên rỗng
    assert(!AddExercise("Boi|loi", 8, 1));               // ký tự phân cách của file
    assert(!AddExercise("Boi\n", 8, 1));
    assert(exercises.size() == 2);

    assert(UpdateExercise("Dap xe", 8.0, 0.75));
    assert(exercises[1].MET == 8.0 && exercises[1].hours == 0.75);
    assert(!UpdateExercise("Dap xe", 0, 1));             // giá trị sai: không đổi gì
    assert(!UpdateExercise("Dap xe", 8, -1));
    assert(exercises[1].MET == 8.0 && exercises[1].hours == 0.75);
    assert(!UpdateExercise("Boi", 8, 1));                // không có bài

    assert(AddExercise("Yoga", 2.5, 1));
    assert(RemoveExercise("Chay bo"));
    assert(!RemoveExercise("Chay bo"));
    assert(exercises.size() == 2 && exercises[0].name == "Dap xe" && exercises[1].name == "Yoga");

    // ---- Calories: round(MET × weight × hours) ----
    assert(Calories({"x", 7.5, 0.5}, 70) == 263);        // 262.5 làm tròn lên
    assert(Calories({"x", 9.8, 1.0}, 70) == 686);
    assert(Calories({"x", 3.3, 0.5}, 60) == 99);

    // ---- Bộ 1 (60 kg): A 30 phút 240, B 30 phút 180, C 45 phút 450 ----
    exercises = {{"A", 8, 0.5}, {"B", 6, 0.5}, {"C", 10, 0.75}};
    Recommendation r = SolveRecommendation(60, 60);          // 60 phút: A+B = 420 < C = 450
    assert(r.totalCalories == 450 && r.chosen == vector<int>({2}) && r.totalMinutes == 45);
    r = SolveRecommendation(75, 60);                         // 75 phút: A+C = 690
    assert(r.totalCalories == 690 && r.chosen == vector<int>({0, 2}) && r.totalMinutes == 75);
    r = SolveRecommendation(90, 60);                          // 90 phút: vẫn A+C (A+B+C = 105 phút)
    assert(r.totalCalories == 690 && r.chosen == vector<int>({0, 2}));
    r = SolveRecommendation(120, 60);                          // 120 phút: cả ba
    assert(r.totalCalories == 870 && r.chosen == vector<int>({0, 1, 2}) && r.totalMinutes == 105);
    r = SolveRecommendation(15, 60);                         // 15 phút: không bài nào vừa
    assert(r.totalCalories == 0 && r.chosen.empty() && r.totalMinutes == 0);

    // ---- Bộ 2: tham lam theo calo/phút sẽ sai ----
    // X 35 phút 350 (10/phút), Y và Z 30 phút 270 (9/phút). Tham lam lấy X = 350; tối ưu Y+Z = 540.
    exercises = {{"X", 10, 35.0 / 60}, {"Y", 9, 0.5}, {"Z", 9, 0.5}};
    r = SolveRecommendation(60, 60);
    assert(r.totalCalories == 540 && r.chosen == vector<int>({1, 2}));

    // ---- Bộ 3 (70 kg): Chạy 60' 686, Đạp xe 30' 263, Yoga 60' 175, Bơi 45' 420; S = 120 phút ----
    exercises = {{"Chay", 9.8, 1}, {"Dap xe", 7.5, 0.5}, {"Yoga", 2.5, 1}, {"Boi", 8, 0.75}};
    r = SolveRecommendation(120, 70);                          // Chạy + Bơi = 105', 1106 kcal
    assert(r.totalCalories == 1106 && r.chosen == vector<int>({0, 3}) && r.totalMinutes == 105);

    // ---- Hòa: hai bài giống nhau, chỉ vừa một bài ----
    exercises = {{"P", 5, 0.5}, {"Q", 5, 0.5}};
    r = SolveRecommendation(40, 40);
    assert(r.totalCalories == 100 && r.chosen.size() == 1);

    // ---- S và cân nặng không hợp lệ ----
    assert(SolveRecommendation(0, 60).totalCalories == -1);          // 0 phút
    assert(SolveRecommendation(1440, 60).totalCalories >= 0);        // đúng 1440 phút hợp lệ
    assert(SolveRecommendation(1, 60).totalCalories >= 0);
    assert(SolveRecommendation(-1, 60).totalCalories == -1);
    assert(SolveRecommendation(1441, 60).totalCalories == -1);
    assert(SolveRecommendation(60, 0).totalCalories == -1);
    assert(SolveRecommendation(60, -70).totalCalories == -1);
    assert(SolveRecommendation(60, 300.01).totalCalories == -1);  // quá 300 kg
    assert(SolveRecommendation(60, 500).totalCalories == -1);
    assert(SolveRecommendation(60, 300).totalCalories >= 0);      // đúng 300 kg vẫn hợp lệ

    // Không có bài nào
    exercises.clear();
    r = SolveRecommendation(60, 60);
    assert(r.totalCalories == 0 && r.chosen.empty());

    // ---- Đối chiếu với vét cạn trên 300 bộ ngẫu nhiên ----
    mt19937 rng(12345);
    for (int test = 0; test < 300; test++) {
        exercises.clear();
        int n = rng() % 11;
        for (int i = 0; i < n; i++) {
            double MET = 1 + (rng() % 200) / 10.0;             // 1.0 .. 20.9
            double hours = (5 + rng() % 116) / 60.0;           // 5 .. 120 phút
            assert(AddExercise("bai" + to_string(i), MET, hours));
        }
        int S = 1 + rng() % 240;                               // 1 .. 240 phút
        double weight = 40 + rng() % 80;
        r = SolveRecommendation(S, weight);
        assert(r.totalCalories == BruteForce(S, weight));
        CheckConsistent(r, S, weight);
    }

    // ---- Phần in ----
    exercises = {{"A", 8, 0.5}, {"B", 6, 0.5}, {"C", 10, 0.75}};
    int total = -2;
    string out = Capture([&] { total = RecommendExercises(75, 60); });
    assert(total == 690);
    assert(out.find("A |") != string::npos && out.find("C |") != string::npos);
    assert(out.find("B |") == string::npos);
    assert(out.find("690 kcal") != string::npos && out.find("75 phút") != string::npos);
    out = Capture([&] { total = RecommendExercises(15, 60); });
    assert(total == 0 && out.find("Không có bài") != string::npos);
    out = Capture([&] { total = RecommendExercises(60, 0); });
    assert(total == -1 && out.find("không hợp lệ") != string::npos);
    out = Capture([] { ListExercises(); });
    assert(out.find("3 bài") != string::npos && out.find("45 phút") != string::npos);
    exercises.clear();
    out = Capture([] { ListExercises(); });
    assert(out.find("Chưa có bài") != string::npos);

    cout << "test_exercises: tat ca deu dat\n";
    return 0;
}
