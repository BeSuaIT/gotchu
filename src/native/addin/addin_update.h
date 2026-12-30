#pragma once
#include <windows.h>
#include <string>

namespace addin_update {

// Gọi trong OnStartupComplete: hiện thông báo "cập nhật thành công" (nếu lần trước vừa tự cập nhật)
// rồi chạy kiểm tra cập nhật tự động (tối đa 1 lần/24 giờ) — nếu có bản mới sẽ tự tải và thay DLL.
void startAutoCheck();

// Hộp thoại "Kiểm tra cập nhật" (thủ công): kiểm tra bản mới, hiện changelog, cho bấm Cập nhật ngay.
void showUpdateDialog(HINSTANCE hInst, HWND owner);

bool autoCheckEnabled();
void setAutoCheckEnabled(bool enabled);

} // namespace addin_update
