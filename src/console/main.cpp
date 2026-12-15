#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

#include "menus.h"
#include "storage.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    LoadAll();
    // Hết dữ liệu nhập (Ctrl+Z) làm ReadLine gọi exit(0); atexit để không mất thay đổi của phiên.
    std::atexit(SaveAll);
    MainMenu();
    SaveAll();
    return 0;
}
