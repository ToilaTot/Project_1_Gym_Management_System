#pragma once
#include <string>
#include <vector>

// Nhóm 3: đọc và ghi file. Mỗi file một bản ghi một dòng, các trường cách nhau bằng '|'.
// File không có thì coi như rỗng. Dòng sai (thiếu trường, số hoặc ngày không hợp lệ)
// bị bỏ qua và in cảnh báo ra cerr.

// Thư mục chứa 10 file .txt (mặc định "data"); test đổi sang thư mục tạm.
extern std::string dataDir;

// Tách dòng theo sep, giữ cả trường rỗng ("a||" -> {"a", "", ""}).
std::vector<std::string> Split(const std::string& line, char sep = '|');

void LoadCustomers();      void SaveCustomers();
void LoadStaffs();         void SaveStaffs();
void LoadAccounts();       void SaveAccounts();
void LoadGymPackages();
void SaveGymPackages();                                // theo thời hạn tăng dần
void LoadTransactions();
void SaveTransactions();
void LoadExercises();      void SaveExercises();
void LoadRenewRequests();  void SaveRenewRequests();   // renewRequests + renewQueue
void LoadPrefixSum();      void SavePrefixSum();
void LoadCounters();       void SaveCounters();
void LoadSettings();       void SaveSettings();        // renewQueueOpen; không có file thì là mở

// Xóa heap cũ, đẩy (ConvertToDays(expiryDate), customerID) của mọi khách.
void BuildExpiryHeap();

// today = GetToday(); mọi load; ExtendPrefixSum đến hôm nay; BuildExpiryHeap;
// EnsureDefaultAccounts (nhân viên NV001 khi dữ liệu mới, admin mặc định khi chưa có admin).
void LoadAll();

// Mọi save (tạo thư mục dataDir nếu chưa có).
void SaveAll();
