# Project 1: Hệ thống quản lý phòng gym (báo cáo ý tưởng)

Chuyển từ file `Project1_BaoCao_YTuong_final.docx`; code mẫu được định dạng lại thành khối code. Phần về vai trò quản trị viên (admin), quản lý tài khoản, gói tập và thống kê được bổ sung sau. Sơ đồ ER: `docs/So_do_ER.png` (vẽ trước khi có admin, chưa có trạng thái khóa và bảng giao dịch). Danh sách hàm cần code: `FUNCTIONS.md`.

## 1. Mục tiêu

- Xây dựng một ứng dụng quản lý thông tin hội viên của một phòng gym bằng C++.
- Hệ thống có ba tác nhân: quản trị viên (admin: làm mọi việc của nhân viên, thêm quản lý tài khoản, gói tập, bài tập và xem thống kê), nhân viên (quản lý khách hàng và thẻ tập) và hội viên (chỉ xem thông tin của mình, gửi yêu cầu gia hạn và xin gợi ý bài tập trong khoảng thời gian và cân nặng cho trước). Người dùng đăng nhập trước, sau đó chương trình hiện menu tương ứng với vai trò.

## 2. Yêu cầu chức năng

### 2.1. Tác nhân

- Quản trị viên (admin): đăng nhập bằng tên đăng nhập (mặc định `admin` / `admin123`); làm được mọi việc của nhân viên; thêm, khóa, xóa tài khoản; quản lý gói tập và bài tập; xem thống kê. Có thể có nhiều admin.
- Nhân viên: đăng nhập bằng mã nhân viên (staffID) hoặc tên đăng nhập do admin đặt; quản lý khách hàng, thẻ tập; đếm đăng ký; duyệt yêu cầu gia hạn; xem (không sửa) danh sách bài tập.
- Hội viên: đăng nhập bằng mã khách hàng (customerID), chỉ xem được dữ liệu của chính mình, gửi yêu cầu gia hạn, xin gợi ý bài tập.

### 2.2. Danh sách chức năng

| STT | Chức năng | Mô tả |
| --- | --- | --- |
| 1 | Đăng nhập, phân quyền | Đăng nhập bằng mã hoặc tên đăng nhập kèm mật khẩu; hiện menu theo vai trò; tài khoản bị khóa không đăng nhập được và được báo rõ; mọi tài khoản đổi được mật khẩu của mình. |
| 2 | Thêm khách hàng | Nhập họ tên, SĐT và chọn gói tập. Hệ thống tự sinh customerID duy nhất, lấy ngày đăng ký là hôm nay, đặt ngày hết hạn bằng ngày đăng ký rồi gọi RenewPackage với gói đã chọn để tính hạn thẻ. Tự tạo tài khoản hội viên với mật khẩu mặc định và tăng prefixSum của ngày hôm nay (mục 6.7). Tạm dừng khi hàng đợi gia hạn đang đóng (mục 6.11). |
| 3 | Xóa khách hàng | Xóa theo mã khách hàng (kèm tài khoản). |
| 4 | Sửa thông tin | Sửa họ tên, SĐT (mã khách hàng không đổi). |
| 5 | Thống kê đăng ký theo khoảng ngày | Nhập hai ngày A và B, đưa ra số khách đã đăng ký trong khoảng đó. A không được trước 1_1_2000 và B không được sau ngày hôm nay (mục 6.2). |
| 6 | Cảnh báo thẻ sắp hết hạn | Liệt kê khách có thẻ còn từ 0 đến 7 ngày. Thẻ đã hết hạn (hạn trước hôm nay) bị loại khỏi heap và không hiển thị. |
| 7 | Gia hạn thẻ tập | `RenewPackage(customerID, gymPackageID)` cộng thời hạn của gói vào thẻ. Nhân viên gọi trực tiếp, hoặc gọi sau khi duyệt một yêu cầu trong renewRequests (hội viên chọn gói và gửi yêu cầu, nhân viên duyệt theo thứ tự gửi). Khi admin đóng hàng đợi (mục 6.11): không gửi được yêu cầu mới, không gia hạn trực tiếp được; yêu cầu đã gửi vẫn duyệt hoặc từ chối được. |
| 8 | Quản lý bài tập | Admin thêm, sửa, xóa bài tập (tên, chỉ số MET, thời lượng tính bằng giờ). Nhân viên chỉ xem danh sách. |
| 9 | Gợi ý bài tập | Chọn các bài đốt được nhiều calo nhất trong tổng thời gian S phút (người dùng nhập cân nặng và S bằng số phút nguyên từ 1 đến 1440; cả nhân viên và hội viên dùng được). |
| 10 | Xem thông tin cá nhân | Hội viên xem thông tin và hạn thẻ của chính mình, kèm gói tập hiện tại: tên gói, thời hạn gói, ngày mua gần nhất, giá đã trả (mục 6.10). |
| 11 | Tra cứu khách hàng | Nhân viên nhập customerID để xem họ tên, SĐT, ngày đăng ký, ngày hết hạn thẻ. |
| 12 | Thêm nhân viên | Chuyển thành quyền của admin, gộp vào chức năng 14. |
| 13 | Hiển thị toàn bộ khách hàng | Nhân viên xem bảng mọi khách (mã, họ tên, SĐT, ngày đăng ký, ngày hết hạn, trạng thái thẻ) kèm tổng số khách, sắp theo mã. |
| 14 | Quản lý tài khoản (admin) | Xem danh sách tài khoản nhân viên và admin; thêm nhân viên hoặc admin; khóa, mở khóa; xóa; đặt lại mật khẩu. Không tự khóa, tự xóa; không khóa, xóa admin cuối cùng; tên đăng nhập không trùng. |
| 15 | Quản lý gói tập (admin) | Thêm gói; sửa tên, giá, thời hạn; xóa gói. Không xóa gói đang có hội viên còn hạn dùng hoặc đang nằm trong yêu cầu gia hạn chờ duyệt. Gói đang có yêu cầu chờ duyệt thì chỉ đổi được tên, không đổi được thời hạn và giá. Đóng, mở hàng đợi gia hạn; quy trình đổi giá: đóng hàng đợi → duyệt hoặc từ chối hết yêu cầu → sửa gói → mở lại hàng đợi (mục 6.11). |
| 16 | Thống kê (admin) | Tổng số hội viên, doanh thu tổng; số hội viên, lượt mua và doanh thu theo từng gói; doanh thu và số lượt mua của một tháng do admin chọn (mặc định tháng hiện tại, từ năm 2000, không chọn được tháng sau tháng hiện tại). |

### 2.3. Bảng phân quyền

| Chức năng | Admin | Nhân viên | Hội viên |
| --- | --- | --- | --- |
| Thêm, xóa, sửa thông tin khách | Có | Có | Không |
| Thống kê đăng ký theo khoảng ngày | Có | Có | Không |
| Danh sách thẻ sắp hết hạn | Có | Có | Không |
| Gia hạn thẻ | Xử lý trực tiếp | Xử lý trực tiếp | Gửi yêu cầu |
| Duyệt yêu cầu gia hạn | Có | Có | Không |
| Xem danh sách bài tập | Có | Có | Không |
| Thêm, sửa, xóa bài tập | Có | Không | Không |
| Xem thông tin khách | Của mọi khách | Của mọi khách | Chỉ của mình |
| Hiển thị toàn bộ khách hàng | Có | Có | Không |
| Quản lý tài khoản nhân viên, admin | Có | Không | Không |
| Quản lý gói tập | Có | Không | Không |
| Đóng, mở hàng đợi gia hạn | Có | Không | Không |
| Thống kê hội viên, gói, doanh thu | Có | Không | Không |
| Gợi ý bài tập trong S phút | Có | Có | Có |
| Đổi mật khẩu | Có | Có | Có |

Quyền được kiểm tra trong phần xử lý (core), không chỉ ẩn nút: mỗi hàm quản trị nhận `actorID` của người đang thao tác và trả lỗi không đủ quyền nếu người đó không phải admin đang hoạt động. Ngoại lệ: `GetMonthlyRevenue(month, year)` chỉ đọc và không nhận `actorID`, nên nơi gọi (menu và trang Thống kê) kiểm tra quyền admin trước.

## 3. Sơ đồ tổng quan hệ thống

```text
                 Đăng nhập, phân quyền (unordered_map accounts)
                                    │
          ┌─────────────────────────┴──────────────────────────┐
 Menu admin / nhân viên (admin thêm: tài khoản,       Menu hội viên: xem cá nhân, xin gia hạn, gợi ý bài tập
 gói tập, bài tập, thống kê)
          │
 ┌────────────────────┬──────────────────────────────────┬─────────────────────────┐
 Quản lý khách hàng    Quản lý thẻ tập                      Gợi ý bài tập
 Thêm, xóa, sửa,       Gia hạn, truy vấn, cảnh báo,          Tối đa calo trong S phút
 tra cứu               duyệt yêu cầu
 │                     │                                     │
 unordered_map         Min-heap (priority_queue)             Quy hoạch động (Knapsack)
 key = customerID      Duyệt yêu cầu gia hạn: queue
 │                     │                                     │
 └── File lưu trữ: customers.txt, accounts.txt, staffs.txt, gym_packages.txt, exercises.txt,
                   transactions.txt,
                   renew_requests.txt, prefix_sum.txt, counters.txt, settings.txt ──┘
```

## 4. Thiết kế dữ liệu

### 4.1. Khách hàng

Lưu trong `unordered_map` với key là `customerID` (string, ví dụ "KH000001", hệ thống tự sinh). SĐT là thông tin phụ, có thể để trống.

```cpp
struct Customer {
    string customerID;   // key, ví dụ "KH000001"
    string name;
    string phone;
    string registerDate; // ngày đăng ký, dạng d_m_y
    string expiryDate;   // ngày hết hạn thẻ, dạng d_m_y
};
unordered_map<string, Customer> customers;
```

### 4.2. Nhân viên

```cpp
struct Staff {
    string staffID;      // key, ví dụ "NV001"
    string name;
};
unordered_map<string, Staff> staffs;   // key = staffID
```

### 4.3. Phân quyền đăng nhập

```cpp
enum class Role { STAFF, MEMBER, ADMIN };
struct Account {
    string username;     // staffID, customerID hoặc tên do admin đặt
    string password;     // mật khẩu dạng chuỗi thường
    Role role;
    bool locked;         // tài khoản bị khóa không đăng nhập được
};
unordered_map<string, Account> accounts;   // key = username
```

### 4.4. Bài tập thể lực

```cpp
struct Exercise {
    string name;
    double MET;          // mức tiêu hao năng lượng
    double hours;        // thời lượng buổi tập (giờ)
};
vector<Exercise> exercises;
```

### 4.5. Gói tập và hàng đợi yêu cầu gia hạn

```cpp
struct GymPackage {
    string ID;           // mã gói, ví dụ "1M", "3M"
    string name;         // tên gói tập
    int durationDays;    // số ngày của gói
    int price;           // giá (VNĐ)
};
unordered_map<string, GymPackage> gymPackages;   // key = ID gói
unordered_map<string, string> renewRequests;      // key = customerID, value = gymPackageID
queue<string> renewQueue;                         // customerID theo thứ tự gửi
// yêu cầu gia hạn chờ duyệt: map chặn gửi trùng, queue giữ thứ tự gửi
bool renewQueueOpen = true;                       // false: tạm dừng mọi giao dịch mua gói mới (6.11)
```

- Mỗi gói có sẵn `durationDays`, nên yêu cầu gia hạn chỉ cần customerID và mã gói. Khi duyệt: hạn mới = max(hạn cũ, hôm nay) + durationDays. Gói tập đọc từ `gym_packages.txt` (khoảng 4 gói: 1, 3, 6, 12 tháng).
- Mã khách hàng và mã nhân viên tự sinh theo bộ đếm (KH000001, KH000002, ...; NV001, NV002, ...). Hai bộ đếm được lưu trong `counters.txt` để không sinh trùng mã sau khi khởi động lại.
- Ngày tháng (registerDate, expiryDate) lưu dạng chuỗi `d_m_y`, ví dụ "9_12_2026". Khi so sánh hoặc cộng ngày thì đổi sang số ngày kể từ 1_1_2000 bằng `ConvertToDays`, đổi ngược bằng `ToDateString` (mục 6.1).

### 4.6. Lịch sử mua gói (giao dịch)

```cpp
struct Transaction {
    string date;          // ngày mua, dạng d_m_y
    string customerID;
    string gymPackageID;
    int price;            // giá tại thời điểm mua
};
vector<Transaction> transactions;   // theo thứ tự mua, lưu trong transactions.txt
```

- Mỗi lần mua gói (đăng ký mới, gia hạn trực tiếp, duyệt yêu cầu) ghi một dòng. Đây là dữ liệu lịch sử: đổi giá gói, xóa gói hay xóa khách không làm thay đổi các dòng đã ghi.

**Ghi chú sơ đồ ER**

- **ACCOUNT – STAFF và ACCOUNT – CUSTOMER (1 – 0..1):** mỗi nhân viên, admin và khách hàng có đúng một tài khoản; mỗi tài khoản thuộc đúng một người trong `staffs` (vai trò STAFF hoặc ADMIN) hoặc một khách hàng, phân biệt bằng `role`. `username` vừa là khóa chính của ACCOUNT vừa là khóa ngoại tới `staffID` hoặc `customerID`.
- **CUSTOMER – RENEW_REQUEST (1 – 0..1):** hệ thống chỉ lưu yêu cầu đang chờ duyệt, mỗi khách tối đa một yêu cầu (`renewRequests` dùng `customerID` làm key, kiểm tra trùng bằng `renewRequests.count(customerID)`). Vì vậy `customerID` vừa là khóa chính vừa là khóa ngoại của RENEW_REQUEST. Yêu cầu bị xóa khi được duyệt hoặc từ chối, hệ thống không lưu lịch sử; sau đó khách có thể gửi yêu cầu mới.
- **GYM_PACKAGE – RENEW_REQUEST (1 – 0..\*):** nhiều yêu cầu có thể cùng chọn một gói.
- **CUSTOMER – TRANSACTION (1 – 0..\*)** và **GYM_PACKAGE – TRANSACTION (1 – 0..\*):** mỗi giao dịch ghi một khách mua một gói. Khách hoặc gói bị xóa thì giao dịch vẫn giữ lại.

## 5. Cấu trúc dữ liệu và giải thuật cho từng chức năng

| Chức năng | Cách thực hiện | Độ phức tạp | Ghi chú |
| --- | --- | --- | --- |
| Đăng nhập, phân quyền | unordered_map tài khoản; so sánh mật khẩu nhập với Account.password, kiểm tra cờ khóa; chọn menu theo Role. | O(1) trung bình | Hội viên chỉ truy cập dữ liệu của chính mình |
| Thêm, xóa, sửa, tìm theo mã khách hàng | unordered_map, key là customerID (tự sinh, không đổi). Sửa SĐT chỉ sửa một trường, không xóa rồi chèn lại. | O(1) trung bình | |
| Đếm khách đăng ký từ A đến B | Mảng prefixSum, kết quả prefixSum[B] – prefixSum[A-1] | O(1) | prefixSum lưu trong prefix_sum.txt; thêm khách mới cập nhật O(1) |
| Thẻ sắp hết hạn | Min-heap theo số ngày hết hạn (đổi d_m_y sang số nguyên bằng ConvertToDays); lấy gốc ra đến khi hạn > T + 7 (T = hôm nay). Hạn < T: đã hết hạn, lấy ra và loại luôn. Hạn từ T đến T + 7: sắp hết hạn. | O((e + k) log n) | e: số thẻ đã hết hạn bị loại ở lần này (mỗi thẻ chỉ bị loại một lần), k: số thẻ sắp hết hạn |
| Gia hạn thẻ | RenewPackage: đổi expiryDate sang số ngày, cộng durationDays, đổi lại chuỗi, đẩy phần tử mới vào heap. | O(log n) | Cộng từ hạn cũ nếu còn hiệu lực, từ hôm nay nếu đã hết |
| Yêu cầu gia hạn của hội viên | Map renewRequests (customerID → mã gói) kết hợp queue renewQueue: hội viên gửi vào, nhân viên duyệt theo thứ tự gửi. Nhân viên xem trước bằng PeekNextRequest (không lấy ra) rồi duyệt bằng ProcessNextRequest. | O(1) | Tránh gửi trùng yêu cầu |
| Gợi ý bài tập trong S phút | Quy hoạch động | O(n × sMinutes) | Có truy vết để in tối đa 10 tổ hợp cùng tối ưu; calo và thời lượng bài tập được tính, làm tròn rồi đổi sang phút trước khi giải; S nhập thẳng bằng phút (mục 6.3) |
| Quản lý tài khoản | Thêm, khóa, xóa trên unordered_map accounts và staffs; đếm admin đang hoạt động trước khi khóa, xóa. | O(1) thêm; O(a) khóa, xóa; O(a log a) liệt kê | a: số tài khoản |
| Quản lý gói tập | unordered_map gymPackages; trước khi xóa duyệt yêu cầu chờ và gói hiện tại của hội viên còn hạn. | O(1) thêm, sửa; O(r + g + n) xóa | g: số giao dịch, r: số yêu cầu chờ, n: số khách |
| Thống kê | Duyệt transactions một lần (lượt mua, doanh thu, gói gần nhất của mỗi khách), rồi duyệt customers một lần. | O(g log p + n log p) | p: số gói |
| Doanh thu theo tháng | GetMonthlyRevenue: duyệt transactions, cộng các giao dịch cùng tháng, cùng năm. | O(g) | g: số giao dịch |
| Gói tập hiện tại của hội viên | GetCurrentPackage: duyệt transactions tìm giao dịch gần nhất của khách, rồi tra gymPackages. | O(g) | Mục 6.10 |

## 6. Chi tiết các thuật toán chính

### 6.1. Cảnh báo thẻ sắp hết hạn bằng min-heap

- expiryDate là chuỗi `d_m_y` nên không so sánh trực tiếp được với T + 7. Khi đưa vào heap, chuỗi được đổi sang số ngày kể từ 1_1_2000 bằng `ConvertToDays` (cùng quy ước với 6.2).
- Mỗi phần tử heap là cặp (expiryDays, customerID); khóa là số nguyên expiryDays. Heap là `priority_queue` với `greater`, nên gốc là khách hết hạn sớm nhất.
- T = ConvertToDays(hôm nay). Lặp: nếu gốc có expiryDays <= T + 7 thì lấy ra và phân loại, ngược lại dừng. expiryDays < T: đã hết hạn, bỏ qua và không đẩy lại. T <= expiryDays <= T + 7: sắp hết hạn, in kèm số ngày còn lại expiryDays - T.
- Thẻ đã hết hạn chỉ bị lấy ra một lần rồi bị loại khỏi heap, nên không làm chậm các truy vấn sau (tốn O(e log n) một lần). Khách đó vẫn còn trong customers; khi gia hạn, RenewPackage đẩy phần tử mới vào heap nên khách lại được theo dõi. Khi khởi động lại, heap dựng lại từ customers nên thẻ đã hết hạn bị loại lại ở lần truy vấn đầu.
- Lazy deletion: khi lấy ra, so expiryDays trong heap với ConvertToDays(customers[customerID].expiryDate); nếu khác hoặc khách không còn tồn tại thì loại bỏ.
- Sau khi in, các phần tử hợp lệ được đưa lại vào heap. Khi gia hạn, RenewPackage chỉ cần đẩy thêm phần tử mới; khi xóa khách không cần sửa heap. Khi khởi động, heap dựng lại từ customers trong O(n log n).
- `ToDateString` là hàm ngược của `ConvertToDays`. `ConvertToDays` trả về -1 nếu năm nhỏ hơn 2000, để mục 6.2 nhận biết ngày không hợp lệ.
- Khi thêm khách mới, expiryDate ban đầu bằng registerDate rồi AddCustomer gọi RenewPackage, nên phần tử của khách được đẩy vào heap ngay (mục 6.7).

```cpp
bool IsLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int DaysInMonth(int m, int y) {
    static const int dm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && IsLeap(y)) ? 29 : dm[m - 1];
}

int ConvertToDays(const string& date) { // "d_m_y" -> số ngày kể từ 1_1_2000
    int d, m, y;
    sscanf(date.c_str(), "%d_%d_%d", &d, &m, &y);
    if (y < 2000) return -1;            // trước ngày thành lập: không hợp lệ
    int days = 0;
    for (int i = 2000; i < y; i++) days += IsLeap(i) ? 366 : 365;
    for (int i = 1; i < m; i++) days += DaysInMonth(i, y);
    return days + d - 1;
}

string ToDateString(int days) {         // số ngày kể từ 1_1_2000 -> "d_m_y"
    int y = 2000;
    while (days >= (IsLeap(y) ? 366 : 365)) { days -= IsLeap(y) ? 366 : 365; y++; }
    int m = 1;
    while (days >= DaysInMonth(m, y)) { days -= DaysInMonth(m, y); m++; }
    return to_string(days + 1) + "_" + to_string(m) + "_" + to_string(y);
}

priority_queue<pair<int, string>, vector<pair<int, string>>,
               greater<pair<int, string>>> expiryHeap;
// 1 phần tử pair<int, string> là (expiryDays, customerID)

int T = ConvertToDays(today);
vector<pair<int, string>> keep;
while (!expiryHeap.empty() && expiryHeap.top().first <= T + 7) {
    auto [days, id] = expiryHeap.top(); expiryHeap.pop();
    auto it = customers.find(id);
    if (it == customers.end() || ConvertToDays(it->second.expiryDate) != days)
        continue;                        // khách đã bị xóa hoặc đã gia hạn
    if (days < T) continue;              // đã hết hạn: bỏ khỏi heap
    PrintSoon(it->second, days - T);     // sắp hết hạn, còn days - T ngày
    keep.push_back({days, id});
}
for (auto& e : keep) expiryHeap.push(e);
```

### 6.2. Đếm khách đăng ký trong khoảng ngày A và B

- prefixSum[i] là tổng số khách đã đăng ký từ ngày thành lập 1_1_2000 đến hết ngày thứ i (i là số ngày kể từ ngày thành lập).
- Đổi A, B sang số ngày bằng `ConvertToDays` (dùng chung với 6.1).
- Số khách trong [A, B] = prefixSum[B] – prefixSum[A-1]; nếu A là ngày đầu thì kết quả là prefixSum[B].
- prefixSum lưu trong `prefix_sum.txt`: đọc khi khởi động, ghi khi thoát. Khi khởi động, mảng được kéo dài đến hôm nay bằng cách sao chép giá trị cuối (những ngày chương trình không chạy thì không có khách mới).
- Khi có khách mới, hôm nay luôn là phần tử cuối của mảng nên chỉ cần prefixSum[hôm nay]++, O(1).
- Xóa khách không làm thay đổi mảng, vì đăng ký là dữ liệu lịch sử.
- Kiểm tra ngày: A trước 1_1_2000 thì in "Ngày bắt đầu không hợp lệ"; B sau hôm nay thì in "Ngày kết thúc chỉ được tính đến ngày hôm nay"; sai cả hai thì in cả hai dòng. A và B đều hợp lệ nhưng A sau B thì in "Ngày nhập vào không hợp lệ". Có ngày không hợp lệ thì không tính kết quả.

```cpp
vector<int> prefixSum; // prefixSum[i] = số khách đăng ký từ 1_1_2000 đến hết ngày thứ i

void ExtendPrefixSum(int T) {           // kéo dài mảng đến ngày hôm nay T
    while ((int)prefixSum.size() <= T)
        prefixSum.push_back(prefixSum.empty() ? 0 : prefixSum.back());
}

void AddRegistration() {                // có khách mới mua thẻ hôm nay
    int T = ConvertToDays(today);
    ExtendPrefixSum(T);
    prefixSum[T]++;                    // O(1): hôm nay luôn là phần tử cuối
}

int CountRegistered(const string& A, const string& B) { // -1 nếu ngày không hợp lệ
    int a = ConvertToDays(A), b = ConvertToDays(B), T = ConvertToDays(today);
    bool invalid = false;
    if (a < 0) { cout << "Ngày bắt đầu không hợp lệ\n"; invalid = true; }
    if (b > T) { cout << "Ngày kết thúc chỉ được tính đến ngày hôm nay\n"; invalid = true; }
    if (!invalid && a > b) { cout << "Ngày nhập vào không hợp lệ\n"; invalid = true; }
    if (invalid) return -1;
    ExtendPrefixSum(T);
    return prefixSum[b] - (a == 0 ? 0 : prefixSum[a - 1]);
}
```

### 6.3. Chọn bài tập đốt nhiều calo nhất trong S phút

Giả định: mỗi bài chỉ tập một lần trong buổi, tổng thời lượng không vượt quá S phút.

- Cân nặng w (kg) do người dùng nhập mỗi lần xin gợi ý (không lưu trong Customer). Exercise vẫn lưu hours kiểu double.
- Với mỗi bài i: c_i = round(MET_i × w × hours_i), làm tròn thành số nguyên.
- Đổi thời lượng bài tập sang phút: t_i = round(hours_i × 60). S do người dùng nhập thẳng bằng phút (số nguyên từ 1 đến 1440), nên sMinutes = S, không cần làm tròn.
- Sau tiền xử lý, giải ba lô 0/1 với trọng lượng t_i, giá trị c_i, sức chứa sMinutes.

```text
dp[i][t] = số calo lớn nhất khi chỉ dùng i bài đầu, tổng thời lượng không quá t phút
dp[0][t] = 0
Với mỗi bài i = 1..n (thời lượng t_i phút, calo c_i), với t = 0..S:
    dp[i][t] = dp[i-1][t]                                    // không tập bài i
    nếu t >= t_i: dp[i][t] = max(dp[i][t], dp[i-1][t - t_i] + c_i)   // tập bài i
Kết quả: dp[n][S]. Nếu dp[n][S] = 0 thì không có tổ hợp nào.
```

**Truy vết nhiều tổ hợp.** Có thể có nhiều tập bài khác nhau cùng đạt dp[n][S], nên truy vết bằng đệ quy quay lui, bắt đầu từ (i, t) = (n, S):

```text
TimCacToHop(i, t):
    nếu đã có 10 tổ hợp: dừng
    nếu i = 0: lưu tổ hợp đang xây, dừng
    nếu dp[i][t] = dp[i-1][t]:                               // nhánh 1: không chọn bài i
        TimCacToHop(i-1, t)
    nếu c_i > 0 và t >= t_i và dp[i][t] = dp[i-1][t - t_i] + c_i:   // nhánh 2: chọn bài i
        thêm i vào tổ hợp; TimCacToHop(i-1, t - t_i); bỏ i ra
```

- Khi cả hai điều kiện cùng đúng thì đi cả hai nhánh, nhờ vậy tìm được các tổ hợp khác nhau cùng tối ưu. Ví dụ Kettlebell (15', 147 kcal), Burpee (15', 147 kcal), Running (30', 294 kcal), S = 45: hai tổ hợp Kettlebell + Running và Burpee + Running, đều 441 kcal.
- Điều kiện c_i > 0 ở nhánh 2: calo được làm tròn nên bài rất nhẹ và rất ngắn có thể có c_i = 0. Thêm bài đó không đổi tổng calo, đẳng thức dp vẫn đúng, nên nếu không chặn thì {Running} và {Running + bài 0 kcal} bị tính là hai tổ hợp tối ưu khác nhau.
- Mọi ô dp thỏa ít nhất một trong hai điều kiện (khi c_i = 0 thì dp[i][t] = dp[i-1][t], luôn đi được nhánh 1) nên mỗi nhánh đã đi đều dẫn tới một tổ hợp, không có nhánh cụt.
- Số tổ hợp tối ưu có thể tăng theo hàm tổ hợp (12 bài giống hệt nhau, vừa 3 bài: 220 tổ hợp), nên chỉ lấy **tối đa 10 tổ hợp**. Chi phí truy vết O(10 × n).
- Bảng dp là mảng tĩnh `dp[101][1441]`, nên hệ thống cho phép **tối đa 100 bài tập**.
- Kết quả hiển thị từng tổ hợp một; console gõ `k`, giao diện Qt bấm "Hiển thị kết quả khác" để xem tổ hợp tiếp theo (vòng lại từ đầu).

### 6.4. Đăng nhập và phân quyền

- Người dùng nhập mã hoặc tên đăng nhập và mật khẩu (`CheckLogin`). Đúng mật khẩu nhưng tài khoản bị khóa thì báo đã bị khóa; sai mật khẩu chỉ báo sai, để người lạ không dò được trạng thái. Thành công thì theo Role: nhân viên và admin vào StaffMenu (admin có thêm mục quản trị), hội viên vào MemberMenu.
- MemberMenu chỉ nhận customerID của người đăng nhập làm tham số, nên hội viên không có đường nào xem hay sửa dữ liệu người khác.
- Mật khẩu lưu dạng chuỗi thường trong Account.password, so sánh trực tiếp khi đăng nhập.
- Khi thêm khách mới, hệ thống tự sinh customerID và tạo tài khoản với mật khẩu mặc định (trùng customerID). Hội viên không có SĐT vẫn đăng nhập bình thường.
- Khi khởi động, nếu không còn tài khoản admin nào thì tạo `admin` / `admin123`; dữ liệu hoàn toàn mới còn tạo sẵn nhân viên NV001.
- `accounts.txt` mỗi dòng `username|password|ADMIN/STAFF/MEMBER|ACTIVE/LOCKED`. File kiểu cũ (3 trường) vẫn đọc được, tài khoản cũ không bị khóa.

### 6.5. Hàng đợi yêu cầu gia hạn

- Hội viên chọn "Xin gia hạn" và chọn một gói trong gymPackages. Yêu cầu lưu vào renewRequests (customerID → mã gói) và customerID được đẩy vào renewQueue. Kiểm tra trùng bằng `renewRequests.count(customerID)`: đã có yêu cầu chờ duyệt thì không nhận thêm.
- Nhân viên chọn "Duyệt yêu cầu": chương trình gọi PeekNextRequest để xem yêu cầu đầu hàng đợi (customerID, mã gói) mà không lấy ra, đồng thời kiểm tra khách còn tồn tại. Nhân viên xem rồi chọn đồng ý hoặc từ chối, chương trình gọi ProcessNextRequest(approve) (6.6). Khách đã bị xóa thì yêu cầu chỉ có thể bị bỏ.
- Khi thoát, yêu cầu chưa duyệt được ghi ra file, mỗi dòng `customerID|gymPackageID` theo thứ tự trong queue. Khi khởi động, đọc từng dòng và đẩy vào cả map lẫn queue.
- Admin có thể đóng hàng đợi để tạm ngừng nhận yêu cầu mới (6.11).

### 6.6. Hàm gia hạn gói gym (RenewPackage)

RenewPackage là hàm cốt lõi của chức năng gia hạn. Phần gia hạn thật sự nằm trong hàm nội bộ ApplyRenewal: RenewPackage (gia hạn trực tiếp, khách mới) kiểm tra hàng đợi đang mở rồi gọi nó; ProcessNextRequest gọi thẳng nó sau khi lấy một customerID ra khỏi renewQueue, nên yêu cầu cũ vẫn duyệt được khi hàng đợi đã đóng. Trả về true nếu gia hạn thành công.

- Khách hoặc gói không tồn tại (ví dụ khách đã bị xóa sau khi gửi yêu cầu) thì trả về false, không thay đổi gì.
- Mốc = max(hạn cũ, hôm nay): thẻ còn hiệu lực thì cộng nối tiếp, đã hết hạn thì tính từ hôm nay.
- Hạn mới = mốc + durationDays; đổi lại chuỗi bằng ToDateString, ghi vào expiryDate.
- Đẩy (hạn mới, customerID) vào min-heap ở 6.1.
- Ghi một Transaction (hôm nay, khách, gói, giá hiện tại) vào lịch sử mua (4.6).
- PeekNextRequest(customerID, gymPackageID) trả trạng thái yêu cầu đầu hàng đợi (rỗng, khách đã bị xóa, hoặc hợp lệ) mà không lấy ra. ProcessNextRequest(approve) lấy yêu cầu ra và xóa customerID khỏi renewRequests trong cả hai trường hợp; approve = false thì dừng ở đó; approve = true thì kiểm tra khách chưa bị xóa rồi mới gọi ApplyRenewal. Trả true chỉ khi đã gia hạn thành công.

```cpp
bool ApplyRenewal(const string& customerID, const string& gymPackageID) { // nội bộ renewal.cpp
    auto cit = customers.find(customerID);
    auto pit = gymPackages.find(gymPackageID);
    if (cit == customers.end() || pit == gymPackages.end()) return false;
    Customer& c = cit->second;
    int base = max(ConvertToDays(c.expiryDate), ConvertToDays(today));
    int newExpiry = base + pit->second.durationDays;
    c.expiryDate = ToDateString(newExpiry);
    expiryHeap.push({newExpiry, customerID});
    transactions.push_back({today, customerID, gymPackageID, pit->second.price});
    return true;
}

bool RenewPackage(const string& customerID, const string& gymPackageID) {
    return renewQueueOpen && ApplyRenewal(customerID, gymPackageID);
}

enum class RequestStatus { EMPTY, CUSTOMER_DELETED, OK };

RequestStatus PeekNextRequest(string& customerID, string& gymPackageID) { // xem, không lấy ra
    if (renewQueue.empty()) return RequestStatus::EMPTY;
    customerID = renewQueue.front();
    gymPackageID = renewRequests[customerID];
    if (!customers.count(customerID)) return RequestStatus::CUSTOMER_DELETED;
    return RequestStatus::OK;
}

bool ProcessNextRequest(bool approve) { // nhân viên duyệt
    if (renewQueue.empty()) return false;
    string customerID = renewQueue.front();
    renewQueue.pop();
    string gymPackageID = renewRequests[customerID];
    renewRequests.erase(customerID);                  // cả hai trường hợp đều xóa khỏi map
    if (!approve) return false;                       // từ chối: chỉ bỏ yêu cầu
    if (!customers.count(customerID)) return false;   // khách đã bị xóa
    return ApplyRenewal(customerID, gymPackageID);    // được cả khi hàng đợi đã đóng
}
```

### 6.7. Thêm khách hàng mới (AddCustomer)

- Nhân viên nhập họ tên, SĐT và chọn gói tập. Gói không tồn tại, hoặc hàng đợi gia hạn đang đóng (6.11), thì không tạo khách.
- customerID do GenerateCustomerID sinh từ bộ đếm customerCounter (lưu trong counters.txt), dạng KH000001, KH000002, ...
- Khách được tạo với registerDate là hôm nay và expiryDate = registerDate; sau đó gọi RenewPackage với gói đã chọn để tính hạn và đẩy phần tử của khách vào min-heap. Nhờ vậy ngày hết hạn luôn do một hàm duy nhất tính và expiryDate không bao giờ rỗng khi ConvertToDays đọc.
- Tạo tài khoản hội viên với username là customerID, mật khẩu mặc định trùng customerID (6.4).
- Gọi AddRegistration để tăng prefixSum của hôm nay (6.2).

```cpp
int customerCounter = 0; // lưu trong counters.txt

string GenerateCustomerID() {
    char buf[16];
    snprintf(buf, sizeof(buf), "KH%06d", ++customerCounter);
    return buf;
}

bool AddCustomer(const string& name, const string& phone, const string& gymPackageID) {
    if (!renewQueueOpen) return false;                  // hàng đợi đang đóng (6.11)
    if (!gymPackages.count(gymPackageID)) return false; // gói không tồn tại
    string id = GenerateCustomerID();
    customers[id] = {id, name, phone, today, today};       // expiryDate = registerDate
    accounts[id] = {id, id, Role::MEMBER};                 // mật khẩu mặc định = customerID
    RenewPackage(id, gymPackageID);                      // tính hạn thẻ, đẩy vào heap
    AddRegistration();                                     // prefixSum[hôm nay]++
    return true;
}
```

### 6.8. Quản lý tài khoản và gói tập (admin)

- Mọi hàm quản trị trả `AdminError`; khác `OK` thì không thay đổi gì. `AdminErrorText` đổi mã lỗi thành câu tiếng Việt, console và giao diện Qt dùng chung.
- Thêm tài khoản: mật khẩu ban đầu bằng tên đăng nhập. Nhân viên để trống tên đăng nhập thì được cấp mã NVxxx; admin phải nhập. Tên tự nhập không có khoảng trắng và không được có dạng KH<số> hoặc NV<số> (trùng mã tự cấp).
- Khóa hoặc xóa: xét "admin cuối cùng đang hoạt động" trước, rồi mới xét "chính mình". Người gọi luôn là admin đang hoạt động, nên sau mọi thao tác vẫn còn ít nhất một admin đăng nhập được.
- Xóa gói: bị chặn nếu còn yêu cầu chờ duyệt chọn gói đó, hoặc có khách còn hạn mà lần mua gần nhất là gói đó.
- Sửa gói: đổi thời hạn hoặc giá bị chặn (`PACKAGE_IN_REQUEST`) nếu còn yêu cầu chờ duyệt chọn gói đó, vì khách đã xin theo thời hạn và giá cũ. Thông báo nêu số yêu cầu đang chờ. Chỉ đổi tên thì vẫn được. Quy trình đổi giá ở mục 6.11.

### 6.9. Thống kê và cách tính doanh thu (admin)

- **Doanh thu** = tổng `price` của các giao dịch. Giá lưu tại thời điểm mua, nên đổi giá gói không làm đổi doanh thu cũ; xóa khách không làm giảm doanh thu. Dữ liệu có từ trước khi lưu lịch sử thì doanh thu bắt đầu từ 0.
- **Doanh thu theo tháng:** `GetMonthlyRevenue(month, year)` cộng `price` và đếm các giao dịch có đúng tháng, năm đó; tháng không có giao dịch thì cả hai bằng 0. `IsValidRevenueMonth` chỉ nhận tháng 1–12, từ năm 2000 đến tháng hiện tại. Giao diện Qt chỉ liệt kê các tháng hợp lệ; console nhập sai thì hỏi lại, nhập 0 để quay lại.
- **Hội viên:** tổng số hội viên gồm cả người đã hết hạn.
- **Gói của một hội viên** = gói của lần mua gần nhất. Khách không có giao dịch nào được gom vào dòng "Chưa rõ"; gói đã xóa nhưng còn giao dịch hiện là "(đã xóa)".

```cpp
for (const Transaction& t : transactions) {        // lượt mua và doanh thu theo gói
    byID[t.gymPackageID].sales++;
    byID[t.gymPackageID].revenue += t.price;
    totalRevenue += t.price;
}
auto current = CurrentPackageIDs();                // customerID -> gói của lần mua gần nhất
for (const auto& kv : customers) {
    totalMembers++;
    byID[current[kv.first]].members++;             // dòng "Chưa rõ" xử lý riêng
}

MonthlyRevenue GetMonthlyRevenue(int month, int year) {
    MonthlyRevenue result;                         // revenue = 0, sales = 0
    for (const Transaction& t : transactions) {
        int m, y;
        if (!ParseMonth(t.date, m, y) || m != month || y != year) continue;
        result.revenue += t.price;
        result.sales++;
    }
    return result;
}
```

### 6.10. Gói tập hiện tại của hội viên

- Gói hiện tại = gói trong giao dịch mua gần nhất của khách. `GetCurrentPackage(customerID)` so ngày bằng `ConvertToDays`; hai giao dịch cùng ngày thì giao dịch ghi sau là gần nhất.
- Hiện bốn dòng ngay dưới "Ngày hết hạn": gói tập hiện tại, thời hạn gói (số ngày), ngày mua gần nhất, giá đã trả. Giá là giá lúc mua; thời hạn là thời hạn hiện nay của gói, vì giao dịch không lưu thời hạn.
- Thẻ đã hết hạn: vẫn hiện tên gói, thêm "(đã hết hạn)".
- Khách không có giao dịch nào (dữ liệu cũ): cả bốn dòng là "Chưa rõ".
- Gói đã bị admin xóa: tên gói là "Chưa rõ (mã gói X)" với mã lấy từ giao dịch, thời hạn là "Chưa rõ"; ngày mua và giá vẫn hiện.

### 6.11. Đóng, mở hàng đợi gia hạn (admin)

Trạng thái `renewQueueOpen` là MỞ (mặc định) hoặc ĐÓNG. Chỉ admin đổi được, bằng `SetRenewQueueOpen(actorID, open)`. Trạng thái lưu trong `settings.txt` (`renewQueue|OPEN` hoặc `renewQueue|CLOSED`) nên giữ nguyên sau khi khởi động lại; dữ liệu cũ không có file này thì coi là MỞ.

**Quy trình đổi thời hạn hoặc giá của gói:** đóng hàng đợi → duyệt hoặc từ chối hết yêu cầu đang chờ → sửa gói → mở lại hàng đợi.

| Thao tác | Khi hàng đợi đóng |
| --- | --- |
| Hội viên gửi yêu cầu gia hạn | Bị chặn: "Phòng gym tạm ngừng nhận yêu cầu gia hạn, vui lòng thử lại sau" |
| Nhân viên, admin gia hạn trực tiếp | Bị chặn: "Hàng đợi đang đóng để cập nhật gói tập, tạm thời không gia hạn được." |
| Thêm khách hàng mới | Bị chặn: "Hàng đợi đang đóng để cập nhật gói tập, tạm thời không thêm khách hàng mới được." |
| Duyệt, từ chối yêu cầu đã gửi | Vẫn làm được |

- Việc chặn nằm trong core (`SendRenewRequest`, `RenewPackage`, `CreateCustomer`), không chỉ ẩn nút; bị chặn thì không ghi giao dịch và không đổi dữ liệu.
- Mỗi lần admin đăng nhập khi hàng đợi đang đóng, chương trình nhắc mở lại: Qt hiện hộp thoại và dải nhắc màu đỏ phía trên mọi trang, console in ra trước menu. Nhân viên thấy dải thông báo (Qt) hoặc dòng thông báo (console).
- Qt: khung "Hàng đợi: Đang mở / Đã đóng (N yêu cầu chờ)" kèm nút Đóng / Mở (có xác nhận) ở trang Gói tập và trang Duyệt yêu cầu của admin. Console: mục 16 của menu quản trị.

## 7. Nguồn dữ liệu tham khảo

- Bài tập thể lực: Compendium of Physical Activities, Kaggle.
- Dữ liệu khách hàng: dùng AI sinh ngẫu nhiên theo định dạng cho trước.
