#pragma once
#include <string>

namespace gotchu {

// Tùy chọn đọc số tiền thành chữ tiếng Việt.
// Ý tưởng tính năng "Đọc số tiền" lấy cảm hứng từ add-in "Chuẩn hóa thể thức"
// của Nguyễn Ngọc Tiến (@tiennn.ict) — https://ngoctien.id.vn/ (Apache-2.0).
struct MoneyReadOptions
{
    bool fourAsTu = false;   // "hai mươi tư" thay vì "hai mươi bốn"
    bool leAsLe = false;     // "một trăm lẻ năm" thay vì "một trăm linh năm"
    bool nganAsNgan = false; // "hai ngàn" thay vì "hai nghìn"
};

// Trả về true nếu đọc được; out là chuỗi đọc tiếng Việt (chữ thường, kết thúc bằng " đồng").
// Hỗ trợ dấu phân cách nghìn . / , và tối đa 2 chữ số thập phân; bỏ qua ký hiệu tiền tệ.
bool tryReadMoneyVietnamese(const std::wstring& raw, const MoneyReadOptions& options, std::wstring& out);
std::wstring readMoneyVietnamese(const std::wstring& raw, const MoneyReadOptions& options = MoneyReadOptions());

} // namespace gotchu
