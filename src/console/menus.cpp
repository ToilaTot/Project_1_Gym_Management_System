#include "menus.h"

#include <iostream>

using namespace std;

void PrintCustomer(const Customer& c) {
    cout << c.customerID << " | " << c.name
         << " | SĐT: " << (c.phone.empty() ? "(không có)" : c.phone)
         << " | Đăng ký: " << c.registerDate
         << " | Hết hạn: " << c.expiryDate << "\n";
}
