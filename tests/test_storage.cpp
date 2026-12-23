#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>

#include "test_helpers.h"
#include "accounts.h"
#include "auth.h"
#include "customers.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "menus.h"
#include "packages.h"
#include "registrations.h"
#include "renewal.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

static void ClearAll() {
    customers.clear(); staffs.clear(); accounts.clear(); gymPackages.clear();
    exercises.clear(); transactions.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    renewQueueOpen = true;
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
    assert(staffs.size() == 2 && staffs.count("NV001") && staffs.count("admin"));
    Role role;
    assert(CheckLogin("NV001", "NV001", role) == LoginResult::OK && role == Role::STAFF);
    assert(CheckLogin("NV001", "sai", role) != LoginResult::OK);
    assert(CheckLogin("khongco", "x", role) != LoginResult::OK);
    assert(today == GetToday());
    assert((int)prefixSum.size() == ConvertToDays(today) + 1);
    assert(staffCounter == 1);

    // Dữ liệu mẫu: khách (SĐT trống), yêu cầu theo thứ tự, bài tập
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    assert(AddCustomer("An", "", "1M"));
    assert(AddCustomer("Binh", "0901", "1M"));
    assert(AddExercise("admin", "Chay bo", 7.5, 0.5) == AdminError::OK);
    assert(AddExercise("admin", "Boi", 6.0, 0.75) == AdminError::OK);
    assert(SendRenewRequest("KH000002", "1M"));
    assert(SendRenewRequest("KH000001", "1M"));
    assert(SetPassword("KH000001", "KH000001", "mk1"));
    SaveAll();

    assert(transactions.size() == 2);                 // hai lần đăng ký mới
    Write("gym_packages.txt", "1M|Goi 1 thang|30|300000\nxx|loi|abc|1\n");   // thêm một dòng hỏng
    // Nạp lại thì giữ nguyên
    auto customersBefore = customers;
    auto prefixBefore = prefixSum;
    ClearAll();
    string err = CaptureErr([] { LoadAll(); });
    assert(err.find("gym_packages.txt dòng 2") != string::npos);  // dòng gói sai bị cảnh báo
    assert(gymPackages.size() == 1 && gymPackages["1M"].durationDays == 30);
    assert(transactions.size() == 2 && transactions[0].customerID == "KH000001" &&
           transactions[1].gymPackageID == "1M" && transactions[1].price == 300000 && transactions[1].date == today);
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
    assert(staffs.size() == 2);                       // không tạo thêm nhân viên hay admin
    assert(CheckLogin("KH000001", "mk1", role) == LoginResult::OK && role == Role::MEMBER);
    assert(CheckLogin("KH000001", "KH000001", role) != LoginResult::OK);
    // File ghi bài tập theo tên tăng dần nên nạp lại thì "Boi" đứng trước "Chay bo"
    assert(exercises.size() == 2 && exercises[0].name == "Boi" && exercises[0].hours == 0.75);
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

    // ---- File ổn định: bản ghi theo mã tăng dần, lưu hai lần cho ra file giống hệt ----
    {
        fs::remove_all(dataDir);
        fs::create_directories(dataDir);
        ClearAll();
        today = GetToday();
        Write("gym_packages.txt", "1M|Goi 1 thang|30|300000\n");
        LoadGymPackages();
        for (int i = 0; i < 40; i++) assert(AddCustomer("Khach " + to_string(i), "", "1M"));
        for (int i = 0; i < 12; i++) AddTestStaff("Nhan vien " + to_string(i));
        EnsureDefaultAccounts();                      // đã có admin, để LoadAll bên dưới không thêm
        for (const char* name : {"Yoga", "Chay bo", "Boi", "Dap xe", "Nhay day"})
            assert(AddExercise("admin", name, 5, 0.5) == AdminError::OK);
        assert(SendRenewRequest("KH000030", "1M") && SendRenewRequest("KH000004", "1M"));
        SaveAll();
        assert(exercises[0].name == "Yoga");          // thứ tự trong bộ nhớ không đổi

        const vector<string> files = {"customers.txt", "staffs.txt", "accounts.txt", "exercises.txt",
                                      "renew_requests.txt", "prefix_sum.txt", "counters.txt",
                                      "gym_packages.txt", "transactions.txt", "settings.txt"};
        auto snapshot = [&] {
            map<string, string> m;
            for (const string& f : files) {
                ifstream in(dataDir + "/" + f, ios::binary);
                m[f] = string(istreambuf_iterator<char>(in), {});
            }
            return m;
        };
        // Trường đầu (mã) của mọi dòng trong file
        auto firstFields = [&](const string& file) {
            vector<string> keys;
            ifstream in(dataDir + "/" + file);
            for (string line; getline(in, line);) keys.push_back(Split(line)[0]);
            return keys;
        };
        auto first = snapshot();
        for (const char* f : {"customers.txt", "staffs.txt", "accounts.txt", "exercises.txt"}) {
            vector<string> keys = firstFields(f);
            assert(!keys.empty() && is_sorted(keys.begin(), keys.end()));
        }
        assert(firstFields("customers.txt").front() == "KH000001" &&
               firstFields("customers.txt").back() == "KH000040");
        assert(firstFields("exercises.txt").front() == "Boi");
        // Hàng đợi vẫn ghi theo thứ tự gửi, không sắp lại
        assert((firstFields("renew_requests.txt") == vector<string>{"KH000030", "KH000004"}));

        SaveAll();
        assert(snapshot() == first);                  // lưu hai lần liên tiếp: giống hệt
        ClearAll();
        LoadAll();                                    // nạp lại (map dựng lại theo thứ tự khác) rồi lưu
        SaveAll();
        assert(snapshot() == first);
    }

    // ---- Trạng thái hàng đợi: lưu và đọc lại; dữ liệu cũ không có settings.txt thì là MỞ ----
    {
        assert(SetRenewQueueOpen("admin", false) == AdminError::OK);
        SaveAll();
        ClearAll();
        LoadAll();
        assert(!renewQueueOpen && renewQueue.size() == 2);   // khởi động lại vẫn đóng, yêu cầu còn nguyên
        assert(SetRenewQueueOpen("admin", true) == AdminError::OK);
        SaveAll();
        renewQueueOpen = false;
        LoadAll();
        assert(renewQueueOpen);

        fs::remove(dataDir + "/settings.txt");
        renewQueueOpen = false;
        err = CaptureErr([] { LoadAll(); });
        assert(renewQueueOpen && err.empty());
        for (const char* bad : {"renewQueue|abc\n", "renewQueue\n", "khac|CLOSED\n"}) {
            Write("settings.txt", bad);
            renewQueueOpen = false;
            err = CaptureErr([] { LoadSettings(); });
            assert(renewQueueOpen && err.find("settings.txt dòng 1") != string::npos);
        }
        Write("settings.txt", "renewQueue|CLOSED\r\n");
        LoadSettings();
        assert(!renewQueueOpen);
    }

    fs::remove_all(dataDir);
    cout << "test_storage: OK\n";
    return 0;
}
