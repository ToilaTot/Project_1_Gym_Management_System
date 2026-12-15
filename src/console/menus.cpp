#include "menus.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "auth.h"
#include "date_utils.h"
#include "exercises.h"
#include "globals.h"
#include "input.h"
#include "renewal.h"

using namespace std;

void PrintCustomer(const Customer& c) {
    cout << c.customerID << " | " << c.name
         << " | SĐT: " << (c.phone.empty() ? "(không có)" : c.phone)
         << " | Đăng ký: " << c.registerDate
         << " | Hết hạn: " << c.expiryDate << "\n";
}

void PrintSoon(const Customer& c, int daysLeft) {
    cout << c.customerID << " | " << c.name
         << " | SĐT: " << (c.phone.empty() ? "(không có)" : c.phone)
         << " | Hết hạn: " << c.expiryDate << " | ";
    if (daysLeft == 0) cout << "hết hạn hôm nay\n";
    else cout << "còn " << daysLeft << " ngày\n";
}

int ListExpiringSoon() {
    vector<pair<string, int>> soon = CollectExpiringSoon();
    if (soon.empty()) {
        cout << "Không có thẻ nào sắp hết hạn trong 7 ngày tới.\n";
        return 0;
    }
    cout << "Thẻ sắp hết hạn trong 7 ngày tới (" << soon.size() << " khách):\n";
    for (const auto& s : soon) PrintSoon(customers.at(s.first), s.second);
    return (int)soon.size();
}

void ListGymPackages() {
    vector<const GymPackage*> list;
    for (const auto& kv : gymPackages) list.push_back(&kv.second);
    sort(list.begin(), list.end(), [](const GymPackage* a, const GymPackage* b) {
        return a->durationDays != b->durationDays ? a->durationDays < b->durationDays
                                                  : a->ID < b->ID;
    });
    if (list.empty()) {
        cout << "Chưa có gói tập nào.\n";
        return;
    }
    cout << "Các gói tập:\n";
    for (const GymPackage* p : list)
        cout << "  " << p->ID << " | " << p->name << " | " << p->durationDays
             << " ngày | " << p->price << " VNĐ\n";
}

void ListExercises() {
    if (exercises.empty()) {
        cout << "Chưa có bài tập nào.\n";
        return;
    }
    cout << "Danh sách bài tập (" << exercises.size() << " bài):\n";
    for (const Exercise& e : exercises)
        cout << "  " << e.name << " | MET: " << e.MET << " | " << e.hours << " giờ ("
             << lround(e.hours * 60) << " phút)\n";
}

int RecommendExercises(double S, double weight) {
    Recommendation r = SolveRecommendation(S, weight);
    if (r.totalCalories < 0) {
        cout << "Thời lượng hoặc cân nặng không hợp lệ.\n";
        return -1;
    }
    if (r.chosen.empty()) {
        cout << "Không có bài tập nào vừa trong " << lround(S * 60) << " phút.\n";
        return 0;
    }
    cout << "Gợi ý cho " << weight << " kg trong " << lround(S * 60) << " phút:\n";
    for (int i : r.chosen) {
        const Exercise& e = exercises[i];
        cout << "  " << e.name << " | " << lround(e.hours * 60) << " phút | "
             << Calories(e, weight) << " kcal\n";
    }
    cout << "Tổng: " << r.totalMinutes << " phút, " << r.totalCalories << " kcal\n";
    return r.totalCalories;
}

void ReviewNextRequest() {
    string customerID, gymPackageID;
    RequestStatus status = PeekNextRequest(customerID, gymPackageID);
    if (status == RequestStatus::EMPTY) {
        cout << "Không có yêu cầu gia hạn nào đang chờ.\n";
        return;
    }
    cout << "Còn " << renewQueue.size() << " yêu cầu đang chờ. Yêu cầu đầu tiên:\n";
    if (status == RequestStatus::CUSTOMER_DELETED) {
        cout << "Khách " << customerID << " đã bị xóa, yêu cầu (gói " << gymPackageID
             << ") được bỏ khỏi hàng đợi.\n";
        ProcessNextRequest(false);
        return;
    }

    const Customer& c = customers.at(customerID);
    PrintCustomer(c);
    auto pit = gymPackages.find(gymPackageID);
    if (pit != gymPackages.end()) {
        int base = max(ConvertToDays(c.expiryDate), ConvertToDays(today));
        cout << "Xin gia hạn gói " << pit->second.ID << " (" << pit->second.name << ", "
             << pit->second.durationDays << " ngày, " << pit->second.price << " VNĐ)."
             << " Nếu đồng ý, hạn mới: " << ToDateString(base + pit->second.durationDays) << "\n";
    } else {
        cout << "Xin gia hạn gói " << gymPackageID << " (gói này không còn tồn tại).\n";
    }

    string answer;
    while (true) {
        answer = ReadLine("Đồng ý gia hạn? (y/n): ");
        if (answer == "y" || answer == "Y" || answer == "n" || answer == "N") break;
        cout << "Hãy nhập y hoặc n.\n";
    }
    bool approve = (answer == "y" || answer == "Y");
    bool renewed = ProcessNextRequest(approve);
    if (!approve) cout << "Đã từ chối yêu cầu.\n";
    else if (renewed) cout << "Đã gia hạn. Hạn mới: " << customers.at(customerID).expiryDate << "\n";
    else cout << "Không gia hạn được (gói không tồn tại), yêu cầu đã được bỏ.\n";
}

bool Login(string& username) {
    string id = ReadLine("Mã đăng nhập: ");
    string password = ReadLine("Mật khẩu: ");
    Role role;
    if (!CheckLogin(id, password, role)) {
        cout << "Sai mã hoặc mật khẩu.\n";
        return false;
    }
    username = id;
    return true;
}

bool ChangePassword(const string& username) {
    string oldPassword = ReadLine("Mật khẩu cũ: ");
    string newPassword = ReadLine("Mật khẩu mới: ");
    if (!IsValidPassword(newPassword)) {
        cout << "Mật khẩu mới không được rỗng và không chứa '|'.\n";
        return false;
    }
    if (ReadLine("Nhập lại mật khẩu mới: ") != newPassword) {
        cout << "Hai lần nhập không khớp.\n";
        return false;
    }
    if (!SetPassword(username, oldPassword, newPassword)) {
        cout << "Mật khẩu cũ sai.\n";
        return false;
    }
    cout << "Đã đổi mật khẩu.\n";
    return true;
}
