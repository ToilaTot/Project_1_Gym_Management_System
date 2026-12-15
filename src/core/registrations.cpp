#include "registrations.h"

#include <iostream>

#include "date_utils.h"
#include "globals.h"

using namespace std;

void ExtendPrefixSum(int T) {
    while ((int)prefixSum.size() <= T)
        prefixSum.push_back(prefixSum.empty() ? 0 : prefixSum.back());
}

void AddRegistration() {
    int T = ConvertToDays(today);
    ExtendPrefixSum(T);
    prefixSum[T]++;                 // hôm nay luôn là phần tử cuối
}

int CountRegistered(const string& A, const string& B) {
    int a = ConvertToDays(A), b = ConvertToDays(B), T = ConvertToDays(today);
    bool invalid = false;
    if (a < 0) { cout << "Ngày bắt đầu không hợp lệ\n"; invalid = true; }
    if (b > T) { cout << "Ngày kết thúc chỉ được tính đến ngày hôm nay\n"; invalid = true; }
    if (!invalid && a > b) { cout << "Ngày nhập vào không hợp lệ\n"; invalid = true; }
    if (invalid) return -1;
    ExtendPrefixSum(T);
    return prefixSum[b] - (a == 0 ? 0 : prefixSum[a - 1]);
}
