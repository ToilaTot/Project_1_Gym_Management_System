#include "registrations.h"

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

RegisteredCount ComputeRegistered(const string& A, const string& B) {
    int a = ConvertToDays(A), b = ConvertToDays(B), T = ConvertToDays(today);
    RegisteredCount r;
    r.badStart = a < 0;
    r.badEnd = b > T;
    r.badOrder = !r.badStart && !r.badEnd && a > b;
    if (r.badStart || r.badEnd || r.badOrder) return r;
    ExtendPrefixSum(T);
    r.count = prefixSum[b] - (a == 0 ? 0 : prefixSum[a - 1]);
    return r;
}
