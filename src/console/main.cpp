#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "date_utils.h"
#include "globals.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    today = GetToday();
    std::cout << "Hello, Gym Management System! Hôm nay: " << today << "\n";
    return 0;
}
