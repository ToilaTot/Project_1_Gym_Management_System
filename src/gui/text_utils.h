#pragma once
#include <QString>

// Hàm hỗ trợ hiển thị và tìm kiếm văn bản cho phần gui.

// Chuẩn hóa để so khớp khi tìm kiếm: chữ thường, bỏ dấu tiếng Việt (đ -> d).
// "Nguyễn Văn Ân" -> "nguyen van an", nên gõ "nguyen" vẫn tìm ra "Nguyễn".
QString FoldForSearch(const QString& text);

// Giá tiền có dấu chấm ngăn cách hàng nghìn kèm đơn vị: 1500000 -> "1.500.000 VNĐ".
QString FormatPrice(int price);

// Trạng thái thẻ theo số ngày còn lại (DaysLeft của core):
// > 0 "Còn N ngày", 0 "Hết hạn hôm nay", < 0 "Đã hết hạn N ngày".
QString ExpiryStatusText(int daysLeft);
