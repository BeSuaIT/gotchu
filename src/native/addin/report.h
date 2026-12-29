#pragma once
#include <windows.h>
#include <ole2.h>

// Hộp thoại báo lỗi / đề xuất: nhập email, tên issue, chi tiết, ảnh đính kèm;
// mở trang GitHub Issues với nội dung điền sẵn và sao chép ảnh vào clipboard để dán.
void showReportDialog(HINSTANCE hInst, HWND owner, IDispatch* app);
