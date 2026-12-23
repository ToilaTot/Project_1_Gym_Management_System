#undef NDEBUG
#include <cassert>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <string>

#include "test_helpers.h"
#include "accounts.h"
#include "auth.h"
#include "customers.h"
#include "exercises.h"
#include "globals.h"
#include "input.h"
#include "menus.h"
#include "registrations.h"
#include "renewal.h"

using namespace std;

static void Reset() {
    customers.clear(); staffs.clear(); accounts.clear(); gymPackages.clear();
    exercises.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    today = "15_12_2026";
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
    AddTestStaff("Nhan vien");                       // NV001
    AddTestAdmin();
    AddCustomer("An", "0901", "1M");             // KH000001
    AddCustomer("Binh", "0902", "1M");           // KH000002
    AddExercise("admin", "Chay bo", 7.5, 0.5);
    SendRenewRequest("KH000002", "3M");
    SendRenewRequest("KH000001", "3M");
}

// Chụp toàn bộ dữ liệu thành một chuỗi để so sánh trước/sau.
static string Snapshot() {
    ostringstream s;
    map<string, string> sorted;
    for (auto& [id, c] : customers)
        sorted[id] = c.name + "|" + c.phone + "|" + c.registerDate + "|" + c.expiryDate;
    for (auto& [id, v] : sorted) s << id << "=" << v << ";";
    map<string, string> acc;
    for (auto& [id, a] : accounts) acc[id] = a.password + (a.role == Role::STAFF ? "S" : "M");
    for (auto& [id, v] : acc) s << id << "=" << v << ";";
    for (int v : prefixSum) s << v << ",";
    s << "|";
    for (auto& e : exercises) s << e.name << e.MET << "/" << e.hours << ";";
    queue<string> q = renewQueue;
    while (!q.empty()) { s << q.front() << ">" << renewRequests[q.front()] << ";"; q.pop(); }
    s << "|" << customerCounter << "," << staffCounter << "," << expiryHeap.size() << "," << staffs.size();
    return s.str();
}

// Chạy f với cin đọc từ input, trả phần in ra cout.
template <class F>
static string Run(F f, const string& input) {
    istringstream in(input);
    ostringstream out;
    streambuf* oi = cin.rdbuf(in.rdbuf());
    streambuf* oo = cout.rdbuf(out.rdbuf());
    f();
    cin.rdbuf(oi);
    cout.rdbuf(oo);
    return out.str();
}

static int Count(const string& s, const string& sub) {
    int n = 0;
    for (size_t p = s.find(sub); p != string::npos; p = s.find(sub, p + 1)) n++;
    return n;
}

int main() {
    // ---- Nhân viên: hủy giữa chừng ở từng chức năng có nhập liệu ----
    const char* staffCases[] = {
        "1\n0\n0\n",                         // thêm khách: hủy ở họ tên
        "1\nTen Moi\n0\n0\n",                // ... ở SĐT
        "1\nTen Moi\n0912\n0\n0\n",          // ... ở mã gói (đã nhập đủ tên, SĐT)
        "2\n0\n0\n",                         // xóa: hủy ở mã
        "2\nKH000001\n0\n0\n",               // ... ở xác nhận y/n
        "3\n0\n0\n",                         // sửa: hủy ở mã
        "3\nKH000001\nTen Khac\n0\n0\n",     // ... ở SĐT mới (đã nhập tên mới)
        "4\n0\n0\n",                         // tra cứu
        "5\n0\n0\n",                         // đếm A–B: hủy ở A
        "5\n1_1_2026\n0\n0\n",               // ... ở B
        "7\n0\n0\n",                         // duyệt: hủy ở câu hỏi y/n
        "8\n0\n0\n",                         // gia hạn trực tiếp: hủy ở mã khách
        "8\nKH000001\n0\n0\n",               // ... ở mã gói
        "10\n0\n0\n",                        // gợi ý: hủy ở cân nặng
        "10\n70\n0\n0\n",                    // ... ở S
        "11\n0\n0\n",                        // đổi mật khẩu: hủy ở mật khẩu cũ
        "11\nNV001\n0\n0\n",                 // ... ở mật khẩu mới
        "11\nNV001\nmoi\n0\n0\n",            // ... ở nhập lại
    };
    for (const char* input : staffCases) {
        Reset();
        string before = Snapshot();
        string out = Run([] { StaffMenu("NV001"); }, input);
        assert(Snapshot() == before);
        assert(out.find("Đã hủy, quay về menu.") != string::npos);
        assert(out.find("0 = quay lại") != string::npos);      // có gợi ý trên dòng nhập
        assert(Count(out, "MENU NHÂN VIÊN") == 2);              // về lại menu rồi mới đăng xuất
    }

    // ---- Admin: hủy giữa chừng khi thêm, sửa, xóa bài tập ----
    const char* adminCases[] = {
        "9\n2\n0\n0\n",                      // thêm: hủy ở tên
        "9\n2\nBoi\n6\n0\n0\n",              // ... ở thời lượng
        "9\n3\nChay bo\n0\n0\n",             // sửa: hủy ở tên mới
        "9\n3\nChay bo\n\n9\n0\n0\n",        // ... ở thời lượng (Enter = giữ tên)
        "9\n4\n0\n0\n",                      // xóa: hủy ở tên
        "9\n4\nChay bo\n0\n0\n",             // ... ở xác nhận y/n
        "13\n2\n0\n0\n",                     // thêm tài khoản: hủy ở vai trò
        "13\n2\n1\nTen\n0\n0\n",              // ... ở tên đăng nhập
        "13\n5\nNV001\n0\n0\n",               // xóa tài khoản: hủy ở xác nhận
        "14\n2\n6M\nSau thang\n180\n0\n0\n",    // thêm gói: hủy ở giá
        "14\n3\n1M\nTen khac\n0\n0\n",         // sửa gói: hủy ở thời hạn
        "14\n4\n1M\n0\n0\n",                  // xóa gói: hủy ở xác nhận
    };
    for (const char* input : adminCases) {
        Reset();
        string before = Snapshot();
        string out = Run([] { StaffMenu("admin"); }, input);
        assert(Snapshot() == before);
        assert(out.find("Đã hủy, quay về menu.") != string::npos);
    }

    // Nhân viên chọn 9 chỉ thấy danh sách, không có menu sửa
    Reset();
    {
        string out = Run([] { StaffMenu("NV001"); }, "9\n0\n");
        assert(out.find("Xem danh sách bài tập") != string::npos && out.find("Chay bo") != string::npos);
        assert(out.find("Thêm bài tập") == string::npos && out.find("Thêm nhân viên") == string::npos);
    }

    // Hàng đợi vẫn nguyên và yêu cầu vẫn ở đầu sau khi hủy duyệt; duyệt thật vẫn chạy
    Reset();
    string out = Run([] { StaffMenu("NV001"); }, "7\n0\n0\n");
    assert(renewQueue.size() == 2 && renewQueue.front() == "KH000002");
    assert(out.find("y = đồng ý, n = từ chối, 0 = quay lại") != string::npos);
    Run([] { StaffMenu("NV001"); }, "7\ny\n0\n");
    assert(renewQueue.size() == 1 && renewQueue.front() == "KH000001");

    // Đối chứng: không hủy thì dữ liệu có đổi (đảm bảo test trên không "đậu" vì chức năng hỏng)
    Reset();
    string before = Snapshot();
    Run([] { StaffMenu("NV001"); }, "1\nTen Moi\n0912\n3M\n0\n");
    assert(Snapshot() != before && customers.count("KH000003"));

    // "0" ở ô chọn mục vẫn là đăng xuất, không phải hủy
    Reset();
    out = Run([] { StaffMenu("NV001"); }, "0\n");
    assert(out.find("Đã hủy") == string::npos && Count(out, "MENU NHÂN VIÊN") == 1);

    // Gợi ý bài tập nhập bằng phút: ngoài 1..1440 thì hỏi lại; không đổi dữ liệu
    Reset();
    before = Snapshot();
    out = Run([] { StaffMenu("NV001"); }, "10\n70\n1441\n-5\nabc\n60\n0\n");
    assert(Count(out, "từ 1 đến 1440 phút") == 2 && out.find("Tìm được 1 tổ hợp bài tập") != string::npos);
    assert(out.find("Tổng thời gian tập (phút, 0 = quay lại):") != string::npos);
    assert(out.find("k = hiển thị kết quả khác") == string::npos);   // 1 tổ hợp: không hỏi
    assert(Snapshot() == before);

    // Không bài nào vừa thời gian
    out = Run([] { StaffMenu("NV001"); }, "10\n70\n10\n0\n");
    assert(out.find("Không tìm được bài tập nào trong 10 phút.") != string::npos);

    // Hai tổ hợp: k chuyển vòng 1 -> 2 -> 1, gõ sai thì hỏi lại, 0 về menu. Cả hai vai trò.
    for (bool staff : {true, false}) {
        Reset();
        exercises = {{"Kettlebell", 9.8, 0.25}, {"Burpee", 9.8, 0.25}, {"Running", 9.8, 0.5}};
        out = staff ? Run([] { StaffMenu("NV001"); }, "10\n60\n45\nk\nx\nk\n0\n0\n")
                    : Run([] { MemberMenu("KH000001"); }, "3\n60\n45\nk\nx\nk\n0\n0\n");
        assert(out.find("Tìm được 2 tổ hợp bài tập (441 kcal)") != string::npos);
        assert(Count(out, "Tổ hợp 1/2") == 2 && Count(out, "Tổ hợp 2/2") == 1);
        assert(out.find("Tổ hợp 1/2") < out.find("Tổ hợp 2/2"));
        assert(out.find("Tổ hợp 2/2") < out.rfind("Tổ hợp 1/2"));
        assert(Count(out, "Hãy nhập k hoặc 0.") == 1);
        assert(Count(out, "Đã hủy, quay về menu.") == 1);
        assert(Count(out, staff ? "MENU NHÂN VIÊN" : "MENU HỘI VIÊN") == 2);
    }

    // ---- Hội viên ----
    const char* memberCases[] = {
        "2\n0\n0\n",                         // gửi yêu cầu: hủy ở mã gói
        "4\n0\n0\n",                         // đổi mật khẩu: hủy ở mật khẩu cũ
        "4\nKH000001\nmoi\n0\n0\n",          // ... ở nhập lại
        "3\n0\n0\n",                         // gợi ý bài tập
    };
    for (const char* input : memberCases) {
        Reset();
        renewRequests.erase("KH000001");     // để KH000001 được phép gửi yêu cầu
        queue<string> keep;
        while (!renewQueue.empty()) { if (renewQueue.front() != "KH000001") keep.push(renewQueue.front()); renewQueue.pop(); }
        renewQueue = keep;
        string before2 = Snapshot();
        out = Run([] { MemberMenu("KH000001"); }, input);
        assert(Snapshot() == before2);
        assert(out.find("Đã hủy, quay về menu.") != string::npos);
        assert(Count(out, "MENU HỘI VIÊN") == 2);
    }

    // ---- Đăng nhập: "0" ở mã hoặc mật khẩu quay về màn hình chính ----
    for (const char* input : {"0\n", "KH000001\n0\n"}) {
        Reset();
        string u = "giu nguyen";
        bool ok = true;
        out = Run([&] { ok = Login(u); }, input);
        assert(!ok && u == "giu nguyen");
        assert(out.find("quay về màn hình chính") != string::npos);
    }

    // ---- ReviewNextRequest: hủy ném InputCancelled, yêu cầu vẫn ở đầu hàng đợi ----
    Reset();
    bool cancelled = false;
    Run([&] {
        try { ReviewNextRequest(); } catch (const InputCancelled&) { cancelled = true; }
    }, "0\n");
    assert(cancelled && renewQueue.size() == 2 && renewQueue.front() == "KH000002");
    assert(renewRequests.count("KH000002") && customers["KH000002"].expiryDate == "14_1_2027");

    // ---- Không cho đặt họ tên, SĐT, mật khẩu, tên bài tập đúng bằng "0" ----
    Reset();
    before = Snapshot();
    assert(!AddCustomer("0", "0901", "1M"));
    assert(!AddCustomer("Ten", "0", "1M"));
    assert(!UpdateCustomer("KH000001", "0", ""));
    assert(!UpdateCustomer("KH000001", "", "0"));
    string created;
    assert(AddAccount("admin", Role::STAFF, "0", "", created) == AdminError::INVALID_NAME);
    assert(AddExercise("admin", "0", 5, 1) == AdminError::INVALID_NAME);
    assert(!SetPassword("KH000001", "KH000001", "0"));
    assert(!IsValidPassword("0"));
    assert(Snapshot() == before);
    assert(AddCustomer("Ten 0", "090", "1M"));       // chỉ đúng "0" mới bị chặn

    cout << "test_cancel: tat ca deu dat\n";
    return 0;
}
