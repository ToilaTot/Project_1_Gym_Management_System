#include "globals.h"

std::unordered_map<std::string, Customer>   customers;
std::unordered_map<std::string, Staff>      staffs;
std::unordered_map<std::string, Account>    accounts;
std::unordered_map<std::string, GymPackage> gymPackages;
std::vector<Exercise>                       exercises;
std::vector<Transaction>                    transactions;

std::unordered_map<std::string, std::string> renewRequests;
std::queue<std::string>                      renewQueue;
bool renewQueueOpen = true;

std::priority_queue<ExpiryEntry, std::vector<ExpiryEntry>,
                    std::greater<ExpiryEntry>> expiryHeap;

std::vector<int> prefixSum;

std::string today;
int customerCounter = 0;
int staffCounter = 0;
