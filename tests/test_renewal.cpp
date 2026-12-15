#undef NDEBUG
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

#include "customers.h"
#include "date_utils.h"
#include "globals.h"
#include "menus.h"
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

// Thêm khách với hạn cho sẵn (cách T bao nhiêu ngày) và đẩy vào heap như BuildExpiryHeap.
static void Put(const string& id, int offset) {
    int T = ConvertToDays(today);
    customers[id] = {id, "Khach " + id, "", "1_1_2026", ToDateString(T + offset)};
    expiryHeap.push({T + offset, id});
}

// Chạy f với cout bị chuyển vào chuỗi (và cin đọc từ input), trả phần đã in.
template <class F>
static string Capture(F f, const string& input = "") {
    ostringstream out;
    istringstream in(input);
    streambuf* oldOut = cout.rdbuf(out.rdbuf());
    streambuf* oldIn = cin.rdbuf(in.rdbuf());
    f();
    cout.rdbuf(oldOut);
    cin.rdbuf(oldIn);
    return out.str();
}

int main() {
    const int T = ConvertToDays("15_12_2026");

    // ---- CollectExpiringSoon: 0, 3, 7 được liệt kê; 8 và đã hết hạn thì không ----
    Reset();
    Put("KH_0", 0); Put("KH_3", 3); Put("KH_7", 7); Put("KH_8", 8);
    Put("KH_HET", -2);
    auto soon = CollectExpiringSoon();
    assert(soon.size() == 3);
    assert(soon[0] == make_pair(string("KH_0"), 0));
    assert(soon[1] == make_pair(string("KH_3"), 3));
    assert(soon[2] == make_pair(string("KH_7"), 7));
    // Thẻ đã hết hạn bị loại khỏi heap; ba thẻ sắp hết hạn được đẩy lại; KH_8 không bị đụng tới
    assert(expiryHeap.size() == 4);
    assert(customers.count("KH_HET"));                     // khách vẫn còn trong customers
    // Gọi lại cho cùng kết quả (phần tử hợp lệ đã được đẩy lại)
    assert(CollectExpiringSoon() == soon && expiryHeap.size() == 4);

    // ---- Lazy deletion: gia hạn xong thì không còn trong danh sách ----
    assert(RenewPackage("KH_3", "1M"));                    // heap còn (T+3, KH_3) cũ
    assert(expiryHeap.size() == 5);
    soon = CollectExpiringSoon();
    assert(soon.size() == 2 && soon[0].first == "KH_0" && soon[1].first == "KH_7");
    assert(expiryHeap.size() == 4);                        // phần tử cũ của KH_3 đã bị bỏ

    // Khách bị xóa: heap không sửa lúc xóa, phần tử bị bỏ khi lấy ra
    assert(RemoveCustomer("KH_0"));
    soon = CollectExpiringSoon();
    assert(soon.size() == 1 && soon[0].first == "KH_7");
    assert(expiryHeap.size() == 3);

    // Thẻ đã hết hạn được gia hạn thì lại được theo dõi (hạn = T + 30, chưa vào cửa sổ 7 ngày)
    assert(RenewPackage("KH_HET", "1M"));
    assert(customers.at("KH_HET").expiryDate == ToDateString(T + 30));
    assert(CollectExpiringSoon().size() == 1);
    // Sang ngày T + 25: KH_HET còn 5 ngày, KH_7 và KH_8 đã hết hạn
    today = ToDateString(T + 25);
    soon = CollectExpiringSoon();
    assert(soon.size() == 1 && soon[0] == make_pair(string("KH_HET"), 5));
    today = "15_12_2026";

    // Bản trùng trong heap chỉ được liệt kê một lần
    Reset();
    Put("KH_A", 2);
    expiryHeap.push({T + 2, "KH_A"});
    assert(CollectExpiringSoon().size() == 1 && expiryHeap.size() == 1);

    // Heap rỗng
    Reset();
    assert(CollectExpiringSoon().empty());

    // ---- ListExpiringSoon: in và trả số khách ----
    Reset();
    Put("KH_0", 0); Put("KH_5", 5); Put("KH_9", 9);
    int count = -1;
    string out = Capture([&] { count = ListExpiringSoon(); });
    assert(count == 2);
    assert(out.find("KH_0") != string::npos && out.find("hết hạn hôm nay") != string::npos);
    assert(out.find("KH_5") != string::npos && out.find("còn 5 ngày") != string::npos);
    assert(out.find("KH_9") == string::npos);
    Reset();
    out = Capture([&] { count = ListExpiringSoon(); });
    assert(count == 0 && out.find("Không có thẻ") != string::npos);

    // ---- SendRenewRequest ----
    Reset();
    Put("KH1", 10); Put("KH2", -5); Put("KH3", 3);
    assert(SendRenewRequest("KH2", "3M"));
    assert(!SendRenewRequest("KH2", "1M"));                // gửi trùng bị chặn
    assert(renewRequests.at("KH2") == "3M");               // giữ yêu cầu đầu
    assert(!SendRenewRequest("KH1", "99M"));               // gói không tồn tại
    assert(!SendRenewRequest("KH404", "1M"));              // khách không tồn tại
    assert(SendRenewRequest("KH1", "1M"));
    assert(SendRenewRequest("KH3", "1M"));
    assert(renewRequests.size() == 3 && renewQueue.size() == 3);

    // ---- PeekNextRequest không lấy ra; duyệt đúng thứ tự gửi ----
    string id, pkg;
    assert(PeekNextRequest(id, pkg) == RequestStatus::OK && id == "KH2" && pkg == "3M");
    assert(PeekNextRequest(id, pkg) == RequestStatus::OK && id == "KH2");
    assert(renewQueue.size() == 3);

    assert(ProcessNextRequest(true));                      // KH2 đã hết hạn: tính từ hôm nay
    assert(customers.at("KH2").expiryDate == ToDateString(T + 90));
    assert(!renewRequests.count("KH2") && renewQueue.size() == 2);
    assert(SendRenewRequest("KH2", "1M"));                 // xử lý xong thì gửi lại được
    assert(!ProcessNextRequest(false));                    // từ chối KH1: trả false

    // KH1 bị từ chối: hạn không đổi, yêu cầu bị bỏ
    assert(customers.at("KH1").expiryDate == ToDateString(T + 10));
    assert(!renewRequests.count("KH1"));
    assert(PeekNextRequest(id, pkg) == RequestStatus::OK && id == "KH3" && pkg == "1M");

    // ---- Khách bị xóa: CUSTOMER_DELETED, duyệt cũng không gia hạn ----
    assert(RemoveCustomer("KH3"));
    assert(PeekNextRequest(id, pkg) == RequestStatus::CUSTOMER_DELETED && id == "KH3");
    assert(!ProcessNextRequest(true));
    assert(!customers.count("KH3") && !renewRequests.count("KH3"));
    assert(PeekNextRequest(id, pkg) == RequestStatus::OK && id == "KH2" && pkg == "1M");
    assert(ProcessNextRequest(true));                      // còn hạn: cộng nối tiếp
    assert(customers.at("KH2").expiryDate == ToDateString(T + 120));

    // Hàng đợi rỗng
    assert(renewQueue.empty() && renewRequests.empty());
    assert(PeekNextRequest(id, pkg) == RequestStatus::EMPTY);
    assert(!ProcessNextRequest(true));

    // ---- ReviewNextRequest (giả lập bàn phím) ----
    Reset();
    Put("KH1", 10); Put("KH2", 10); Put("KH3", 10);
    assert(SendRenewRequest("KH1", "1M"));
    assert(SendRenewRequest("KH2", "1M"));
    assert(SendRenewRequest("KH3", "1M"));
    assert(RemoveCustomer("KH2"));

    out = Capture([] { ReviewNextRequest(); }, "abc\ny\n");   // nhập sai rồi đồng ý
    assert(out.find("Hãy nhập y, n hoặc 0") != string::npos);
    assert(out.find("Đã gia hạn") != string::npos);
    assert(customers.at("KH1").expiryDate == ToDateString(T + 40));

    out = Capture([] { ReviewNextRequest(); });               // KH2 đã xóa: không hỏi
    assert(out.find("đã bị xóa") != string::npos && out.find("Đồng ý gia hạn") == string::npos);
    assert(renewQueue.size() == 1);

    out = Capture([] { ReviewNextRequest(); }, "n\n");        // từ chối KH3
    assert(out.find("Đã từ chối") != string::npos);
    assert(customers.at("KH3").expiryDate == ToDateString(T + 10));

    out = Capture([] { ReviewNextRequest(); });
    assert(out.find("Không có yêu cầu") != string::npos);
    assert(renewQueue.empty() && renewRequests.empty());

    // ---- ListGymPackages: sắp theo số ngày ----
    out = Capture([] { ListGymPackages(); });
    assert(out.find("1M") != string::npos && out.find("3M") != string::npos);
    assert(out.find("1M") < out.find("3M"));

    // ---- GetGymPackages: sắp theo số ngày, bằng nhau thì theo ID ----
    Reset();
    gymPackages["12M"] = {"12M", "Goi 12 thang", 360, 4000000};
    gymPackages["A30"] = {"A30", "Goi A", 30, 1};      // cùng 30 ngày với 1M: 1M đứng trước
    auto pkgs = GetGymPackages();
    assert(pkgs.size() == 4);
    assert(pkgs[0].ID == "1M" && pkgs[1].ID == "A30" && pkgs[2].ID == "3M" && pkgs[3].ID == "12M");
    gymPackages.clear();
    assert(GetGymPackages().empty());

    // ---- PreviewRenewal: cùng kết quả với RenewPackage, không đổi gì ----
    Reset();
    Put("CON", 5);                                      // còn hạn: cộng nối tiếp
    Put("HET", -10);                                    // đã hết hạn: tính từ hôm nay
    Put("HOM", 0);                                      // hết hạn đúng hôm nay
    size_t heapSize = expiryHeap.size();
    for (const char* id : {"CON", "HET", "HOM"}) {
        for (const char* pkg : {"1M", "3M"}) {
            string before = customers[id].expiryDate;
            string preview = PreviewRenewal(id, pkg);
            assert(!preview.empty());
            assert(customers[id].expiryDate == before && expiryHeap.size() == heapSize);  // không đổi gì
            assert(RenewPackage(id, pkg));
            assert(customers[id].expiryDate == preview);
            customers[id].expiryDate = before;          // trả lại để thử gói tiếp theo
            heapSize = expiryHeap.size();
        }
    }
    assert(PreviewRenewal("CON", "1M") == ToDateString(T + 5 + 30));
    assert(PreviewRenewal("HET", "1M") == ToDateString(T + 30));
    assert(PreviewRenewal("HOM", "3M") == ToDateString(T + 90));
    assert(PreviewRenewal("KHONGCO", "1M").empty());
    assert(PreviewRenewal("CON", "KHONGCO").empty());

    cout << "test_renewal: tat ca deu dat\n";
    return 0;
}
