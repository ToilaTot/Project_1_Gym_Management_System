#undef NDEBUG
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "exercises.h"
#include "globals.h"
#include "menus.h"
#include "test_helpers.h"

using namespace std;

// Gọi với quyền admin (phân quyền được kiểm tra trong test_admin).
static bool Add(const string& name, double MET, double hours) {
    return AddExercise("admin", name, MET, hours) == AdminError::OK;
}
static bool Update(const string& name, double MET, double hours) {
    return UpdateExercise("admin", name, name, MET, hours) == AdminError::OK;
}
static bool Remove(const string& name) { return RemoveExercise("admin", name) == AdminError::OK; }

template <class F>
static string Capture(F f) {
    ostringstream out;
    streambuf* old = cout.rdbuf(out.rdbuf());
    f();
    cout.rdbuf(old);
    return out.str();
}

// Vét cạn mọi tập con: calo lớn nhất và số tập con đạt mức đó (chỉ dùng khi n nhỏ).
static pair<int, int> BruteForce(int T, double kg) {
    int n = (int)exercises.size(), best = 0, count = 0;
    for (int mask = 0; mask < (1 << n); mask++) {
        int minutes = 0, cal = 0;
        for (int i = 0; i < n; i++)
            if (mask >> i & 1) {
                minutes += (int)round(exercises[i].hours * 60);
                cal += (int)round(exercises[i].MET * exercises[i].hours * kg);
            }
        if (minutes > T) continue;
        if (cal > best) { best = cal; count = 0; }
        if (cal == best) count++;
    }
    return {best, count};
}

static KetQuaGoiY Solve(int T, double kg) {
    KetQuaGoiY r;
    assert(GoiYBaiTap(kg, T, r) == LoiGoiY::OK);
    return r;
}

static vector<string> Names(const ToHopBaiTap& toHop) {
    vector<string> names;
    for (const BaiTrongToHop& b : toHop.cacBai) names.push_back(b.ten);
    return names;
}

// Mỗi tổ hợp vừa thời lượng, cộng đúng tổng, đạt calo lớn nhất, và không tổ hợp nào lặp lại.
static void CheckConsistent(const KetQuaGoiY& r, int T) {
    set<vector<string>> seen;
    for (const ToHopBaiTap& toHop : r.cacToHop) {
        int minutes = 0, cal = 0;
        for (const BaiTrongToHop& b : toHop.cacBai) { minutes += b.phut; cal += b.calo; }
        assert(minutes == toHop.tongPhut && minutes <= T);
        assert(cal == toHop.tongCalo && cal == r.caloLonNhat);
        assert(seen.insert(Names(toHop)).second);
    }
}

int main() {
    AddTestAdmin();

    // ---- Add / Find / Update / Remove ----
    exercises.clear();
    assert(Add("Chay bo", 9.8, 1.0));
    assert(Add("Dap xe", 7.5, 0.5));
    assert(FindExercise("Chay bo") == 0 && FindExercise("Dap xe") == 1);
    assert(FindExercise("Boi") == -1);
    assert(!Add("Chay bo", 5, 1));               // trùng tên
    assert(!Add("Boi", 0, 1));                   // MET <= 0
    assert(!Add("Boi", -3, 1));
    assert(!Add("Boi", 8, 0));                   // hours <= 0
    assert(!Add("Boi", 8, -0.5));
    assert(!Add("Boi", 8, 0.005));               // 0.3 phút, làm tròn thành 0 phút
    assert(!Add("Boi", NAN, 1));
    assert(!Add("Boi", 8, INFINITY));
    assert(!Add("Boi", 31, 1));                  // MET vượt giới hạn
    assert(!Add("Boi", 8, 25));                  // dài hơn một ngày
    assert(!Add("", 8, 1));                      // tên rỗng
    assert(!Add("Boi|loi", 8, 1));               // ký tự phân cách của file
    assert(!Add("Boi\n", 8, 1));
    assert(exercises.size() == 2);

    assert(Update("Dap xe", 8.0, 0.75));
    assert(exercises[1].MET == 8.0 && exercises[1].hours == 0.75);
    assert(!Update("Dap xe", 0, 1));             // giá trị sai: không đổi gì
    assert(!Update("Dap xe", 8, -1));
    assert(exercises[1].MET == 8.0 && exercises[1].hours == 0.75);
    assert(!Update("Boi", 8, 1));                // không có bài

    assert(Add("Yoga", 2.5, 1));
    assert(Remove("Chay bo"));
    assert(!Remove("Chay bo"));
    assert(exercises.size() == 2 && exercises[0].name == "Dap xe" && exercises[1].name == "Yoga");

    // ---- Calories: round(MET × weight × hours) ----
    assert(Calories({"x", 7.5, 0.5}, 70) == 263);        // 262.5 làm tròn lên
    assert(Calories({"x", 9.8, 1.0}, 70) == 686);
    assert(Calories({"x", 3.3, 0.5}, 60) == 99);

    // ---- Bộ 1 (60 kg): A 30 phút 240, B 30 phút 180, C 45 phút 450 ----
    exercises = {{"A", 8, 0.5}, {"B", 6, 0.5}, {"C", 10, 0.75}};
    KetQuaGoiY r = Solve(60, 60);                            // A+B = 420 < C = 450
    assert(r.caloLonNhat == 450 && r.cacToHop.size() == 1);
    assert(Names(r.cacToHop[0]) == vector<string>({"C"}) && r.cacToHop[0].tongPhut == 45);
    r = Solve(75, 60);                                       // A+C = 690
    assert(r.caloLonNhat == 690 && Names(r.cacToHop[0]) == vector<string>({"A", "C"}));
    r = Solve(120, 60);                                      // cả ba
    assert(r.caloLonNhat == 870 && r.cacToHop[0].tongPhut == 105);
    assert(Names(r.cacToHop[0]) == vector<string>({"A", "B", "C"}));

    // ---- Tham lam theo calo/phút sẽ sai: X 350, tối ưu Y+Z = 540 ----
    exercises = {{"X", 10, 35.0 / 60}, {"Y", 9, 0.5}, {"Z", 9, 0.5}};
    r = Solve(60, 60);
    assert(r.caloLonNhat == 540 && r.cacToHop.size() == 1);
    assert(Names(r.cacToHop[0]) == vector<string>({"Y", "Z"}));

    // ---- (a) Hai tổ hợp cùng tối ưu: Kettlebell + Running, Burpee + Running ----
    exercises = {{"Kettlebell", 9.8, 0.25}, {"Burpee", 9.8, 0.25}, {"Running", 9.8, 0.5}};
    r = Solve(45, 60);
    assert(r.caloLonNhat == 441 && r.cacToHop.size() == 2);
    assert(Names(r.cacToHop[0]) == vector<string>({"Kettlebell", "Running"}));
    assert(Names(r.cacToHop[1]) == vector<string>({"Burpee", "Running"}));
    for (const ToHopBaiTap& toHop : r.cacToHop) {
        assert(toHop.tongPhut == 45 && toHop.tongCalo == 441);
        assert(toHop.cacBai[0].phut == 15 && toHop.cacBai[0].calo == 147);
        assert(toHop.cacBai[1].phut == 30 && toHop.cacBai[1].calo == 294);
    }
    CheckConsistent(r, 45);

    // ---- (b) 12 bài giống hệt nhau, vừa 3 bài: C(12,3) = 220 tổ hợp, dừng ở đúng 10 ----
    exercises.clear();
    for (int i = 0; i < 12; i++) assert(Add("giong" + to_string(i), 8, 0.25));
    r = Solve(45, 60);
    assert(r.caloLonNhat == 360 && r.cacToHop.size() == 10);
    CheckConsistent(r, 45);

    // ---- (c) Gọi liên tiếp với T khác nhau: không lẫn kết quả cũ, kể cả cùng biến kết quả ----
    assert(GoiYBaiTap(60, 180, r) == LoiGoiY::OK);           // vừa cả 12 bài: 1 tổ hợp
    assert(r.caloLonNhat == 1440 && r.cacToHop.size() == 1 && r.cacToHop[0].cacBai.size() == 12);
    exercises = {{"Kettlebell", 9.8, 0.25}, {"Burpee", 9.8, 0.25}, {"Running", 9.8, 0.5}};
    assert(GoiYBaiTap(60, 45, r) == LoiGoiY::OK);
    assert(r.caloLonNhat == 441 && r.cacToHop.size() == 2);
    assert(GoiYBaiTap(60, 60, r) == LoiGoiY::OK);
    assert(r.caloLonNhat == 588 && r.cacToHop.size() == 1);

    // ---- (d) Không bài nào vừa thời gian, và không có bài nào ----
    assert(GoiYBaiTap(60, 10, r) == LoiGoiY::OK);
    assert(r.caloLonNhat == 0 && r.cacToHop.empty());
    exercises.clear();
    assert(GoiYBaiTap(60, 60, r) == LoiGoiY::OK);
    assert(r.caloLonNhat == 0 && r.cacToHop.empty());

    // ---- Bài làm tròn ra 0 kcal không được vào tổ hợp nào ----
    // 30 kg: Running 30' 147 kcal; "Tho sau" 1' round(0.255) = 0 kcal, vẫn vừa trong 31 phút.
    exercises = {{"Running", 9.8, 0.5}, {"Tho sau", 0.5, 0.017}};
    r = Solve(31, 30);
    assert(r.caloLonNhat == 147 && r.cacToHop.size() == 1);
    assert(Names(r.cacToHop[0]) == vector<string>({"Running"}) && r.cacToHop[0].tongPhut == 30);
    // Nhiều bài 0 kcal, nằm trước và xen giữa: vẫn đúng 2 tổ hợp của ví dụ (a) ở 30 kg.
    exercises = {{"Tho sau", 0.5, 0.017}, {"Kettlebell", 9.8, 0.25}, {"Ngoi thien", 0.5, 0.017},
                 {"Burpee", 9.8, 0.25}, {"Running", 9.8, 0.5}};
    r = Solve(60, 30);
    assert(r.caloLonNhat == 295 && r.cacToHop.size() == 1);
    assert(Names(r.cacToHop[0]) == vector<string>({"Kettlebell", "Burpee", "Running"}));
    r = Solve(47, 30);
    assert(r.caloLonNhat == 221 && r.cacToHop.size() == 2);
    assert(Names(r.cacToHop[0]) == vector<string>({"Kettlebell", "Running"}));
    assert(Names(r.cacToHop[1]) == vector<string>({"Burpee", "Running"}));
    // Chỉ có bài 0 kcal: calo lớn nhất là 0, không có tổ hợp.
    exercises = {{"Tho sau", 0.5, 0.017}};
    r = Solve(31, 30);
    assert(r.caloLonNhat == 0 && r.cacToHop.empty());

    // ---- T và cân nặng không hợp lệ ----
    exercises = {{"A", 8, 0.5}};
    assert(GoiYBaiTap(60, 0, r) == LoiGoiY::THOI_GIAN_SAI);
    assert(GoiYBaiTap(60, -1, r) == LoiGoiY::THOI_GIAN_SAI);
    assert(GoiYBaiTap(60, 1441, r) == LoiGoiY::THOI_GIAN_SAI);
    assert(GoiYBaiTap(0, 60, r) == LoiGoiY::CAN_NANG_SAI);
    assert(GoiYBaiTap(-70, 60, r) == LoiGoiY::CAN_NANG_SAI);
    assert(GoiYBaiTap(300.01, 60, r) == LoiGoiY::CAN_NANG_SAI);
    assert(GoiYBaiTap(NAN, 60, r) == LoiGoiY::CAN_NANG_SAI);
    assert(GoiYBaiTap(300, 1440, r) == LoiGoiY::OK);
    assert(GoiYBaiTap(60, 1, r) == LoiGoiY::OK);

    // ---- Giới hạn 100 bài ----
    exercises.clear();
    for (int i = 0; i < 100; i++) assert(Add("bai" + to_string(i), 5, 0.5));
    assert(!Add("bai thu 101", 5, 0.5) && exercises.size() == 100);
    assert(GoiYBaiTap(60, 1440, r) == LoiGoiY::OK);
    exercises.push_back({"bai thu 101", 5, 0.5});            // vượt giới hạn không qua AddExercise
    assert(GoiYBaiTap(60, 60, r) == LoiGoiY::QUA_NHIEU_BAI && r.cacToHop.empty());

    // ---- Đối chiếu với vét cạn trên 300 bộ ngẫu nhiên: calo lớn nhất và số tổ hợp (chặn ở 10) ----
    mt19937 rng(12345);
    for (int test = 0; test < 300; test++) {
        exercises.clear();
        int n = rng() % 11;
        for (int i = 0; i < n; i++) {
            double MET = 1 + (rng() % 200) / 10.0;             // 1.0 .. 20.9
            double hours = (5 + rng() % 116) / 60.0;           // 5 .. 120 phút
            assert(Add("bai" + to_string(i), MET, hours));
        }
        int T = 1 + rng() % 240;                               // 1 .. 240 phút
        double kg = 40 + rng() % 80;
        r = Solve(T, kg);
        pair<int, int> expected = BruteForce(T, kg);
        assert(r.caloLonNhat == expected.first);
        assert((int)r.cacToHop.size() == (expected.first == 0 ? 0 : min(expected.second, 10)));
        CheckConsistent(r, T);
    }

    // ---- Phần in ----
    exercises = {{"A", 8, 0.5}, {"B", 6, 0.5}, {"C", 10, 0.75}};
    string out;
    out = Capture([] { ListExercises(); });
    assert(out.find("3 bài") != string::npos && out.find("45 phút") != string::npos);
    exercises.clear();
    out = Capture([] { ListExercises(); });
    assert(out.find("Chưa có bài") != string::npos);

    cout << "test_exercises: tat ca deu dat\n";
    return 0;
}
