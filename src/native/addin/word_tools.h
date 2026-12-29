#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>

// Tiện ích bổ sung 3.1.0 — thao tác Word trên tài liệu đang mở.
// Ý tưởng nhóm tiện ích (đọc số tiền, căn giữa bảng/ảnh, lặp dòng tiêu đề bảng,
// căn ô, giữ cùng đoạn sau, tô vàng chỗ trống) lấy cảm hứng từ add-in
// "Chuẩn hóa thể thức" của Nguyễn Ngọc Tiến (@tiennn.ict) — https://ngoctien.id.vn/
namespace wt {

std::wstring selectionText(IDispatch* app);
bool insertMoneyReading(IDispatch* app, const std::wstring& reading, std::wstring& error);

int countTables(IDispatch* app);
int centerTables(IDispatch* app);

int countInlineImages(IDispatch* app);
int centerImages(IDispatch* app);

int repeatHeaderRows(IDispatch* app);
int alignSelectionTables(IDispatch* app, bool centerBoth); // true: giữa ngang + dọc; false: trên
int keepWithNext(IDispatch* app);

int countPlaceholders(IDispatch* app);
int highlightPlaceholders(IDispatch* app);

} // namespace wt
