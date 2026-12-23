# Kế hoạch thực hiện: ứng dụng quản lý phòng gym C++

Project 1, HUST, CNTT. Làm theo hai giai đoạn: **A. bản console** đúng theo `FUNCTIONS.md` và `SPEC.md` (sản phẩm chính), sau đó **B. giao diện Qt** dùng lại toàn bộ phần xử lý của bản console.

Môi trường: Windows, VS Code + CMake Tools, Qt 6.12.1 MinGW 64-bit tại `C:\Qt\6.12.1\mingw_64`; g++ 15.1, cmake, ninja đã có trong PATH.

## Tài liệu trong thư mục dự án

| File | Nội dung | Dùng khi |
| --- | --- | --- |
| `SPEC.md` | Báo cáo ý tưởng: chức năng, phân quyền, thiết kế dữ liệu, giải thuật, code mẫu | Hiểu mỗi chức năng phải làm gì |
| `FUNCTIONS.md` | Danh sách cấu trúc dữ liệu, file lưu trữ, 9 nhóm hàm và thứ tự code | Nguồn chính khi code: tên hàm, tham số, hành vi |
| `docs/So_do_ER.png` | Sơ đồ ER | Báo cáo |
| `docs/*.docx` | File Word gốc | Báo cáo |

Khi hai file nói khác nhau, `FUNCTIONS.md` thắng (bản mới hơn, chi tiết hơn). Code mẫu trong `SPEC.md` (ngày tháng, prefixSum) đã được chạy thử và đúng.

## Quyết định kỹ thuật

- **C++17, CMake, g++ MinGW.** Biến toàn cục đúng như `FUNCTIONS.md` (`customers`, `accounts`, `expiryHeap`...), khai báo `extern` trong một header, định nghĩa một lần trong `globals.cpp`.
- **Chia file theo 9 nhóm hàm** thay vì dồn vào một `main.cpp`, để mỗi bước test riêng được và giai đoạn B dùng lại được.
- **Tách phần xử lý (core) khỏi phần nhập/in (console).** `core/` không gọi `cin`, không gọi menu. Các hàm in ra màn hình (`PrintCustomer`, `ListGymPackages`, `ReviewNextRequest`, menu...) nằm trong `console/`.
- **Tiếng Việt trên console Windows:** gọi `SetConsoleOutputCP(65001)` và `SetConsoleCP(65001)` đầu `main`, lưu mọi file code và `.txt` dạng UTF-8. Nhập họ tên có dấu từ bàn phím trên console Windows dễ lỗi; nếu gặp lỗi, giai đoạn A dùng tên không dấu, giai đoạn B (Qt) xử lý tiếng Việt tốt.
- **Test mỗi bước** bằng một file trong `tests/` (một `main` nhỏ, dùng `assert`), build thành chương trình riêng qua CMake.

## Quy ước đặt tên

| Loại | Quy ước | Ví dụ |
| --- | --- | --- |
| Hàm | Viết hoa chữ cái đầu mọi từ (PascalCase) | `ConvertToDays`, `RenewPackage`, `LoadAll` |
| Biến, tham số, trường của struct | Từ đầu viết thường, các từ sau viết hoa chữ cái đầu (camelCase) | `customerID`, `gymPackages`, `prefixSum`, `expiryHeap`, `gymPackageID` |
| Từ viết tắt | Giữ viết hoa | `customerID`, `staffID`, trường `ID` và `MET` |
| Struct, enum | PascalCase | `Customer`, `GymPackage`, `RequestStatus` |
| Giá trị enum | Viết hoa toàn bộ | `Role::STAFF`, `RequestStatus::EMPTY` |
| Ngoại lệ | Giữ nguyên | `main`; tên của thư viện chuẩn (`unordered_map`, `getline`...); tên file (`prefix_sum.txt`, `date_utils.cpp`); biến một chữ cái theo ký hiệu toán (`T`, `S`, `w`, `dp`) |

Đổi so với bản cũ của tài liệu: `gym_packages` → `gymPackages`, `prefix_sum` → `prefixSum`, `ID_gym_package` → `gymPackageID`, `S_phút` → `sMinutes`, mọi tên hàm từ `isLeap`... thành `IsLeap`...

## Cấu trúc thư mục

```text
Project_1_Gym_Management_System/
├── CMakeLists.txt
├── PLAN.md  SPEC.md  FUNCTIONS.md
├── docs/                    # file Word gốc, So_do_ER.png
├── src/
│   ├── core/                # không dùng cin, không dùng Qt
│   │   ├── models.h         # struct Customer, Staff, Account, GymPackage, Transaction, Exercise; enum Role, RequestStatus
│   │   ├── globals.h/.cpp   # biến toàn cục, today, customerCounter, staffCounter
│   │   ├── date_utils.*     # nhóm 1
│   │   ├── storage.*        # nhóm 3: Split, load/save, BuildExpiryHeap, LoadAll, SaveAll
│   │   ├── auth.*           # nhóm 4 (phần kiểm tra mật khẩu)
│   │   ├── customers.*      # nhóm 5
│   │   ├── registrations.*  # nhóm 6: prefixSum
│   │   ├── renewal.*        # nhóm 7
│   │   └── exercises.*      # nhóm 8
│   │                        # giai đoạn C: accounts.* (nhóm 10), packages.* (nhóm 11), statistics.* (nhóm 12)
│   ├── console/
│   │   ├── input.*          # nhóm 2: ReadLine, ReadInt, ReadDouble, ReadDate
│   │   ├── menus.*          # nhóm 9 + các hàm print*, ReviewNextRequest, SuggestExercises
│   │   └── main.cpp
│   └── gui/                 # giai đoạn B: main.cpp, main_window.*, sidebar.*, các trang
├── resources/style.qss      # giao diện (thanh bên tối, nội dung sáng), nhúng vào gym_gui.exe
├── tests/                   # test_dates.cpp, test_prefix.cpp, ...
└── data/                    # 9 file .txt theo FUNCTIONS.md
```

## Giai đoạn A: bản console

Theo đúng "Thứ tự code gợi ý" trong `FUNCTIONS.md`. Mỗi bước build được, test qua, mới sang bước sau.

- [x] **A0. Khung dự án:** `CMakeLists.txt` (target `gym_console` + các target test), `models.h`, `globals`, chạy được một `main` in "Hello".
- [x] **A1. Nhóm 1, ngày tháng** (`date_utils`). Test: vòng `ConvertToDays` ↔ `ToDateString` cho mọi ngày từ 2000 đến 2100; 29_2_2024 hợp lệ, 29_2_2023 không; `IsValidDate` chặn "32_1_2026", "1_13_2026", "1_1_2026x".
- [x] **A2. Struct, enum, biến toàn cục + nhóm 2, nhập liệu** (`input`). Test tay: nhập chữ vào `ReadInt` thì bị hỏi lại; Ctrl+Z (hết dữ liệu) thì thoát, không lặp vô hạn.
- [x] **A3. Nhóm 6, prefixSum + `GenerateCustomerID`.** Test: các ca báo lỗi của `CountRegistered` (A trước 2000, B sau hôm nay, cả hai, A sau B); thêm 2 khách hôm nay thì đếm được 2; mã sinh ra là KH000001, KH000002.
- [x] **A4. `RenewPackage`, `AddCustomer`, `FindCustomer`, `PrintCustomer`, `UpdateCustomer`, `RemoveCustomer`.** Test: gia hạn khi thẻ còn hạn thì cộng nối tiếp, khi đã hết hạn thì tính từ hôm nay; gói không tồn tại thì không tạo khách; xóa khách thì mất cả tài khoản nhưng `prefixSum` giữ nguyên.
- [x] **A5. Nhóm 7, thẻ hết hạn và yêu cầu gia hạn.** Test: khách còn 0, 3, 7, 8 ngày và đã hết hạn, chỉ 0/3/7 được liệt kê; gia hạn xong không còn trong danh sách (lazy deletion); gửi trùng yêu cầu bị chặn; duyệt đúng thứ tự gửi; khách bị xóa thì `PeekNextRequest` trả `CUSTOMER_DELETED`.
- [x] **A6. Nhóm 8, bài tập + knapsack.** Test: 3–4 bộ số tính tay (ví dụ S = 1 giờ, các bài 30/30/45 phút), kiểm tra tổng calo và danh sách bài được chọn; tên trùng bị chặn; MET hoặc hours ≤ 0 bị chặn.
- [x] **A7. Nhóm 3, file + nhóm 4, đăng nhập.** Test: lưu rồi nạp lại thì dữ liệu giữ nguyên, kể cả SĐT trống và thứ tự hàng đợi; xóa hết file `data/` rồi chạy thì tự tạo nhân viên NV001; sai mật khẩu thì không vào được; khi load, dòng nào có ngày không qua `IsValidDate` thì bỏ qua và in cảnh báo.
- [x] **A8. Nhóm 9, menu + `main`.** Chạy thử toàn bộ theo kịch bản: nhân viên thêm khách → hội viên đăng nhập, gửi yêu cầu → nhân viên duyệt → xem cảnh báo, thống kê, gợi ý bài tập → thoát, mở lại, dữ liệu còn nguyên.
- [x] **A9. Dữ liệu mẫu:** 4 gói tập (1M, 3M, 6M, 12M), khoảng 15 bài tập lấy MET từ Compendium of Physical Activities, khoảng 30 khách do AI sinh (nay là 40) (vài khách sắp hết hạn để demo cảnh báo).
  - Xong: `data/gym_packages.txt` (4 gói) và 40 khách mẫu do `tools/gen_sample_data.cpp` sinh qua các hàm core (hạn thẻ rải đều nên mỗi ngày trong khoảng 80 ngày kể từ lúc sinh đều có ít nhất 3 thẻ sắp hết hạn, hiện đến 13/3/2027, sau đó chạy lại để sinh mới; vài thẻ đã hết hạn, 2 yêu cầu gia hạn chờ duyệt; chạy `build\gen_sample_data.exe` từ thư mục gốc, giữ lại `gym_packages.txt` và `exercises.txt`).
  - Xong: `data/exercises.txt` (20 bài tập, MET tự tìm), nạp đủ 20/20. Đã chạy lại gợi ý bài tập: 60 kg, 60 phút cho Jumping rope + Running + Kettlebell swing, 60 phút, 576 kcal.

## Giai đoạn B: giao diện Qt

### Việc tiếp theo

1. ~~Thêm hàm core `SetCustomerInfo(customerID, name, phone)` cho hộp thoại Sửa của giao diện Qt (SĐT trống = xóa SĐT).~~ Xong.
2. ~~Dòng sắp hết hạn khi được chọn vẫn giữ chữ màu đỏ.~~ Xong (`ExpiryDelegate`: chữ `#dc2626` trên nền chọn `#dbeafe`).
3. ~~Sau đó làm B5.~~ Xong. B6, B7 cũng đã xong.

Bắt đầu khi A8 chạy ổn. Giao diện gọi thẳng các hàm trong `src/core/`; `src/console/` giữ nguyên để vẫn chạy được bản console.

**Việc chuẩn bị trong core.** Ba hàm theo `FUNCTIONS.md` vừa tính vừa in ra màn hình: `CountRegistered`, `ListExpiringSoon`, `RecommendExercises`. Tách mỗi hàm thành phần tính (trả dữ liệu, ví dụ `vector` các khách sắp hết hạn kèm số ngày còn lại) và phần in. Bản console gọi cả hai nên chạy y như cũ, còn Qt chỉ gọi phần tính.

### Cấu trúc giao diện

```text
main.cpp (nạp style.qss, gọi LoadAll)
   └─> LoginWindow ──(đăng nhập đúng, chọn menu theo Role)──> MainWindow
                                                               ├── Sidebar (nút menu trong QButtonGroup)
                                                               └── QStackedWidget (mỗi trang một class)
MainWindow đóng ──> SaveAll
```

### Màn hình và hàm core tương ứng

| Màn hình | Vai trò | Hàm core dùng |
| --- | --- | --- |
| Đăng nhập | Tất cả | kiểm tra `accounts` (phần lõi của `Login`) |
| Quản lý khách hàng (bảng, tìm, thêm, sửa, xóa, tra cứu) | Nhân viên | `AddCustomer`, `FindCustomer`, `UpdateCustomer`, `RemoveCustomer`, `ListGymPackages` (chọn gói) |
| Gia hạn trực tiếp | Nhân viên, admin | `RenewPackage` |
| Duyệt yêu cầu gia hạn | Nhân viên | `PeekNextRequest`, `ProcessNextRequest` |
| Thẻ sắp hết hạn | Nhân viên | phần tính của `ListExpiringSoon` |
| Thống kê đăng ký A–B | Nhân viên | phần tính của `CountRegistered` (hai `QDateEdit`) |
| Danh sách bài tập (chỉ đọc) | Nhân viên | `exercises` |
| Bài tập (thêm, sửa, xóa) | Admin | `AddExercise`, `UpdateExercise`, `RemoveExercise` |
| Tài khoản | Admin | `ListAccounts`, `AddAccount`, `SetAccountLocked`, `ResetPassword`, `RemoveAccount` |
| Gói tập | Admin | `GetGymPackages`, `AddPackage`, `UpdatePackage`, `RemovePackage` |
| Thống kê | Admin | `ComputeStatistics` |
| Thông tin của tôi | Hội viên | `FindCustomer`, số ngày còn lại như `ViewMyInfo` |
| Gửi yêu cầu gia hạn | Hội viên | `SendRenewRequest` |
| Gợi ý bài tập (nhập số phút) | Cả hai | phần tính của `RecommendExercises`, `Calories` |
| Đổi mật khẩu | Cả hai | phần lõi của `ChangePassword` |

### Phong cách

Thanh bên tối, vùng nội dung sáng; bảng màu tham khảo từ laragym (xem mục "Lưu ý"), tự viết file `style.qss`, nạp trong `ApplyAppStyle` (`gui_app.cpp`).

| Vai trò | Mã màu |
| --- | --- |
| Dải tiêu đề app, nền ngoài cửa sổ đăng nhập, chữ chính | `#172554` |
| Thanh bên: nền / mục đang chọn / rê chuột / tiêu đề nhóm | `#111827` / `#1e3a8a` / `#1f2937` / `#9ca3af` |
| Nền nội dung | `#f9fafb` |
| Thẻ, bảng, khung, hộp thoại: nền / viền (bo góc 8px) | `#ffffff` / `#e5e7eb` |
| Chữ phụ, chú thích | `#6b7280` |
| Ô nhập: nền / viền / chữ / viền khi focus | `#e5e7eb` / `#d1d5db` / `#111827` / `#3b82f6` |
| Bảng: tiêu đề cột / dòng xen kẽ / dòng được chọn | `#e5e7eb` / `#ffffff`, `#f9fafb` / `#dbeafe` |
| Nút thường (Sửa, Hủy, Quay lại...) / khi rê chuột | `#111827` / `#1f2937` |
| Nút xác nhận (`variant` = `primary`) / khi rê chuột | `#3b82f6` / `#2563eb` |
| Nút xóa, từ chối (`variant` = `danger`) / khi rê chuột | `#db2777` / `#be185d` |
| Còn hạn | `#65a30d` |
| Sắp hết hạn, thông báo lỗi | `#dc2626` |

### Các bước

- [x] **B1.** Tách phần tính/in của 3 hàm nói trên; chạy lại test giai đoạn A. (`ListExpiringSoon` đã tách từ A5: phần tính là `CollectExpiringSoon` trong `core/renewal`, phần in trong `console/menus`; `RecommendExercises` đã tách từ A6: phần tính là `SolveRecommendation` trong `core/exercises`. `CountRegistered` tách ở B1: phần tính là `ComputeRegistered` trong `core/registrations`, trả `RegisteredCount` gồm ba cờ lỗi và số khách; phần in `CountRegistered` chuyển sang `console/menus`.)
- [x] **B2.** Target `gym_gui` trong CMake, `MainWindow` + `Sidebar` + `QStackedWidget`, mỗi trang tạm là một `QLabel`; `style.qss`.
  - `gym_gui` chỉ link `gym_core` và `Qt6::Widgets`; chỉ dựng khi tìm thấy Qt (biến cache `GYM_QT_DIR`, mặc định `C:/Qt/6.12.1/mingw_64`), không có Qt thì bản console vẫn build được.
  - Link tĩnh runtime g++ (`-static-libstdc++ -static-libgcc`) chỉ còn áp cho console, test, `gen_sample_data`. `gym_gui` dùng DLL runtime; bước POST_BUILD chạy `windeployqt --compiler-runtime` chép DLL của Qt và runtime g++ vào cạnh `gym_gui.exe`, nên chạy được không cần PATH. `WIN32_EXECUTABLE`: không hiện cửa sổ console.
  - `resources/style.qss` nhúng vào exe bằng `qt_add_resources`; `main.cpp` dùng style Fusion, bảng màu sáng, nạp qss.
  - `main.cpp` tự tìm thư mục `data/` (thư mục hiện tại, rồi thư mục chứa exe và tối đa 3 cấp cha), nên mở thẳng `build\gym_gui.exe` vẫn dùng chung dữ liệu với bản console. Đóng cửa sổ thì `MainWindow::closeEvent` gọi `SaveAll`.
  - Sidebar chia ba nhóm Nhân viên / Hội viên / Chung; B3 sẽ ẩn nhóm không đúng Role. Có thêm trang "Thêm nhân viên" (chức năng 12 của `StaffMenu`, bảng màn hình ở trên chưa có).
- [x] **Sửa `SaveAll`:** ghi customers, staffs, accounts theo mã tăng dần, exercises theo tên (thứ tự `exercises` trong bộ nhớ không đổi; hàng đợi gia hạn vẫn ghi theo thứ tự gửi). `test_storage`: lưu hai lần liên tiếp, và nạp lại rồi lưu, đều cho file giống hệt.
- [x] **Ngày trên giao diện dạng dd/mm/yyyy** (ví dụ 15/12/2026); bên trong và file vẫn là d_m_y. Hàm dùng chung trong `src/gui/date_format`: `ToDisplayDate` (d_m_y → dd/mm/yyyy), `ParseDataDate` (d_m_y → `QDate`), `ToDataDate` (`QDate` → d_m_y), hằng `DISPLAY_DATE_FORMAT` cho `QDateEdit`.
- [x] **B3.** `LoginWindow`, hiện mục menu theo Role.
  - Ô mã, ô mật khẩu ẩn ký tự, nút Đăng nhập; Enter ở ô mật khẩu đăng nhập, Enter ở ô mã khi chưa có mật khẩu thì chuyển sang ô mật khẩu. Sai thì báo lỗi màu đỏ ngay trên cửa sổ và xóa ô mật khẩu; gõ lại thì ẩn lỗi. Kiểm tra bằng `CheckLogin` của core.
  - `MainWindow(username)`: nhân viên thấy nhóm Nhân viên + Chung, hội viên thấy Hội viên + Chung. Thanh bên hiện tên, mã và vai trò; cuối thanh bên là ngày hôm nay và nút Đăng xuất.
  - Luồng nằm trong `ConnectLoginFlow` (`src/gui/gui_app`): đăng nhập đúng → mở `MainWindow` mới; Đăng xuất → `SaveAll`, đóng `MainWindow`, quay lại `LoginWindow` (giữ mã, xóa mật khẩu). Đóng cửa sổ bằng X thì thoát chương trình (có `SaveAll`).
  - Phần gui (trừ `main.cpp`) gom vào thư viện `gym_gui_lib`. `test_gui` chạy với platform `offscreen` (cửa sổ không hiện lên): đổi ngày cho mọi ngày 2000–2100, đăng nhập sai/đúng/Enter, menu theo vai trò, cả luồng đăng nhập → đăng xuất → đăng nhập lại. Đặt biến môi trường `GYM_SHOT_DIR` (và `QT_QPA_FONTDIR=C:/Windows/Fonts`) thì `test_gui` lưu ảnh các cửa sổ vào thư mục đó, dùng được cho B7.
- [x] **B4.** Trang Quản lý khách hàng + Gia hạn trực tiếp.
  - **Quản lý khách hàng** (`CustomersPage`): bảng mọi khách theo mã (mã, họ tên, SĐT, ngày đăng ký, ngày hết hạn, trạng thái); ô tìm theo mã hoặc họ tên, không phân biệt hoa thường và dấu (`FoldForSearch`: gõ "nguyen" ra "Nguyễn"); nút Thêm / Sửa / Xóa (Sửa, Xóa chỉ bật khi chọn dòng; nhấp đúp dòng = Sửa). Thêm và Sửa dùng `CustomerDialog` (kiểm tra bằng `HasForbiddenChar` của core, báo lỗi ngay trong hộp thoại); Xóa hỏi xác nhận (nút mặc định là Hủy, có nói rõ nếu khách đang có yêu cầu gia hạn chờ duyệt). Kết quả hiện ở dòng thông báo cuối trang. Dòng của thẻ còn từ 0 đến 7 ngày tô nền đỏ rất nhạt, chữ `#dc2626`, chữ trạng thái đậm; trạng thái còn hạn chữ `#65a30d`; thẻ đã hết hạn chữ mờ. Hộp thoại Sửa điền sẵn giá trị hiện tại và lưu bằng `SetCustomerInfo`: họ tên bắt buộc, để trống SĐT là xóa SĐT.
  - **Gia hạn trực tiếp** (`RenewPage`): ô tìm lọc danh sách khách (chỉ một khách khớp thì tự chọn), chọn gói, khung "Xem trước" hiện hạn hiện tại, gói, hạn mới dự kiến và lý do (nối tiếp từ hạn cũ hay tính từ hôm nay). Nút "Xác nhận gia hạn" chỉ bật khi đã chọn cả khách và gói; sau khi gia hạn, ô gói về chưa chọn để không bấm nhầm hai lần. Không có hộp thoại xác nhận thứ hai: khung xem trước nằm ngay trên nút nên nút chính là bước xác nhận.
  - **Core thêm:** `CreateCustomer` (trả mã khách mới), `PreviewRenewal` (xem trước, chung công thức với `RenewPackage`), `GetGymPackages` (gói đã sắp), hằng `EXPIRING_SOON_DAYS`; `ListGymPackages` của console dùng lại `GetGymPackages`. Test mới trong `test_renewal` và `test_customers`.
  - **Gui thêm:** `PageBase` (lớp cơ sở có `Refresh()`, `MainWindow` gọi mỗi khi chuyển trang nên dữ liệu thêm ở trang khác hiện ra ngay), `AskConfirm` (hộp thoại xác nhận dùng chung, B5 dùng lại để Từ chối), `text_utils` (`FoldForSearch`, `FormatPrice`, `ExpiryStatusText`). Mũi tên ô chọn là `resources/arrow_down.png`. `test_gui_pages` điều khiển hộp thoại modal bằng `QTimer` trong cùng tiến trình (platform `offscreen`), không giả lập phím hay chuột trên máy.

- [x] **B5.** Trang Duyệt yêu cầu, Gửi yêu cầu, Thông tin của tôi, Thẻ sắp hết hạn.
  - **Duyệt yêu cầu** (`ReviewPage`): hiện yêu cầu đầu hàng đợi, hạn hiện tại và hạn mới dự kiến. Đồng ý xử lý ngay (khung xem trước là bước xác nhận); Từ chối hỏi xác nhận bằng `AskConfirm`; Quay lại về trang vừa rời, không xử lý. Khách đã xóa: chỉ có "Bỏ yêu cầu". Sau mỗi lần xử lý, hai nút khóa 0,7 giây để bấm đúp không xử lý luôn yêu cầu kế tiếp; trước khi xử lý kiểm tra đầu hàng đợi vẫn là yêu cầu đang hiện.
  - **Gửi yêu cầu** (`SendRequestPage`): chọn gói, xem hạn mới nếu được duyệt hôm nay; đang có yêu cầu chờ thì hiện gói đã xin và khóa nút gửi.
  - **Thông tin của tôi** (`MyInfoPage`), **Thẻ sắp hết hạn** (`ExpiringPage`, dữ liệu từ `CollectExpiringSoon`, dùng chung `ExpiryDelegate`).
  - Test: `test_gui_requests`.
- [x] **B6.** Trang Thống kê, Quản lý bài tập, Gợi ý bài tập, Đổi mật khẩu, Thêm nhân viên. Không còn trang tạm.
  - **Thống kê** (`StatsPage`): hai `QDateEdit` (lịch tiếng Việt), không giới hạn trong ô ngày; lỗi hiện trên trang theo các cờ của `ComputeRegistered`.
  - **Quản lý bài tập** (`ExercisesPage`, `ExerciseDialog`): bảng theo tên, Thêm / Sửa / Xóa có xác nhận. Giới hạn lấy từ core (`MAX_MET`, `MAX_SESSION_HOURS`, chuyển `MAX_MET` và `MAX_WEIGHT_KG` lên `exercises.h`). Ô số nhận cả `0.5` và `0,5`.
  - **Gợi ý bài tập** (`SuggestPage`): cân nặng + số phút, bảng bài được chọn, tổng calo và tổng phút; chưa có bài tập thì báo và khóa nút.
  - **Đổi mật khẩu** (`ChangePasswordPage`, dùng `SetPassword`), **Thêm nhân viên** (`AddStaffPage`, hiện mã và mật khẩu mặc định).
  - Test: `test_gui_tools`.
- [x] **B7.** Chụp ảnh màn hình cho báo cáo: 15 ảnh trong `docs/screenshots/`.
  - Chụp lại: build rồi chạy từ thư mục gốc (Git Bash) `GYM_SHOT_DIR=docs/screenshots QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts ./build/shot_gui.exe`. Chương trình (`tests/shot_gui.cpp`, không nằm trong ctest) làm việc trên bản sao của `data/` trong thư mục tạm.

## Giai đoạn C: vai trò quản trị viên (admin)

Admin làm được mọi việc của nhân viên, cộng quản lý tài khoản, gói tập, bài tập và thống kê. Chuyển từ nhân viên sang admin: **thêm nhân viên** và **thêm, sửa, xóa bài tập** (nhân viên chỉ còn xem). Quyền kiểm tra trong core. Tài khoản mặc định: `admin` / `admin123`.

- [x] **C1. Vai trò ADMIN, khóa tài khoản:** `Role::ADMIN`, `Account::locked`, `CheckLogin` trả `LoginResult`, `IsAdmin`, `accounts.txt` thêm trạng thái khóa (vẫn đọc file cũ), `EnsureDefaultAccounts`.
- [x] **C2. Quản lý tài khoản và quyền bài tập:** `AdminError`, `core/accounts`; `AddExercise`, `UpdateExercise`, `RemoveExercise` nhận `actorID`; bỏ trang và mục menu "Thêm nhân viên".
- [x] **C3. Gói tập, lịch sử mua, thống kê:** `core/packages`, `core/statistics`, `Transaction` ghi trong `RenewPackage`, `transactions.txt`, `gym_packages.txt` được ghi lại.
- [x] **C4. Console:** "MENU QUẢN TRỊ" (12 mục chung + tài khoản, gói tập, thống kê).
- [x] **C5. Qt:** nhóm "QUẢN TRỊ" trên sidebar (`AccountsPage`, `PackagesPage`, `ExercisesPage`, `StatisticsPage`; `FormDialog` dùng chung). Menu admin xếp sát hơn để hiện đủ ở cửa sổ cao 700, thấp hơn thì cuộn. Test: `test_gui_admin`.
- [x] **C6. Dữ liệu mẫu, ảnh, tài liệu:** `gen_sample_data` tạo admin và 40 khách, mỗi khách 1–3 lần mua rải trong khoảng 7 tháng, có giao dịch trong tháng sinh; ảnh `docs/screenshots/` (01–09, 11–21; số 10 "Thêm nhân viên" đã bỏ).
  - Test phân quyền, ràng buộc tài khoản và gói, kiểm tra bài tập, thống kê, đọc file accounts cũ: `test_admin`.
  - Còn lại: vẽ lại `docs/So_do_ER.png` (thêm vai trò ADMIN, trạng thái khóa, bảng giao dịch).

## Điểm cần quyết định (1–2 đã quyết, 3–4 còn mở)

1. **Đã quyết: thêm mục "Thêm nhân viên" vào `StaffMenu`** (thành 12 chức năng, gọi `AddStaff`; mật khẩu mặc định = staffID). `FUNCTIONS.md` đã cập nhật. Sang giai đoạn C, mục này chuyển thành quyền của admin ("Quản lý tài khoản").
   Sau A8 bổ sung thêm mục 13 "Hiển thị toàn bộ khách hàng" (`GetAllCustomers` trong core, `ListAllCustomers` trong console); `StaffMenu` thành 13 chức năng.
2. **Đã quyết: không làm benchmark `unordered_map` so với mảng.** Đã bỏ ghi chú "Có đo so sánh với duyệt mảng" khỏi bảng mục 5 của `SPEC.md`; báo cáo không nhắc phép đo này.
3. **Ngày B trước 1_1_2000** (`ConvertToDays` trả -1) hiện rơi vào thông báo "Ngày nhập vào không hợp lệ". Chấp nhận được; nếu muốn rõ hơn thì thêm thông báo riêng cho ngày kết thúc.
4. **`today` chỉ gán lúc khởi động**, nên chương trình chạy qua nửa đêm vẫn dùng ngày cũ. Với đồ án thì chấp nhận được, nên ghi chú trong báo cáo.

## Tính năng bổ sung ngoài kế hoạch ban đầu

- **Chức năng 13 "Hiển thị toàn bộ khách hàng"** trong `StaffMenu` (13 chức năng): `GetAllCustomers` và `DaysLeft` trong core, `ListAllCustomers` (bảng, có trạng thái còn/hết hạn X ngày và tổng số khách) trong console.
- **Quay lại bằng "0"** cho mọi chức năng có nhập liệu: `ReadLine/ReadInt/ReadDouble/ReadDate` có tham số `allowCancel`, ném `InputCancelled`; `StaffMenu`, `MemberMenu`, `Login` bắt. Hủy không để lại thay đổi dở dang (có `test_cancel`). Vì vậy họ tên, SĐT, mật khẩu, tên bài tập không được đúng bằng "0".
- **Gợi ý bài tập nhập thời gian bằng phút** (1–1440): `SolveRecommendation` và `RecommendExercises` nhận `int sMinutes` thay vì `double S` giờ. Thời lượng mỗi bài trong `exercises.txt` vẫn tính bằng giờ. Phần Qt (B6) dùng ô nhập số phút.
- **`tools/gen_sample_data.cpp`** sinh dữ liệu mẫu qua các hàm core; link tĩnh runtime g++ trong CMake để tránh nạp nhầm `libstdc++-6.dll`.

## Lưu ý

- `prefix_sum.txt` có khoảng 9.800 dòng (một dòng mỗi ngày từ 1_1_2000), là bình thường.
- Họ tên và mật khẩu không được chứa `|` (ký tự phân cách trong file).
- Giai đoạn B: repo tham khảo ShudarsanRegmi không có LICENSE, FitFlexPro theo AGPL-3.0, nên chỉ tham khảo bố cục và màu, tự viết code. Ghi nguồn trong báo cáo.
- Bảng màu giao diện tham khảo từ dự án laragym (github.com/johndavedecano/laragym); chỉ lấy mã màu (màu chuẩn của Tailwind), không sao chép code. Ghi nguồn này trong mục tài liệu tham khảo của báo cáo.
- Hỏi thầy Đăng Hải xem phần giao diện Qt có được tính vào đồ án không, hay chỉ là phần thêm.
