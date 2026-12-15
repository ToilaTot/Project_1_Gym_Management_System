#include "customers.h"

#include <cstdio>

#include "globals.h"
#include "registrations.h"
#include "renewal.h"

using namespace std;

// '|' là ký tự phân cách trong file; xuống dòng sẽ làm vỡ bản ghi một dòng.
static bool HasForbiddenChar(const string& s) {
    return s.find_first_of("|\r\n") != string::npos;
}

string GenerateCustomerID() {
    char buf[16];
    snprintf(buf, sizeof(buf), "KH%06d", ++customerCounter);
    return buf;
}

bool AddCustomer(const string& name, const string& phone, const string& gymPackageID) {
    if (!gymPackages.count(gymPackageID)) return false;      // gói không tồn tại
    if (HasForbiddenChar(name) || HasForbiddenChar(phone)) return false;
    string id = GenerateCustomerID();
    customers[id] = {id, name, phone, today, today};         // expiryDate = registerDate
    accounts[id] = {id, id, Role::MEMBER};                   // mật khẩu mặc định = customerID
    RenewPackage(id, gymPackageID);                          // tính hạn thẻ, đẩy vào heap
    AddRegistration();                                       // prefixSum[hôm nay]++
    return true;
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

bool RemoveCustomer(const string& customerID) {
    if (!customers.erase(customerID)) return false;
    accounts.erase(customerID);
    return true;
}
