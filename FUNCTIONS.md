<!-- Chuyển từ file Gym_app_cấu_trúc_dữ_liệu_và_hàm_cần_code.docx, giữ nguyên nội dung -->

# Gym app: cấu trúc dữ liệu và hàm cần code

Tài liệu này gom mọi cấu trúc dữ liệu (kèm mục đích) và mọi hàm cần tự
code của app quản lý phòng gym C++ console, chia thành 12 nhóm hàm
(nhóm 1–9 của bản đầu, nhóm 10–12 thêm cho vai trò quản trị viên) để
code lần lượt.

## Cấu trúc dữ liệu

| Tên                           | Kiểu / nội dung                                                                                        | Mục đích                                                                                      |
|-------------------------------|--------------------------------------------------------------------------------------------------------|-----------------------------------------------------------------------------------------------|
| Customer                      | struct {customerID, name, phone, registerDate, expiryDate} (cả 5 trường là string)                     | Một hội viên. phone có thể rỗng. expiryDate do RenewPackage tính, không nhập tay              |
| Staff                         | struct {staffID, name}                                                                                 | Một nhân viên hoặc admin (phân biệt bằng Account.role)                                        |
| Role                          | enum class {STAFF, MEMBER, ADMIN}                                                                      | Phân quyền khi đăng nhập. ADMIN làm được mọi việc của STAFF                                   |
| Account                       | struct {username, password, role, locked}. Mật khẩu lưu chuỗi thường                                   | Tài khoản đăng nhập. username là staffID, customerID hoặc tên do admin đặt; locked = bị khóa  |
| Transaction                   | struct {date, customerID, gymPackageID, price}                                                         | Một lần mua gói, giá tại thời điểm mua                                                        |
| LoginResult                   | enum class {OK, WRONG_CREDENTIALS, LOCKED}                                                             | Kết quả đăng nhập                                                                             |
| AdminError                    | enum class {OK, NO_PERMISSION, NOT_FOUND, INVALID_NAME, ...}                                           | Kết quả của các hàm quản trị; khác OK thì dữ liệu không đổi                                   |
| GymPackage                    | struct {ID, name, durationDays (int), price (int)}                                                     | Một gói tập. durationDays là số ngày cộng thêm khi gia hạn                                    |
| Exercise                      | struct {name, MET (double), hours (double)}                                                            | Một bài tập cho bài toán chọn bài đốt nhiều calo trong S giờ                                  |
| RequestStatus                 | enum class {EMPTY, CUSTOMER_DELETED, OK}                                                               | Kết quả khi xem yêu cầu đầu hàng đợi mà không lấy ra                                          |
| customers                     | unordered_map\<string, Customer\>, key = customerID                                                    | Tra cứu, sửa, xóa khách trong O(1) trung bình                                                 |
| staffs                        | unordered_map\<string, Staff\>, key = staffID                                                          | Tra cứu nhân viên theo mã                                                                     |
| accounts                      | unordered_map\<string, Account\>, key = username                                                       | Đăng nhập và phân quyền                                                                       |
| gymPackages                  | unordered_map\<string, GymPackage\>, key = ID                                                          | Kiểm tra gói tồn tại, lấy durationDays khi gia hạn                                            |
| exercises                     | vector\<Exercise\>                                                                                     | Danh sách bài tập, duyệt tuần tự cho knapsack                                                 |
| transactions                  | vector\<Transaction\>                                                                                  | Lịch sử mua theo thứ tự mua, để thống kê và biết gói hội viên đang dùng                       |
| renewRequests                 | unordered_map\<string, string\>, customerID → gymPackageID                                           | Chặn một khách gửi trùng yêu cầu; lấy gói đã xin                                              |
| renewQueue                    | queue\<string\> chứa customerID                                                                        | Giữ thứ tự gửi để duyệt theo hàng đợi. Luôn đồng bộ với renewRequests                         |
| expiryHeap                    | priority_queue\<pair\<int, string\>, vector\<...\>, greater\<...\>\>, phần tử (expiryDays, customerID) | Min-heap lấy khách hết hạn sớm nhất để báo thẻ sắp hết hạn (trong 7 ngày). Dùng lazy deletion |
| renewQueueOpen                | bool, mặc định true                                                                                    | false = hàng đợi gia hạn đang đóng: tạm dừng mọi giao dịch mua gói mới. Đổi bằng SetRenewQueueOpen |
| prefixSum                    | vector\<int\>, prefixSum\[i\] = số khách đăng ký từ 1_1_2000 đến hết ngày thứ i                       | Đếm khách đăng ký từ A đến B trong O(1)                                                       |
| today                         | string d_m_y                                                                                           | Ngày hiện tại, gán một lần khi khởi động                                                      |
| customerCounter, staffCounter | int                                                                                                    | Sinh mã KH000001, NV001... không trùng, kể cả sau khi xóa                                     |

## Quy ước ngày và file lưu trữ

Ngày lưu dạng chuỗi d_m_y, ví dụ 9_12_2026. Để so sánh và cộng ngày, đổi
sang số nguyên là số ngày kể từ 1_1_2000 (ngày 1_1_2000 = 0). Năm trước
2000 là không hợp lệ, ConvertToDays trả về -1.

Mỗi file một bản ghi một dòng, các trường cách nhau bằng '\|' (họ tên,
mật khẩu không được chứa '\|').

| File               | Mỗi dòng                                                      | Nạp vào                     |
|--------------------|---------------------------------------------------------------|-----------------------------|
| customers.txt      | customerID\|name\|phone\|registerDate\|expiryDate             | customers                   |
| staffs.txt         | staffID\|name                                                 | staffs                      |
| accounts.txt       | username\|password\|ADMIN, STAFF hoặc MEMBER\|ACTIVE hoặc LOCKED (file cũ 3 trường vẫn đọc được: không khóa) | accounts |
| gym_packages.txt   | ID\|name\|durationDays\|price (soạn sẵn; admin sửa thì được ghi lại) | gymPackages                |
| transactions.txt   | date\|customerID\|gymPackageID\|price                         | transactions                |
| exercises.txt      | name\|MET\|hours                                              | exercises                   |
| renew_requests.txt | customerID\|gymPackageID, theo đúng thứ tự hàng đợi         | renewRequests và renewQueue |
| prefix_sum.txt     | một số nguyên mỗi dòng                                        | prefixSum                  |
| counters.txt       | customerCounter staffCounter (hai số cách nhau bằng dấu cách) | hai bộ đếm                  |
| settings.txt       | tên\|giá trị; hiện có renewQueue\|OPEN hoặc CLOSED (không có file thì là OPEN) | renewQueueOpen |

expiryHeap không lưu file mà dựng lại từ customers khi khởi động.

## Hàm cần code

### 1. Ngày tháng

| Hàm                                   | Chức năng                                                                                                       |
|---------------------------------------|-----------------------------------------------------------------------------------------------------------------|
| bool IsLeap(int y)                    | Kiểm tra năm nhuận                                                                                              |
| int DaysInMonth(int m, int y)         | Số ngày của tháng m năm y (tháng 2 năm nhuận = 29)                                                              |
| int ConvertToDays(const string& date) | Đổi "d_m_y" thành số ngày kể từ 1_1_2000; trả -1 nếu năm \< 2000                                                |
| string ToDateString(int days)         | Hàm ngược của ConvertToDays: số ngày thành "d_m_y"                                                              |
| string GetToday()                     | Lấy ngày hệ thống (time, localtime), trả về "d_m_y" để gán cho today                                            |
| bool IsValidDate(const string& s)     | Đúng dạng d_m_y, không dư ký tự, tháng 1–12, ngày có thật. Không chặn năm \< 2000 (CountRegistered báo việc đó) |

### 2. Nhập liệu an toàn

| Hàm                       | Chức năng                                                                        |
|---------------------------|----------------------------------------------------------------------------------|
| string ReadLine(prompt, allowCancel = false) | In prompt, đọc cả dòng bằng getline; hết dữ liệu thì exit(0) để không lặp vô hạn. allowCancel = true: thêm gợi ý "(0 = quay lại)" vào prompt, và dòng đúng "0" thì ném InputCancelled |
| int ReadInt(prompt, allowCancel = false)       | Đọc dòng, stoi, phải hết chuỗi; sai thì hỏi lại. allowCancel như ReadLine |
| double ReadDouble(prompt, allowCancel = false) | Tương tự ReadInt với stod |
| string ReadDate(prompt, allowCancel = false)   | Hỏi lại đến khi IsValidDate đúng. allowCancel như ReadLine |
| class InputCancelled                    | Exception ném khi người dùng gõ "0" ở ô nhập có allowCancel. StaffMenu, MemberMenu và Login bắt nó, in "Đã hủy, quay về menu." (Login: về màn hình chính). Ô chọn mục trong menu không dùng allowCancel, "0" ở đó vẫn là đăng xuất/thoát |

### 3. Đọc và ghi file

| Hàm                                  | Chức năng                                                                                                                           |
|--------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------|
| vector\<string\> Split(line, sep)    | Tách dòng theo '\|', giữ cả trường rỗng (ví dụ SDT trống ở cuối dòng)                                                               |
| LoadCustomers, SaveCustomers         | customers.txt ↔ customers                                                                                                           |
| LoadStaffs, SaveStaffs               | staffs.txt ↔ staffs                                                                                                                 |
| LoadAccounts, SaveAccounts           | accounts.txt ↔ accounts (role và trạng thái khóa; nhận cả dòng 3 trường của file cũ)                                                |
| LoadGymPackages, SaveGymPackages     | gym_packages.txt ↔ gymPackages (ghi theo thời hạn tăng dần)                                                                         |
| LoadTransactions, SaveTransactions   | transactions.txt ↔ transactions (giữ thứ tự mua)                                                                                    |
| LoadExercises, SaveExercises         | exercises.txt ↔ exercises                                                                                                           |
| LoadRenewRequests, SaveRenewRequests | renew_requests.txt ↔ renewRequests + renewQueue. Khi lưu duyệt bản sao của queue để không mất hàng đợi                              |
| LoadPrefixSum, SavePrefixSum         | prefix_sum.txt ↔ prefixSum                                                                                                         |
| LoadCounters, SaveCounters           | counters.txt ↔ customerCounter, staffCounter                                                                                        |
| LoadSettings, SaveSettings           | settings.txt ↔ renewQueueOpen. File không có, hoặc dòng sai (kèm cảnh báo), thì hàng đợi MỞ |
| void BuildExpiryHeap()               | Xóa heap cũ, đẩy (ConvertToDays(expiryDate), customerID) của mọi khách: O(n log n)                                                  |
| void LoadAll()                       | Gán today = GetToday(); gọi mọi load; ExtendPrefixSum đến hôm nay; BuildExpiryHeap; EnsureDefaultAccounts (nhóm 10)                 |
| void SaveAll()                       | Gọi mọi save; gọi sau mỗi phiên đăng nhập và khi thoát. Các save ghi bản ghi theo mã tăng dần (customerID, staffID, username, tên bài tập) để lưu hai lần cho ra file giống hệt; renew_requests.txt vẫn ghi theo thứ tự hàng đợi |

### 4. Đăng nhập

| Hàm                                         | Chức năng                                                                  |
|---------------------------------------------|----------------------------------------------------------------------------|
| bool Login(string& username)                | Nhập mã và mật khẩu, gọi CheckLogin; đúng thì trả username qua tham chiếu; bị khóa thì in thông báo riêng |
| LoginResult CheckLogin(username, password, Role& role) | Core. LOCKED chỉ trả về khi mật khẩu đúng; OK thì gán role |
| bool IsAdmin(username)                      | Core. Tài khoản tồn tại, vai trò ADMIN và không bị khóa. Mọi hàm quản trị kiểm tra bằng hàm này |
| bool SetPassword(username, oldPassword, newPassword) | Core. Đổi mật khẩu khi mật khẩu cũ đúng và mật khẩu mới hợp lệ |
| string AdminErrorText(AdminError)           | Core. Câu báo lỗi tiếng Việt dùng chung cho console và Qt |
| bool ChangePassword(const string& username) | Hỏi mật khẩu cũ, nhập mới hai lần, không rỗng và không chứa '\|'           |

### 5. Khách hàng và nhân viên

| Hàm                                                | Chức năng                                                                                                                                                                        |
|----------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| string GenerateCustomerID()                        | Tăng customerCounter, trả "KH" + 6 chữ số (snprintf "KH%06d")                                                                                                                    |
| bool AddCustomer(name, phone, gymPackageID)      | Kiểm tra gói tồn tại (sai thì không tạo gì). Tạo khách với registerDate = expiryDate = today, tạo account (mật khẩu = customerID, MEMBER), gọi RenewPackage, gọi AddRegistration. Trả false nếu họ tên hoặc SĐT chứa '\|', '\r' hoặc '\n', hoặc hàng đợi gia hạn đang đóng |
| string CreateCustomer(name, phone, gymPackageID) | Như AddCustomer nhưng trả customerID của khách mới, "" nếu không tạo được (hàng đợi đang đóng, gói không tồn tại hoặc ký tự cấm); AddCustomer gọi hàm này. Qt dùng để biết mã khách vừa tạo |
| Customer\* FindCustomer(customerID)                | Trả con trỏ, nullptr nếu không có                                                                                                                                                |
| void PrintCustomer(const Customer&)                | In một khách trên một dòng                                                                                                                                                       |
| bool UpdateCustomer(customerID, newName, newPhone) | Sửa tên, SDT; để trống thì giữ nguyên. Trả false nếu họ tên hoặc SĐT chứa '\|', '\r' hoặc '\n' |
| bool SetCustomerInfo(customerID, name, phone) | Ghi đè họ tên và SĐT đúng như truyền vào; SĐT trống nghĩa là xóa SĐT. Trả false, không đổi gì, nếu khách không tồn tại, họ tên trống, hoặc họ tên/SĐT chứa '\|', '\r', '\n' hay đúng bằng "0". Qt dùng ở hộp thoại Sửa (điền sẵn giá trị hiện tại); console vẫn dùng UpdateCustomer |
| bool RemoveCustomer(customerID)                    | Xóa khỏi customers và accounts. Không sửa heap, prefixSum, renewRequests                                                                                                        |
| void ViewMyInfo(customerID)                        | Hội viên xem thông tin, gói tập hiện tại (GetCurrentPackage, nhóm 11: tên gói, thời hạn, ngày mua gần nhất, giá đã trả) và số ngày còn lại của chính mình (hoặc đã hết hạn bao nhiêu ngày) |
| string GenerateStaffID()                           | Tăng staffCounter, trả "NV" + 3 chữ số                                                                                                                                           |
| (tạo tài khoản nhân viên)                          | AddStaff của bản đầu được thay bằng AddAccount ở nhóm 10, chỉ admin gọi được                                                                                                        |
| vector\<Customer\> GetAllCustomers()               | Mọi khách đang có trong customers, sắp theo customerID tăng dần (core, Qt dùng lại). Khách đã xóa không còn trong map nên không hiện                                                |
| int DaysLeft(const Customer&)                    | Số ngày còn lại của thẻ so với hôm nay: dương = còn, 0 = hết hạn hôm nay, âm = đã hết hạn (dùng chung cho ViewMyInfo và ListAllCustomers)                                         |
| int ListAllCustomers()                             | Console: in mọi khách dạng bảng (mã, họ tên, SĐT, ngày đăng ký, ngày hết hạn, trạng thái còn/hết hạn X ngày) và tổng số khách; rỗng thì in "Chưa có khách hàng nào"             |

### 6. Đếm khách đăng ký (prefixSum)

| Hàm                         | Chức năng                                                                                                                                                                                                                                                 |
|-----------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| void ExtendPrefixSum(int T) | Kéo dài mảng đến ngày T, mỗi ngày mới lặp lại giá trị của ngày trước                                                                                                                                                                                      |
| void AddRegistration()      | ExtendPrefixSum(hôm nay) rồi prefixSum\[hôm nay\]++, O(1)                                                                                                                                                                                                |
| int CountRegistered(A, B)   | A trước 1_1_2000: in "Ngày bắt đầu không hợp lệ". B sau hôm nay: in "Ngày kết thúc chỉ được tính đến ngày hôm nay" (sai cả hai thì in cả hai). A sau B: in "Ngày nhập vào không hợp lệ". Sai thì trả -1, đúng thì trả prefixSum\[b\] - prefixSum\[a-1\]. Code tách thành ComputeRegistered (core, trả struct RegisteredCount gồm cờ badStart, badEnd, badOrder và count) và CountRegistered (console, in thông báo) |

### 7. Thẻ hết hạn và gia hạn

| Hàm                                                                       | Chức năng                                                                                                                                                                          |
|---------------------------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| bool RenewPackage(customerID, gymPackageID)                             | Trả false nếu hàng đợi đang đóng. Kiểm tra khách và gói tồn tại. Hạn mới = max(hạn cũ, hôm nay) + durationDays; ghi expiryDate bằng ToDateString; đẩy phần tử mới vào heap; ghi một Transaction                       |
| string PreviewRenewal(customerID, gymPackageID) | Hạn mới dự kiến (d_m_y) nếu gia hạn hôm nay, không đổi gì; cùng công thức max(hạn cũ, hôm nay) + durationDays với RenewPackage (RenewPackage gọi chung hàm tính). Khách hoặc gói không tồn tại: trả "". Qt dùng ở trang Gia hạn trực tiếp |
| vector<GymPackage> GetGymPackages() | Các gói tập sắp theo durationDays tăng dần (bằng nhau thì theo ID); ListGymPackages (console) và các ô chọn gói (Qt) dùng chung. Hằng EXPIRING_SOON_DAYS = 7 là ngưỡng "sắp hết hạn" |
| int ListExpiringSoon()                                                    | Lấy từ heap các phần tử có expiryDays \<= T + 7. Bỏ phần tử cũ (khách xóa hoặc đã gia hạn) và thẻ đã hết hạn (days \< T). In thẻ sắp hết hạn, đẩy lại phần tử hợp lệ. Trả số khách. Code tách thành CollectExpiringSoon (core, trả vector (customerID, số ngày còn lại)) và ListExpiringSoon (console, in) |
| void PrintSoon(const Customer&, int daysLeft)                             | In một khách sắp hết hạn kèm số ngày còn lại (comment của thầy)                                                                                                                    |
| void ListGymPackages()                                                    | In các gói tập để người dùng chọn                                                                                                                                                  |
| bool SendRenewRequest(customerID, gymPackageID)                         | Hội viên gửi yêu cầu. Chặn nếu khách hoặc gói không tồn tại, renewRequests.count(customerID) \> 0, hoặc hàng đợi đang đóng. Đẩy vào map và queue                                                       |
| RequestStatus PeekNextRequest(string& customerID, string& gymPackageID) | Xem yêu cầu đầu hàng đợi, không pop. Trả EMPTY, CUSTOMER_DELETED hoặc OK                                                                                                           |
| bool ProcessNextRequest(bool approve)                                     | Pop queue và erase khỏi map trong cả hai trường hợp. Chỉ khi approve = true và khách còn tồn tại mới gia hạn (cùng phần xử lý với RenewPackage nhưng không xét hàng đợi đóng hay mở)                                                              |
| string QueueStatusText() | "Hàng đợi: Đang mở (N yêu cầu chờ)" hoặc "Hàng đợi: Đã đóng (N yêu cầu chờ)". Cùng các hằng QUEUE_CLOSED_..._TEXT (thông báo khi đóng), console và Qt dùng chung |
| void ReviewNextRequest()                                                  | Nhân viên: peek, in yêu cầu, hỏi đồng ý (y/n), gọi ProcessNextRequest. Khách đã xóa thì chỉ bỏ yêu cầu                                                                             |

### 8. Bài tập

| Hàm                                             | Chức năng                                                                                                                                                                 |
|-------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| int FindExercise(name)                          | Chỉ số trong exercises, -1 nếu không có                                                                                                                                   |
| bool IsValidExercise(name, MET, hours)          | Tên không rỗng, không chứa '\|', '\r', '\n'; MET trong (0, 30]; hours trong (0, 24] và round(hours × 60) ≥ 1 phút. LoadExercises dùng để kiểm tra file; dòng trùng tên hoặc vượt 100 bài bị bỏ qua kèm cảnh báo |
| AdminError AddExercise(actorID, name, MET, hours) | Chỉ admin. Từ chối tên sai, trùng tên, giá trị sai, hoặc đã đủ 100 bài (MAX_EXERCISES, do bảng dp\[101\]\[1441\])                        |
| AdminError UpdateExercise(actorID, name, newName, MET, hours) | Chỉ admin. Sửa tên, MET, hours; cùng điều kiện như AddExercise                                              |
| AdminError RemoveExercise(actorID, name)        | Chỉ admin. Xóa theo tên                                                                                                                                                   |
| void ListExercises()                            | In toàn bộ bài tập                                                                                                                                                        |
| int Calories(const Exercise&, double weight)    | round(MET × weight × hours)                                                                                                                                               |
| LoiGoiY GoiYBaiTap(double kg, int T, KetQuaGoiY& ketQua) | Core, không in gì. Knapsack 0/1 với dung lượng T phút, tìm nhiều tổ hợp tối ưu. Kiểm tra kg trong (0, 300], T trong [1, 1440], số bài ≤ 100; sai thì trả CAN_NANG_SAI, THOI_GIAN_SAI hoặc QUA_NHIEU_BAI, đúng thì trả OK. ketQua gồm caloLonNhat và cacToHop; mỗi ToHopBaiTap gồm cacBai (ten, phut, calo), tongPhut, tongCalo. Xóa kết quả lần trước, gọi TimLuongCaloNhieuNhat rồi TimCacToHopBaiTap; dp\[n\]\[T\] = 0 thì trả 0 tổ hợp. Thời lượng mỗi bài vẫn lưu bằng giờ trong exercises.txt. Phần in: SuggestExercises (console), SuggestPage (Qt) |
| void TimLuongCaloNhieuNhat(int n, int T, double kg) | Nội bộ exercises.cpp. Tính calo\[i\] = round(MET × hours × kg), tg\[i\] = round(hours × 60), rồi lập bảng dp\[i\]\[t\] = max(dp\[i-1\]\[t\], dp\[i-1\]\[t - tg\[i\]\] + calo\[i\]). O(n × T) |
| void TimCacToHopBaiTap(int i, int t) | Nội bộ exercises.cpp. Truy vết đệ quy từ (n, T): nếu dp\[i\]\[t\] = dp\[i-1\]\[t\] thì đi nhánh không chọn bài i; nếu calo\[i\] > 0 và dp\[i\]\[t\] = dp\[i-1\]\[t - tg\[i\]\] + calo\[i\] thì đi nhánh chọn bài i (cả hai cùng đúng thì đi cả hai). Điều kiện calo\[i\] > 0 loại các bài làm tròn ra 0 kcal: thêm bài đó không đổi tổng calo nên đẳng thức vẫn đúng, nếu không chặn sẽ sinh tổ hợp thừa chỉ khác ở bài vô ích. Ghi vào toHopCacBaiTapTimDuoc, dừng khi đủ GIOI_HAN = 10 tổ hợp |

### 9. Menu

| Hàm                         | Chức năng                                                                                                                                                     |
|-----------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------|
| void ExerciseMenu(actorID)  | Admin: xem, thêm, sửa, xóa (hỏi xác nhận) bài tập. Người khác: chỉ in danh sách                                                                               |
| void AccountMenu(actorID)   | Admin: xem, thêm, khóa, mở khóa, xóa, đặt lại mật khẩu (khóa, xóa, đặt lại hỏi xác nhận y/n)                                                                  |
| void PackageMenu(actorID)   | Admin: xem, thêm, sửa (Enter = giữ giá trị cũ), xóa gói (hỏi xác nhận)                                                                                        |
| void QueueMenu(actorID)     | Admin: in trạng thái hàng đợi gia hạn và số yêu cầu chờ, hỏi xác nhận (y/n) rồi đóng hoặc mở |
| void ShowStatistics(actorID) | Admin: in tổng số hội viên, doanh thu tổng và bảng theo gói, rồi menu "1. Doanh thu theo tháng / 0. Quay lại". Mục 1 hỏi tháng (1–12) và năm (từ 2000, không sau tháng hiện tại; sai thì hỏi lại, 0 = quay lại), in doanh thu và số lượt mua của tháng đó |
| void SuggestExercises()     | Nhập cân nặng (kg) và "Tổng thời gian tập (phút, 0 = quay lại):" (số nguyên 1–1440, ngoài khoảng thì hỏi lại), gọi GoiYBaiTap. In "Tìm được X tổ hợp bài tập (Y kcal)" và tổ hợp 1 dạng bảng (tên, phút, calo, dòng tổng); có từ 2 tổ hợp thì hỏi "k = hiển thị kết quả khác, 0 = quay lại" (k in tổ hợp tiếp theo, vòng lại từ đầu). Dùng chung cho nhân viên và hội viên                                                                |
| void StaffMenu(staffID)     | Dùng cho nhân viên và admin. 12 chức năng chung: thêm, xóa, sửa, tra cứu khách; đếm đăng ký A–B; thẻ sắp hết hạn; duyệt yêu cầu; gia hạn trực tiếp; bài tập (nhân viên chỉ xem); gợi ý bài tập; đổi mật khẩu; hiển thị toàn bộ khách hàng. Admin thêm: 13 quản lý tài khoản, 14 quản lý gói tập, 15 thống kê, 16 đóng/mở hàng đợi gia hạn. Hàng đợi đang đóng thì in thông báo ngay sau lời chào (admin: nhắc mở lại) |
| void MemberMenu(customerID) | 4 chức năng: xem thông tin, gửi yêu cầu gia hạn, gợi ý bài tập, đổi mật khẩu. Chỉ nhận customerID của chính mình                                              |
| void MainMenu()             | Lặp: đăng nhập, rẽ nhánh theo Role, SaveAll sau mỗi phiên                                                                                                     |
| int main()                  | LoadAll, MainMenu, SaveAll                                                                                                                                    |

### 10. Tài khoản nhân viên và admin (core/accounts, chỉ admin)

| Hàm                                                              | Chức năng                                                                                                                                                     |
|------------------------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------|
| void EnsureDefaultAccounts()                                     | Sau khi nạp: dữ liệu hoàn toàn mới thì tạo NV001; không còn admin nào thì tạo admin / admin123                                                                 |
| AdminError ListAccounts(actorID, vector\<AccountInfo\>& list)    | Tài khoản STAFF và ADMIN (tên đăng nhập, họ tên, vai trò, khóa), sắp theo tên đăng nhập                                                                        |
| AdminError AddAccount(actorID, role, name, username, string& createdUsername) | Thêm nhân viên hoặc admin, mật khẩu = tên đăng nhập. Nhân viên để trống username thì cấp mã NVxxx. Chặn tên trùng, có khoảng trắng, dạng KH<số> / NV<số> |
| AdminError SetAccountLocked(actorID, username, locked)           | Khóa hoặc mở khóa. Không khóa admin cuối cùng đang hoạt động, không tự khóa                                                                                    |
| AdminError RemoveAccount(actorID, username)                      | Xóa tài khoản và hồ sơ trong staffs; cùng ràng buộc như khóa                                                                                                   |
| AdminError ResetPassword(actorID, username)                      | Đặt mật khẩu về bằng tên đăng nhập                                                                                                                             |

### 11. Gói tập (core/packages, chỉ admin)

| Hàm                                                              | Chức năng                                                                                                             |
|------------------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------|
| AdminError AddPackage(actorID, ID, name, durationDays, price)    | Mã không rỗng, không trùng, không khoảng trắng; tên không rỗng; 1 ≤ durationDays ≤ 3650; 0 ≤ price ≤ 1.000.000.000   |
| AdminError UpdatePackage(actorID, ID, name, durationDays, price) | Sửa tên, thời hạn, giá; không đổi mã, không đổi hạn thẻ và doanh thu đã có. Đổi thời hạn hoặc giá khi gói còn yêu cầu chờ duyệt: trả PACKAGE_IN_REQUEST; chỉ đổi tên thì được |
| int CountPendingRequests(ID)                                     | Số yêu cầu gia hạn chờ duyệt đang chọn gói này |
| string PackageChangeBlockedText(ID)                              | "Gói đang có N yêu cầu gia hạn chờ duyệt. Hãy đóng hàng đợi, duyệt hoặc từ chối các yêu cầu đó trước khi đổi thời hạn hoặc giá." |
| AdminError SetRenewQueueOpen(actorID, open)                      | Đóng hoặc mở hàng đợi gia hạn. Khi đóng, SendRenewRequest, RenewPackage, CreateCustomer từ chối; ProcessNextRequest vẫn chạy. Quy trình đổi giá: đóng hàng đợi → duyệt hoặc từ chối hết yêu cầu → sửa gói → mở lại hàng đợi |
| AdminError RemovePackage(actorID, ID)                            | Chặn nếu gói đang trong yêu cầu chờ duyệt, hoặc có hội viên còn hạn mà lần mua gần nhất là gói đó                     |
| unordered_map CurrentPackageIDs()                                | customerID → gói của lần mua gần nhất                                                                                 |
| CurrentPackage GetCurrentPackage(customerID)                     | Không cần quyền admin. Gói trong giao dịch gần nhất của khách (cùng ngày thì lần ghi sau): hasTransaction, packageExists, gymPackageID, name, durationDays, purchaseDate, price. Không có giao dịch: hasTransaction = false. Gói đã bị xóa: packageExists = false, vẫn có mã gói, ngày mua, giá |
| string CurrentPackageText(package, expired)                      | Tên gói để hiển thị, console và Qt dùng chung: tên gói, "Chưa rõ (mã gói X)" nếu gói đã xóa, "Chưa rõ" nếu không có giao dịch; có giao dịch mà thẻ hết hạn thì thêm "(đã hết hạn)" |

### 12. Thống kê (core/statistics, chỉ admin)

| Hàm                                                       | Chức năng                                                                                                                                       |
|-----------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------|
| AdminError ComputeStatistics(actorID, Statistics& result) | Tổng số hội viên, doanh thu tổng, và mỗi gói: số hội viên, lượt mua, doanh thu (kèm số hội viên còn hạn, chỉ trang Gói tập dùng) |
| MonthlyRevenue GetMonthlyRevenue(month, year) | Duyệt transactions, trả {revenue, sales}: doanh thu và số lượt mua của tháng đó, không có giao dịch thì bằng 0. Không nhận actorID, nơi gọi kiểm tra quyền admin trước |
| bool IsValidRevenueMonth(month, year) | Tháng 1–12, năm từ 2000 (MIN_REVENUE_YEAR), không sau tháng của today |

## Thứ tự code gợi ý

Mỗi bước có thể biên dịch và test riêng trước khi sang bước sau.

1.  Nhóm 1 (ngày tháng): test vòng ConvertToDays rồi ToDateString cho
    nhiều ngày, gồm 29_2_2024.

2.  Khai báo các struct, enum và biến toàn cục, rồi nhóm 2 (nhập liệu).

3.  Nhóm 6 (prefixSum) và GenerateCustomerID.

4.  RenewPackage, AddCustomer, rồi FindCustomer, PrintCustomer,
    UpdateCustomer, RemoveCustomer.

5.  Nhóm 7: ListExpiringSoon, PrintSoon, SendRenewRequest,
    PeekNextRequest, ProcessNextRequest, ReviewNextRequest.

6.  Nhóm 8 (bài tập), test knapsack với vài bộ số tính tay.

7.  Nhóm 3 (file) và nhóm 4 (đăng nhập).

8.  Nhóm 9 (menu) và main, chạy thử toàn bộ.

## Các điểm cần chú ý

- Thêm khách: expiryDate ban đầu = registerDate rồi RenewPackage mới
  tính hạn, nên ngày hết hạn luôn do một hàm duy nhất tính.

- Heap dùng lazy deletion: gia hạn chỉ push phần tử mới, xóa khách không
  sửa heap; khi lấy ra thì so expiryDays với hạn hiện tại trong
  customers để bỏ phần tử cũ.

- Xóa khách không làm giảm prefixSum (đã đăng ký là dữ liệu lịch sử).
  registerDate luôn là hôm nay nên prefixSum\[hôm nay\]++ đúng.

- renewRequests và renewQueue phải luôn đồng bộ: thêm cả hai khi gửi,
  xóa cả hai khi xử lý (ProcessNextRequest).

- ER: CUSTOMER 1–0..1 RENEW_REQUEST, vì chỉ lưu yêu cầu đang chờ và mỗi
  khách tối đa một yêu cầu (key của map là customerID, vừa PK vừa FK).
  ACCOUNT nối với STAFF và CUSTOMER theo 1–0..1; username vừa PK vừa FK.

- Hai khóa ngày: chuỗi d_m_y dùng để lưu và hiển thị; số ngày dùng để so
  sánh, cộng và đưa vào heap.

- Knapsack dùng số nguyên phút: sMinutes, t_i, c_i đều là int sau khi làm
  tròn. Cân nặng do người dùng nhập mỗi lần.

## Quay lại (hủy) khi đang nhập

- Mọi chức năng có nhập liệu cho phép gõ đúng "0" ở bất kỳ ô nhập nào để hủy và về menu, không đổi dữ liệu: thêm, xóa, sửa, tra cứu khách; đếm A–B; duyệt yêu cầu (câu hỏi "y = đồng ý, n = từ chối, 0 = quay lại", chọn 0 thì yêu cầu vẫn ở đầu hàng đợi); gia hạn trực tiếp; quản lý bài tập, tài khoản, gói tập (admin); doanh thu theo tháng (admin); gợi ý bài tập; đổi mật khẩu; gửi yêu cầu gia hạn (hội viên); đăng nhập (về màn hình chính). Chức năng chỉ hiển thị (thẻ sắp hết hạn, hiển thị toàn bộ khách, xem thông tin của tôi) không có ô nhập nên không cần.
- Quy tắc cài đặt: mọi lời gọi hàm core làm thay đổi dữ liệu nằm SAU khi đã nhập xong mọi thông tin của chức năng, nên hủy giữa chừng không để lại thay đổi dở dang.
- Vì "0" dành cho lệnh quay lại, họ tên, SĐT, mật khẩu và tên bài tập không được đúng bằng "0" (HasForbiddenChar trả true cho "0"; AddExercise cũng chặn qua hàm này).
