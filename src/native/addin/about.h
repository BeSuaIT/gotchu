#pragma once
#include <windows.h>
#include <ole2.h>

// Hộp thoại "Thông tin Add-in": phiên bản, môi trường Word/Windows, đường dẫn cài đặt, giấy phép.
void showAboutDialog(HINSTANCE hInst, HWND owner, IDispatch* app);
