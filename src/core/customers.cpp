#include "customers.h"

#include <cstdio>

#include "globals.h"

using namespace std;

string GenerateCustomerID() {
    char buf[16];
    snprintf(buf, sizeof(buf), "KH%06d", ++customerCounter);
    return buf;
}
