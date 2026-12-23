#pragma once
#include <functional>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "models.h"

// Biến toàn cục (định nghĩa một lần trong globals.cpp).
extern std::unordered_map<std::string, Customer>   customers;     // key = customerID
extern std::unordered_map<std::string, Staff>      staffs;        // key = staffID
extern std::unordered_map<std::string, Account>    accounts;      // key = username
extern std::unordered_map<std::string, GymPackage> gymPackages;   // key = ID gói
extern std::vector<Exercise>                       exercises;
extern std::vector<Transaction>                    transactions;  // theo thứ tự mua

extern std::unordered_map<std::string, std::string> renewRequests; // customerID -> gymPackageID
extern std::queue<std::string>                      renewQueue;    // customerID theo thứ tự gửi
extern bool renewQueueOpen;   // false: tạm dừng mọi giao dịch mua gói mới; đổi bằng SetRenewQueueOpen

// Min-heap (expiryDays, customerID), dùng lazy deletion.
using ExpiryEntry = std::pair<int, std::string>;
extern std::priority_queue<ExpiryEntry, std::vector<ExpiryEntry>,
                           std::greater<ExpiryEntry>> expiryHeap;

extern std::vector<int> prefixSum;   // prefixSum[i] = số khách đăng ký từ 1_1_2000 đến hết ngày i

extern std::string today;            // "d_m_y", gán một lần khi khởi động
extern int customerCounter;
extern int staffCounter;
