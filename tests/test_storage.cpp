#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "auth.h"
#include "customers.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "menus.h"
#include "registrations.h"
#include "renewal.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

static void ClearAll() {
    customers.clear(); staffs.clear(); accounts.clear(); gymPackages.clear();
    exercises.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
}

static void Write(const string& file, const string& text) {
    ofstream(dataDir + "/" + file, ios::binary) << text;
}

// Chạy f với cerr bị chuyển vào chuỗi, trả phần đã in.
template <class F>
static string CaptureErr(F f) {
    ostringstream out;
    streambuf* old = cerr.rdbuf(out.rdbuf());
    f();
    cerr.rdbuf(old);
    return out.str();
}

int main() {
    dataDir = (fs::temp_directory_path() / "gym_test_storage").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    // Split giữ trường rỗng
    assert((Split("a|b|") == vector<string>{"a", "b", ""}));
    assert((Split("") == vector<string>{""}));
    assert((Split("a||c") == vector<string>{"a", "", "c"}));

    // Không có file: LoadAll tự tạo nhân viên NV001 (mật khẩu = NV001)
    ClearAll();
    LoadAll();
    assert(staffs.size() == 1 && staffs.count("NV001"));
    Role role;
    assert(CheckLogin("NV001", "NV001", role) && role == Role::STAFF);
    assert(!CheckLogin("NV001", "sai", role));
    assert(!CheckLogin("khongco", "x", role));
    assert(today == GetToday());
    assert((int)prefixSum.size() == ConvertToDays(today) + 1);
    assert(staffCounter == 1);

    // Dữ liệu mẫu: khách (SĐT trống), yêu cầu theo thứ tự, bài tập
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    Write("gym_packages.txt", "1M|Goi 1 thang|30|300000\nxx|loi|abc|1\n");
    assert(AddCustomer("An", "", "1M"));
    assert(AddCustomer("Binh", "0901", "1M"));
    assert(AddExercise("Chay bo", 7.5, 0.5));
    assert(AddExercise("Boi", 6.0, 0.75));
    assert(SendRenewRequest("KH000002", "1M"));
    assert(SendRenewRequest("KH000001", "1M"));
    assert(SetPassword("KH000001", "KH000001", "mk1"));
    SaveAll();

    // Nạp lại thì giữ nguyên
    auto customersBefore = customers;
    auto prefixBefore = prefixSum;
    ClearAll();
    string err = CaptureErr([] { LoadAll(); });
    assert(err.find("gym_packages.txt dòng 2") != string::npos);  // dòng gói sai bị cảnh báo
    assert(gymPackages.size() == 1 && gymPackages["1M"].durationDays == 30);
    assert(customers.size() == 2);
    for (auto& [id, c] : customersBefore) {
        const Customer& d = customers.at(id);
        assert(d.name == c.name && d.phone == c.phone &&
               d.registerDate == c.registerDate && d.expiryDate == c.expiryDate);
    }
    assert(customers["KH000001"].phone.empty());
    assert(customers["KH000002"].phone == "0901");
    assert(prefixSum == prefixBefore);
    assert(customerCounter == 2 && staffCounter == 1);
    assert(staffs.size() == 1);                       // không tạo thêm nhân viên
    assert(CheckLogin("KH000001", "mk1", role) && role == Role::MEMBER);
    assert(!CheckLogin("KH000001", "KH000001", role));
    assert(exercises.size() == 2 && exercises[0].name == "Chay bo" && exercises[1].hours == 0.75);
    assert(renewQueue.size() == 2 && renewQueue.front() == "KH000002");
    assert(renewRequests["KH000001"] == "1M");
    string id, pkg;
    assert(PeekNextRequest(id, pkg) == RequestStatus::OK && id == "KH000002");
    assert(!expiryHeap.empty());                      // heap dựng lại từ customers
    assert(CountRegistered(today, today) == 2);

    // Lưu hai lần liên tiếp cho cùng kết quả (hàng đợi không bị mất khi save)
    SaveAll();
    assert(renewQueue.size() == 2);

    // Dòng hỏng bị bỏ qua và cảnh báo
    Write("customers.txt",
          "KH000001|An||1_1_2026|1_2_2026\n"     // tốt
          "KH000002|Binh|0901|32_1_2026|1_2_2026\n"  // ngày đăng ký sai
          "KH000003|Chi|0902|1_1_2026|1_13_2026\n"   // ngày hết hạn sai
          "KH000004|Dung|0903|1_1_1999|1_2_2026\n"   // năm < 2000
          "KH000005|Thieu truong\n"
          "KH000006|Em|0904|1_1_2026x|1_2_2026\n"
          "\n"
          "KH000007|Phuc|0905|2_1_2026|3_2_2026\r\n");  // CRLF vẫn đọc được
    err = CaptureErr([] { LoadCustomers(); });
    assert(customers.size() == 2 && customers.count("KH000001") && customers.count("KH000007"));
    assert(customers["KH000007"].expiryDate == "3_2_2026");
    for (int line : {2, 3, 4, 5, 6})
        assert(err.find("customers.txt dòng " + to_string(line)) != string::npos);
    BuildExpiryHeap();
    assert(expiryHeap.size() == 2);

    Write("accounts.txt", "NV001|a|STAFF\nKH000001|b|MEMBER\nX|c|BOSS\nY|d\n");
    err = CaptureErr([] { LoadAccounts(); });
    assert(accounts.size() == 2);
    assert(err.find("accounts.txt dòng 3") != string::npos && err.find("accounts.txt dòng 4") != string::npos);

    Write("exercises.txt", "Chay|7|0.5\nChay|8|1\nBoi|abc|1\nYoga|0|1\nDap xe|6|0.25\n");
    err = CaptureErr([] { LoadExercises(); });
    assert(exercises.size() == 2 && exercises[1].name == "Dap xe");
    assert(err.find("dòng 2") != string::npos && err.find("dòng 3") != string::npos &&
           err.find("dòng 4") != string::npos);

    Write("prefix_sum.txt", "0\n1\nabc\n5\n3\n");
    err = CaptureErr([] { LoadPrefixSum(); });
    assert((prefixSum == vector<int>{0, 1, 5}));       // "abc" và số giảm bị bỏ

    // Đổi mật khẩu
    ClearAll();
    accounts["KH000001"] = {"KH000001", "cu", Role::MEMBER};
    assert(!SetPassword("KH000001", "sai", "moi"));
    assert(!SetPassword("KH000001", "cu", ""));
    assert(!SetPassword("KH000001", "cu", "a|b"));
    assert(!SetPassword("khongco", "cu", "moi"));
    assert(SetPassword("KH000001", "cu", "moi") && accounts["KH000001"].password == "moi");

    // Login console: đúng, sai, hết dữ liệu không lặp vô hạn (Capture dùng cin tạm)
    {
        istringstream in("KH000001\nmoi\nKH000001\nsai\n");
        ostringstream out;
        streambuf* oi = cin.rdbuf(in.rdbuf());
        streambuf* oo = cout.rdbuf(out.rdbuf());
        string u;
        bool ok1 = Login(u);
        string u1 = u;
        bool ok2 = Login(u);
        cin.rdbuf(oi); cout.rdbuf(oo);
        assert(ok1 && u1 == "KH000001" && !ok2);
        assert(out.str().find("Sai mã hoặc mật khẩu") != string::npos);
    }
    {
        istringstream in("moi\nmk2\nmk2\n");
        ostringstream out;
        streambuf* oi = cin.rdbuf(in.rdbuf());
        streambuf* oo = cout.rdbuf(out.rdbuf());
        bool ok = ChangePassword("KH000001");
        cin.rdbuf(oi); cout.rdbuf(oo);
        assert(ok && accounts["KH000001"].password == "mk2");
    }

    fs::remove_all(dataDir);
    cout << "test_storage: OK\n";
    return 0;
}
