#pragma once
#include <string>

class QApplication;
class LoginWindow;

// Phần khởi động dùng chung cho main.cpp và test_gui.

// Style Fusion, bảng màu tối, nạp style.qss (nhúng trong resource ":/style.qss").
void ApplyAppStyle(QApplication& app);

// Tìm thư mục data chứa gym_packages.txt: thư mục hiện tại trước (giống bản console,
// chạy từ thư mục gốc dự án), rồi thư mục chứa exe và tối đa 3 cấp cha (mở thẳng
// build\gym_gui.exe hoặc chạy từ VS Code). Không thấy thì dùng "data" trong thư mục hiện tại.
std::string FindDataDir();

// Nối luồng phiên làm việc: LoginWindow -> (đăng nhập đúng) MainWindow -> (Đăng xuất) LoginWindow.
// Mỗi phiên một MainWindow, tự xóa khi đóng; đóng MainWindow thì nó gọi SaveAll.
// Admin đăng nhập khi hàng đợi gia hạn đang đóng thì hiện hộp thoại nhắc mở lại.
// Đóng cửa sổ đang hiện mà không đăng xuất thì thoát chương trình.
void ConnectLoginFlow(LoginWindow& login);
