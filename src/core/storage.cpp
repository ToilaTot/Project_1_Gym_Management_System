#include "storage.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>

#include "accounts.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "registrations.h"
#include "renewal.h"

using namespace std;

string dataDir = "data";

namespace {

string PathOf(const char* file) { return dataDir + "/" + file; }

void Warn(const char* file, int lineNo, const string& why) {
    cerr << "Cảnh báo: " << file << " dòng " << lineNo << ": " << why << " (bỏ qua)\n";
}

// Đọc từng dòng (bỏ '\r' cuối, bỏ dòng trống) và gọi f(lineNo, line). File không có thì không làm gì.
template <class F>
void ForEachLine(const char* file, F f) {
    ifstream in(PathOf(file));
    string line;
    for (int no = 1; getline(in, line); no++) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        f(no, line);
    }
}

// Ghi file qua một hàm ghi; báo lỗi nếu không mở được.
template <class F>
void WriteFile(const char* file, F f) {
    ofstream out(PathOf(file), ios::trunc);
    if (!out) { cerr << "Không ghi được " << PathOf(file) << "\n"; return; }
    f(out);
}

bool ParseInt(const string& s, int& v) {
    try {
        size_t pos;
        v = stoi(s, &pos);
        return pos == s.size();
    } catch (...) { return false; }
}

bool ParseDouble(const string& s, double& v) {
    try {
        size_t pos;
        v = stod(s, &pos);
        return pos == s.size();
    } catch (...) { return false; }
}

// Ngày hợp lệ và từ 1_1_2000 trở đi (để ConvertToDays không trả -1).
bool GoodDate(const string& s) { return IsValidDate(s) && ConvertToDays(s) >= 0; }

// Con trỏ tới các giá trị của map, sắp theo key tăng dần. unordered_map duyệt theo thứ tự
// tùy ý, nên ghi theo thứ tự này để file ổn định (lưu hai lần cho ra file giống hệt).
template <class Map>
vector<const typename Map::mapped_type*> SortedByKey(const Map& m) {
    vector<const typename Map::value_type*> items;
    items.reserve(m.size());
    for (const auto& kv : m) items.push_back(&kv);
    sort(items.begin(), items.end(), [](auto a, auto b) { return a->first < b->first; });
    vector<const typename Map::mapped_type*> values;
    values.reserve(items.size());
    for (auto kv : items) values.push_back(&kv->second);
    return values;
}

}  // namespace

vector<string> Split(const string& line, char sep) {
    vector<string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find(sep, start);
        if (pos == string::npos) { parts.push_back(line.substr(start)); break; }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

// ---- customers ----
void LoadCustomers() {
    customers.clear();
    ForEachLine("customers.txt", [](int no, const string& line) {
        auto f = Split(line);
        if (f.size() != 5 || f[0].empty()) return Warn("customers.txt", no, "sai số trường");
        if (!GoodDate(f[3])) return Warn("customers.txt", no, "ngày đăng ký không hợp lệ");
        if (!GoodDate(f[4])) return Warn("customers.txt", no, "ngày hết hạn không hợp lệ");
        customers[f[0]] = {f[0], f[1], f[2], f[3], f[4]};
    });
}
void SaveCustomers() {
    WriteFile("customers.txt", [](ostream& out) {
        for (const Customer* c : SortedByKey(customers))
            out << c->customerID << '|' << c->name << '|' << c->phone << '|'
                << c->registerDate << '|' << c->expiryDate << '\n';
    });
}

// ---- staffs ----
void LoadStaffs() {
    staffs.clear();
    ForEachLine("staffs.txt", [](int no, const string& line) {
        auto f = Split(line);
        if (f.size() != 2 || f[0].empty()) return Warn("staffs.txt", no, "sai số trường");
        staffs[f[0]] = {f[0], f[1]};
    });
}
void SaveStaffs() {
    WriteFile("staffs.txt", [](ostream& out) {
        for (const Staff* s : SortedByKey(staffs)) out << s->staffID << '|' << s->name << '\n';
    });
}

// ---- accounts ----
void LoadAccounts() {
    accounts.clear();
    ForEachLine("accounts.txt", [](int no, const string& line) {
        auto f = Split(line);
        // File cũ có 3 trường (chưa có trạng thái khóa): tài khoản không bị khóa.
        if ((f.size() != 3 && f.size() != 4) || f[0].empty()) return Warn("accounts.txt", no, "sai số trường");
        Role role;
        if (f[2] == "ADMIN") role = Role::ADMIN;
        else if (f[2] == "STAFF") role = Role::STAFF;
        else if (f[2] == "MEMBER") role = Role::MEMBER;
        else return Warn("accounts.txt", no, "vai trò không hợp lệ");
        bool locked = false;
        if (f.size() == 4) {
            if (f[3] == "LOCKED") locked = true;
            else if (f[3] != "ACTIVE") return Warn("accounts.txt", no, "trạng thái khóa không hợp lệ");
        }
        accounts[f[0]] = {f[0], f[1], role, locked};
    });
}
void SaveAccounts() {
    WriteFile("accounts.txt", [](ostream& out) {
        for (const Account* a : SortedByKey(accounts))
            out << a->username << '|' << a->password << '|'
                << (a->role == Role::ADMIN ? "ADMIN" : a->role == Role::STAFF ? "STAFF" : "MEMBER") << '|'
                << (a->locked ? "LOCKED" : "ACTIVE") << '\n';
    });
}

// ---- gym packages ----
void LoadGymPackages() {
    gymPackages.clear();
    ForEachLine("gym_packages.txt", [](int no, const string& line) {
        auto f = Split(line);
        int days, price;
        if (f.size() != 4 || f[0].empty()) return Warn("gym_packages.txt", no, "sai số trường");
        if (!ParseInt(f[2], days) || days <= 0) return Warn("gym_packages.txt", no, "durationDays không hợp lệ");
        if (!ParseInt(f[3], price) || price < 0) return Warn("gym_packages.txt", no, "price không hợp lệ");
        gymPackages[f[0]] = {f[0], f[1], days, price};
    });
}

void SaveGymPackages() {
    WriteFile("gym_packages.txt", [](ostream& out) {
        for (const GymPackage& p : GetGymPackages())
            out << p.ID << '|' << p.name << '|' << p.durationDays << '|' << p.price << '\n';
    });
}

// ---- transactions ----
void LoadTransactions() {
    transactions.clear();
    ForEachLine("transactions.txt", [](int no, const string& line) {
        auto f = Split(line);
        int price;
        if (f.size() != 4 || f[1].empty() || f[2].empty()) return Warn("transactions.txt", no, "sai số trường");
        if (!GoodDate(f[0])) return Warn("transactions.txt", no, "ngày không hợp lệ");
        if (!ParseInt(f[3], price) || price < 0) return Warn("transactions.txt", no, "price không hợp lệ");
        transactions.push_back({f[0], f[1], f[2], price});
    });
}
void SaveTransactions() {
    WriteFile("transactions.txt", [](ostream& out) {
        for (const Transaction& t : transactions)
            out << t.date << '|' << t.customerID << '|' << t.gymPackageID << '|' << t.price << '\n';
    });
}

// ---- exercises ----
void LoadExercises() {
    exercises.clear();
    ForEachLine("exercises.txt", [](int no, const string& line) {
        auto f = Split(line);
        double met, hours;
        if (f.size() != 3) return Warn("exercises.txt", no, "sai số trường");
        if (!ParseDouble(f[1], met) || !ParseDouble(f[2], hours))
            return Warn("exercises.txt", no, "MET hoặc hours không phải số");
        if ((int)exercises.size() >= MAX_EXERCISES) {
            Warn("exercises.txt", no, "vượt quá giới hạn 100 bài tập");
            return;
        }
        if (!IsValidExercise(f[0], met, hours) || FindExercise(f[0]) != -1)
            return Warn("exercises.txt", no, "bài tập không hợp lệ hoặc trùng tên");
        exercises.push_back({f[0], met, hours});
    });
}
void SaveExercises() {
    WriteFile("exercises.txt", [](ostream& out) {
        out.precision(15);   // không mất chữ số khi ghi double
        // Ghi theo tên tăng dần (so từng byte UTF-8); không đổi thứ tự của exercises trong bộ nhớ.
        vector<const Exercise*> list;
        for (const Exercise& e : exercises) list.push_back(&e);
        sort(list.begin(), list.end(), [](auto a, auto b) { return a->name < b->name; });
        for (const Exercise* e : list) out << e->name << '|' << e->MET << '|' << e->hours << '\n';
    });
}

// ---- renew requests ----
void LoadRenewRequests() {
    renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    ForEachLine("renew_requests.txt", [](int no, const string& line) {
        auto f = Split(line);
        if (f.size() != 2 || f[0].empty() || f[1].empty()) return Warn("renew_requests.txt", no, "sai số trường");
        if (renewRequests.count(f[0])) return Warn("renew_requests.txt", no, "khách đã có yêu cầu khác");
        renewRequests[f[0]] = f[1];
        renewQueue.push(f[0]);
    });
}
void SaveRenewRequests() {
    WriteFile("renew_requests.txt", [](ostream& out) {
        queue<string> copy = renewQueue;   // duyệt bản sao để không mất hàng đợi
        while (!copy.empty()) {
            const string& id = copy.front();
            out << id << '|' << renewRequests[id] << '\n';
            copy.pop();
        }
    });
}

// ---- prefix sum ----
void LoadPrefixSum() {
    prefixSum.clear();
    ForEachLine("prefix_sum.txt", [](int no, const string& line) {
        int v;
        if (!ParseInt(line, v) || v < 0 || (!prefixSum.empty() && v < prefixSum.back()))
            return Warn("prefix_sum.txt", no, "giá trị không hợp lệ");
        prefixSum.push_back(v);
    });
}
void SavePrefixSum() {
    WriteFile("prefix_sum.txt", [](ostream& out) {
        for (int v : prefixSum) out << v << '\n';
    });
}

// ---- counters ----
void LoadCounters() {
    customerCounter = 0;
    staffCounter = 0;
    ifstream in(PathOf("counters.txt"));
    int a, b;
    if (in >> a >> b && a >= 0 && b >= 0) { customerCounter = a; staffCounter = b; }
}
void SaveCounters() {
    WriteFile("counters.txt", [](ostream& out) { out << customerCounter << ' ' << staffCounter << '\n'; });
}

// ---- settings: mỗi dòng tên|giá trị ----
void LoadSettings() {
    renewQueueOpen = true;   // dữ liệu cũ không có settings.txt
    ForEachLine("settings.txt", [](int no, const string& line) {
        auto f = Split(line);
        if (f.size() != 2 || f[0] != "renewQueue" || (f[1] != "OPEN" && f[1] != "CLOSED"))
            return Warn("settings.txt", no, "cài đặt không hợp lệ");
        renewQueueOpen = f[1] == "OPEN";
    });
}
void SaveSettings() {
    WriteFile("settings.txt", [](ostream& out) {
        out << "renewQueue|" << (renewQueueOpen ? "OPEN" : "CLOSED") << '\n';
    });
}

void BuildExpiryHeap() {
    expiryHeap = {};
    for (auto& [id, c] : customers) expiryHeap.push({ConvertToDays(c.expiryDate), id});
}

void LoadAll() {
    today = GetToday();
    LoadCustomers();
    LoadStaffs();
    LoadAccounts();
    LoadGymPackages();
    LoadTransactions();
    LoadExercises();
    LoadRenewRequests();
    LoadPrefixSum();
    LoadCounters();
    LoadSettings();
    ExtendPrefixSum(ConvertToDays(today));
    BuildExpiryHeap();
    EnsureDefaultAccounts();
}

void SaveAll() {
    error_code ec;
    filesystem::create_directories(dataDir, ec);
    SaveCustomers();
    SaveStaffs();
    SaveAccounts();
    SaveGymPackages();
    SaveTransactions();
    SaveExercises();
    SaveRenewRequests();
    SavePrefixSum();
    SaveCounters();
    SaveSettings();
}
