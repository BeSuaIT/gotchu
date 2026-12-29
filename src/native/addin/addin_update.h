#pragma once
#include <windows.h>
#include <string>

namespace addin_update {

// Kiểm tra tự động khi mở Word (tôn trọng thiết lập AutoUpdateCheck, tối đa 1 lần/24 giờ).
void startAutoCheck();

// Hộp thoại "Kiểm tra cập nhật": bật/tắt tự động + nút mở trang Releases (thủ công).
void showUpdateDialog(HINSTANCE hInst, HWND owner, bool autoCheckEnabled, bool& outAutoCheck);

bool autoCheckEnabled();
void setAutoCheckEnabled(bool enabled);

} // namespace addin_update
