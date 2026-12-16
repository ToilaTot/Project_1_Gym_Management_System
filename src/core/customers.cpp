#include "customers.h"

#include <algorithm>
#include <cstdio>

#include "date_utils.h"
#include "globals.h"
#include "registrations.h"
#include "renewal.h"

using namespace std;

bool HasForbiddenChar(const string& s) {
    return s == "0" || s.find_first_of("|\r\n") != string::npos;
}

string GenerateCustomerID() {
    char buf[16];
    snprintf(buf, sizeof(buf), "KH%06d", ++customerCounter);
    return buf;
}

string CreateCustomer(const string& name, const string& phone, const string& gymPackageID) {
    if (!gymPackages.count(gymPackageID)) return "";         // gói không tồn tại
    if (HasForbiddenChar(name) || HasForbiddenChar(phone)) return "";
    string id = GenerateCustomerID();
    customers[id] = {id, name, phone, today, today};         // expiryDate = registerDate
    accounts[id] = {id, id, Role::MEMBER};                   // mật khẩu mặc định = customerID
    RenewPackage(id, gymPackageID);                          // tính hạn thẻ, đẩy vào heap
    AddRegistration();                                       // prefixSum[hôm nay]++
    return id;
}

bool AddCustomer(const string& name, const string& phone, const string& gymPackageID) {
    return !CreateCustomer(name, phone, gymPackageID).empty();
}

Customer* FindCustomer(const string& customerID) {
    auto it = customers.find(customerID);
    return it == customers.end() ? nullptr : &it->second;
}

bool UpdateCustomer(const string& customerID, const string& newName, const string& newPhone) {
    Customer* c = FindCustomer(customerID);
    if (!c) return false;
    if (HasForbiddenChar(newName) || HasForbiddenChar(newPhone)) return false;
    if (!newName.empty()) c->name = newName;
    if (!newPhone.empty()) c->phone = newPhone;
    return true;
}

bool SetCustomerInfo(const string& customerID, const string& name, const string& phone) {
    Customer* c = FindCustomer(customerID);
    if (!c) return false;
    if (name.empty() || HasForbiddenChar(name) || HasForbiddenChar(phone)) return false;
    c->name = name;
    c->phone = phone;
    return true;
}

bool RemoveCustomer(const string& customerID) {
    if (!customers.erase(customerID)) return false;
    accounts.erase(customerID);
    return true;
}

string GenerateStaffID() {
    char buf[16];
    snprintf(buf, sizeof(buf), "NV%03d", ++staffCounter);
    return buf;
}

string AddStaff(const string& name) {
    if (HasForbiddenChar(name)) return "";
    string id = GenerateStaffID();
    staffs[id] = {id, name};
    accounts[id] = {id, id, Role::STAFF};   // mật khẩu mặc định = staffID
    return id;
}

vector<Customer> GetAllCustomers() {
    vector<Customer> all;
    all.reserve(customers.size());
    for (const auto& kv : customers) all.push_back(kv.second);
    sort(all.begin(), all.end(), [](const Customer& a, const Customer& b) {
        return a.customerID < b.customerID;
    });
    return all;
}

int DaysLeft(const Customer& c) {
    return ConvertToDays(c.expiryDate) - ConvertToDays(today);
}
