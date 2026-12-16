#undef NDEBUG
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

#include "customers.h"
#include "date_utils.h"
#include "globals.h"
#include "menus.h"
#include "registrations.h"
#include "renewal.h"

using namespace std;

static void Reset() {
    customers.clear(); accounts.clear(); gymPackages.clear();
    renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    while (!expiryHeap.empty()) expiryHeap.pop();
    prefixSum.clear();
    customerCounter = 0;
    today = "15_12_2026";
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
}

int main() {
    const int T = ConvertToDays("15_12_2026");

    // ---- RenewPackage ----
    Reset();
    customers["KH1"] = {"KH1", "A", "", "1_1_2026", "20_12_2026"};   // còn 5 ngày
    customers["KH2"] = {"KH2", "B", "", "1_1_2026", "1_12_2026"};    // đã hết hạn
    customers["KH3"] = {"KH3", "C", "", "1_1_2026", "15_12_2026"};   // hết hạn đúng hôm nay

    assert(RenewPackage("KH1", "1M"));                       // còn hạn: cộng nối tiếp
    assert(customers["KH1"].expiryDate == ToDateString(ConvertToDays("20_12_2026") + 30));
    assert(RenewPackage("KH2", "3M"));                       // hết hạn: tính từ hôm nay
    assert(customers["KH2"].expiryDate == ToDateString(T + 90));
    assert(RenewPackage("KH3", "1M"));                       // hạn = hôm nay: từ hôm nay
    assert(customers["KH3"].expiryDate == ToDateString(T + 30));
    assert(expiryHeap.size() == 3);

    // Gói hoặc khách không tồn tại: false, không đổi gì
    string before = customers["KH1"].expiryDate;
    assert(!RenewPackage("KH1", "99M"));
    assert(!RenewPackage("KH404", "1M"));
    assert(customers["KH1"].expiryDate == before);
    assert(customers.size() == 3 && expiryHeap.size() == 3);

    // ---- AddCustomer: gói không tồn tại thì không tạo gì ----
    Reset();
    assert(!AddCustomer("An", "0901", "99M"));
    assert(customers.empty() && accounts.empty() && expiryHeap.empty());
    assert(customerCounter == 0 && prefixSum.empty());

    // Tên/SĐT chứa ký tự cấm: không tạo gì, không tốn mã
    assert(!AddCustomer("A|B", "", "1M"));
    assert(!AddCustomer("An", "09\n01", "1M"));
    assert(customers.empty() && customerCounter == 0);

    // ---- AddCustomer: đúng ----
    assert(AddCustomer("Nguyen Van An", "0901234567", "1M"));
    assert(customers.size() == 1);
    const Customer& c = customers.at("KH000001");
    assert(c.customerID == "KH000001" && c.name == "Nguyen Van An" && c.phone == "0901234567");
    assert(c.registerDate == "15_12_2026");
    assert(c.expiryDate == ToDateString(T + 30));
    const Account& a = accounts.at("KH000001");
    assert(a.username == "KH000001" && a.password == "KH000001" && a.role == Role::MEMBER);
    assert(expiryHeap.size() == 1 && expiryHeap.top() == make_pair(T + 30, string("KH000001")));
    assert(prefixSum.size() == (size_t)T + 1 && prefixSum[T] == 1);

    // Khách thứ hai, SĐT trống vẫn hợp lệ
    assert(AddCustomer("Tran Thi Binh", "", "3M"));
    assert(customers.at("KH000002").phone.empty());
    assert(customers.at("KH000002").expiryDate == ToDateString(T + 90));
    assert(accounts.size() == 2 && expiryHeap.size() == 2);

    // Thêm hai khách hôm nay thì CountRegistered đếm được 2
    ostringstream sink;
    streambuf* old = cout.rdbuf(sink.rdbuf());
    assert(CountRegistered("15_12_2026", "15_12_2026") == 2);
    cout.rdbuf(old);

    // ---- FindCustomer ----
    Customer* f = FindCustomer("KH000001");
    assert(f && f->name == "Nguyen Van An");
    assert(FindCustomer("KH999999") == nullptr);
    f->name = "Sua qua con tro";                              // con trỏ trỏ thẳng vào map
    assert(customers.at("KH000001").name == "Sua qua con tro");
    customers.at("KH000001").name = "Nguyen Van An";

    // ---- UpdateCustomer ----
    assert(UpdateCustomer("KH000001", "Le Van Cuong", ""));   // chỉ đổi tên
    assert(customers.at("KH000001").name == "Le Van Cuong");
    assert(customers.at("KH000001").phone == "0901234567");
    assert(UpdateCustomer("KH000001", "", "0999"));            // chỉ đổi SĐT
    assert(customers.at("KH000001").name == "Le Van Cuong");
    assert(customers.at("KH000001").phone == "0999");
    assert(UpdateCustomer("KH000001", "", ""));                // cả hai trống: giữ nguyên
    assert(customers.at("KH000001").name == "Le Van Cuong" && customers.at("KH000001").phone == "0999");
    assert(!UpdateCustomer("KH404", "X", "Y"));
    assert(!UpdateCustomer("KH000001", "A|B", "1"));           // ký tự cấm: không đổi gì
    assert(customers.at("KH000001").name == "Le Van Cuong" && customers.at("KH000001").phone == "0999");
    assert(customers.at("KH000001").customerID == "KH000001");

    // ---- SetCustomerInfo: ghi đè đúng như truyền vào ----
    assert(SetCustomerInfo("KH000001", "Le Van Dung", "0888"));
    assert(customers.at("KH000001").name == "Le Van Dung" && customers.at("KH000001").phone == "0888");
    assert(SetCustomerInfo("KH000001", "Le Van Dung", ""));    // SĐT trống: xóa SĐT
    assert(customers.at("KH000001").phone.empty());
    assert(SetCustomerInfo("KH000001", "Le Van Cuong", "0999"));
    assert(!SetCustomerInfo("KH000001", "", "0777"));          // họ tên trống
    assert(!SetCustomerInfo("KH000001", "A|B", "0777"));       // ký tự cấm
    assert(!SetCustomerInfo("KH000001", "X", "07\n77"));
    assert(!SetCustomerInfo("KH000001", "0", "0777"));
    assert(!SetCustomerInfo("KH000001", "X", "0"));
    assert(!SetCustomerInfo("KH404", "X", "Y"));
    assert(!customers.count("KH404"));
    assert(customers.at("KH000001").name == "Le Van Cuong" && customers.at("KH000001").phone == "0999");
    assert(customers.at("KH000001").customerID == "KH000001");

    // ---- RemoveCustomer ----
    renewRequests["KH000001"] = "1M";                          // yêu cầu đang chờ
    renewQueue.push("KH000001");
    vector<int> prefixBefore = prefixSum;
    size_t heapBefore = expiryHeap.size();
    assert(RemoveCustomer("KH000001"));
    assert(FindCustomer("KH000001") == nullptr);
    assert(!accounts.count("KH000001"));                       // mất cả tài khoản
    assert(customers.size() == 1 && accounts.size() == 1);
    assert(prefixSum == prefixBefore);                         // prefixSum giữ nguyên
    assert(expiryHeap.size() == heapBefore);                   // heap không bị sửa (lazy deletion)
    assert(renewRequests.count("KH000001") && renewQueue.size() == 1);
    assert(!RemoveCustomer("KH000001"));                       // xóa lần hai: false

    // Mã không bị dùng lại sau khi xóa
    assert(AddCustomer("Pham Dung", "", "1M"));
    assert(customers.count("KH000003") && !customers.count("KH000001"));

    // ---- PrintCustomer: một dòng, có mã/tên, SĐT trống có ghi chú ----
    ostringstream out;
    old = cout.rdbuf(out.rdbuf());
    PrintCustomer(customers.at("KH000003"));
    cout.rdbuf(old);
    string line = out.str();
    assert(line.find("KH000003") != string::npos && line.find("Pham Dung") != string::npos);
    assert(line.find("(không có)") != string::npos);
    assert(line.find('\n') == line.size() - 1);                // đúng một dòng

    // ---- GetAllCustomers / ListAllCustomers ----
    Reset();
    {
        customerCounter = 0;
        assert(GetAllCustomers().empty());
        ostringstream o0;
        streambuf* b0 = cout.rdbuf(o0.rdbuf());
        assert(ListAllCustomers() == 0);
        cout.rdbuf(b0);
        assert(o0.str().find("Chưa có khách hàng nào") != string::npos);

        assert(AddCustomer("Cuong", "", "1M"));
        assert(AddCustomer("An", "0901", "1M"));
        assert(AddCustomer("Binh", "0902", "3M"));
        assert(RemoveCustomer("KH000002"));
        vector<Customer> all = GetAllCustomers();
        assert(all.size() == 2);
        assert(all[0].customerID == "KH000001" && all[1].customerID == "KH000003");
        assert(DaysLeft(all[0]) == 30 && DaysLeft(all[1]) == 90);

        ostringstream o1;
        streambuf* b1 = cout.rdbuf(o1.rdbuf());
        assert(ListAllCustomers() == 2);
        cout.rdbuf(b1);
        string t = o1.str();
        assert(t.find("KH000001") != string::npos && t.find("KH000002") == string::npos);
        assert(t.find("còn 90 ngày") != string::npos && t.find("Tổng: 2 khách") != string::npos);
    }

    // ---- CreateCustomer: trả mã khách mới, "" nếu không tạo được ----
    Reset();
    assert(CreateCustomer("An", "0901", "1M") == "KH000001");
    assert(CreateCustomer("Binh", "", "3M") == "KH000002");
    assert(customers.at("KH000002").expiryDate == ToDateString(T + 90));
    assert(CreateCustomer("Chi", "", "XX").empty());          // gói không tồn tại
    assert(CreateCustomer("a|b", "", "1M").empty());          // ký tự cấm
    assert(CreateCustomer("Dung", "0", "1M").empty());
    assert(customers.size() == 2 && customerCounter == 2);    // không tạo gì, không tốn mã
    assert(AddCustomer("Em", "", "1M") && customers.count("KH000003"));

    cout << "test_customers: tat ca deu dat\n";
    return 0;
}
