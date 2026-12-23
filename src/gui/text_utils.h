#pragma once
#include <QString>

// Hàm hỗ trợ hiển thị và tìm kiếm văn bản cho phần gui.

// Chuẩn hóa để so khớp khi tìm kiếm: chữ thường, bỏ dấu tiếng Việt (đ -> d).
// "Nguyễn Văn Ân" -> "nguyen van an", nên gõ "nguyen" vẫn tìm ra "Nguyễn".
QString FoldForSearch(const QString& text);

// Giá tiền có dấu chấm ngăn cách hàng nghìn kèm đơn vị: 1500000 -> "1.500.000 VNĐ".
QString FormatPrice(long long price);

// Trạng thái thẻ theo số ngày còn lại (DaysLeft của core):
// > 0 "Còn N ngày", 0 "Hết hạn hôm nay", < 0 "Đã hết hạn N ngày".
QString ExpiryStatusText(int daysLeft);

// Đọc một số thực hữu hạn từ ô nhập; chấp nhận dấu chấm hoặc dấu phẩy thập phân ("0.5", "0,5").
// Không phải số: trả false, không đổi value.
bool ParseDecimal(const QString& text, double& value);
