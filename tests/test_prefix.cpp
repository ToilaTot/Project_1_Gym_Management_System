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

using namespace std;

// Chạy CountRegistered, lấy kết quả và các thông báo đã in.
static int Count(const string& A, const string& B, string& msg) {
    ostringstream out;
    streambuf* old = cout.rdbuf(out.rdbuf());
    int r = CountRegistered(A, B);
    cout.rdbuf(old);
    msg = out.str();
    return r;
}

static bool Has(const string& msg, const string& s) { return msg.find(s) != string::npos; }

int main() {
    const string BAD_A = "Ngày bắt đầu không hợp lệ";
    const string BAD_B = "Ngày kết thúc chỉ được tính đến ngày hôm nay";
    const string BAD_ORDER = "Ngày nhập vào không hợp lệ";
    string msg;

    // ---- ExtendPrefixSum ----
    prefixSum.clear();
    ExtendPrefixSum(3);
    assert(prefixSum.size() == 4 && prefixSum[3] == 0);
    prefixSum[3] = 5;
    ExtendPrefixSum(6);                        // lặp lại giá trị cuối
    assert(prefixSum.size() == 7 && prefixSum[4] == 5 && prefixSum[6] == 5);
    ExtendPrefixSum(2);                        // không co lại
    assert(prefixSum.size() == 7);

    // ---- Các ca báo lỗi của CountRegistered ----
    prefixSum.clear();
    today = "15_12_2026";

    // A trước 2000, B hợp lệ
    assert(Count("31_12_1999", "1_1_2026", msg) == -1);
    assert(Has(msg, BAD_A) && !Has(msg, BAD_B) && !Has(msg, BAD_ORDER));

    // B sau hôm nay, A hợp lệ
    assert(Count("1_1_2026", "16_12_2026", msg) == -1);
    assert(!Has(msg, BAD_A) && Has(msg, BAD_B) && !Has(msg, BAD_ORDER));

    // Sai cả hai: in cả hai dòng, không in dòng thứ ba
    assert(Count("1_1_1990", "1_1_2030", msg) == -1);
    assert(Has(msg, BAD_A) && Has(msg, BAD_B) && !Has(msg, BAD_ORDER));

    // A sau B
    assert(Count("10_12_2026", "5_12_2026", msg) == -1);
    assert(!Has(msg, BAD_A) && !Has(msg, BAD_B) && Has(msg, BAD_ORDER));

    // Hôm nay là ngày cuối cùng được phép (B = hôm nay): không báo lỗi
    assert(Count("15_12_2026", "15_12_2026", msg) == 0 && msg.empty());

    // ---- Phần tính ComputeRegistered (core, Qt dùng): cờ lỗi đúng, không in gì ----
    {
        ostringstream out;
        streambuf* old = cout.rdbuf(out.rdbuf());
        RegisteredCount r = ComputeRegistered("31_12_1999", "1_1_2026");
        assert(r.badStart && !r.badEnd && !r.badOrder && r.count == -1);
        r = ComputeRegistered("1_1_2026", "16_12_2026");
        assert(!r.badStart && r.badEnd && !r.badOrder && r.count == -1);
        r = ComputeRegistered("1_1_1990", "1_1_2030");
        assert(r.badStart && r.badEnd && !r.badOrder && r.count == -1);
        r = ComputeRegistered("10_12_2026", "5_12_2026");
        assert(!r.badStart && !r.badEnd && r.badOrder && r.count == -1);
        r = ComputeRegistered("1_1_2026", "31_12_1999");   // B trước 2000: rơi vào "A sau B"
        assert(!r.badStart && !r.badEnd && r.badOrder && r.count == -1);
        r = ComputeRegistered("15_12_2026", "15_12_2026");
        assert(!r.badStart && !r.badEnd && !r.badOrder && r.count == 0);
        cout.rdbuf(old);
        assert(out.str().empty());
    }

    // ---- Đếm đúng: hai khách hôm nay thì đếm được 2 ----
    prefixSum.clear();
    today = GetToday();
    AddRegistration();
    AddRegistration();
    assert(Count(today, today, msg) == 2 && msg.empty());
    assert(Count("1_1_2000", today, msg) == 2);

    // ---- Đếm theo khoảng, qua nhiều ngày (a == 0, a > 0, ngày không có khách) ----
    prefixSum.clear();
    today = "5_1_2000";                        // ngày thứ 4
    AddRegistration();
    AddRegistration();
    assert(prefixSum.size() == 5 && prefixSum[4] == 2 && prefixSum[3] == 0);
    today = "8_1_2000";                        // ngày thứ 7, chương trình "chạy lại"
    AddRegistration();
    assert(prefixSum.size() == 8 && prefixSum[5] == 2 && prefixSum[7] == 3);

    assert(Count("1_1_2000", "8_1_2000", msg) == 3);   // a = 0
    assert(Count("5_1_2000", "5_1_2000", msg) == 2);
    assert(Count("6_1_2000", "7_1_2000", msg) == 0);   // ngày không có khách
    assert(Count("8_1_2000", "8_1_2000", msg) == 1);
    assert(Count("1_1_2000", "4_1_2000", msg) == 0);
    assert(Count("2_1_2000", "5_1_2000", msg) == 2);   // a > 0

    // ---- Khi today đã tiến lên mà chưa có khách: CountRegistered tự kéo dài mảng ----
    today = "20_1_2000";
    assert(Count("1_1_2000", "20_1_2000", msg) == 3);
    assert(prefixSum.size() == 20);

    // ---- GenerateCustomerID ----
    customerCounter = 0;
    assert(GenerateCustomerID() == "KH000001");
    assert(GenerateCustomerID() == "KH000002");
    assert(customerCounter == 2);
    customerCounter = 41;
    assert(GenerateCustomerID() == "KH000042");

    cout << "test_prefix: tat ca deu dat\n";
    return 0;
}
