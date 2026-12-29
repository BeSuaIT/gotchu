#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>

namespace ui {

// Bảng màu Gọt Chữ 3.1 — phong cách Fluent/Office: nền trung tính nhẹ, thẻ trắng, nhấn xanh lá.
const COLORREF Cream = RGB(243, 245, 244);        // nền chung
const COLORREF FooterBg = RGB(235, 240, 237);     // dải chân hộp thoại
const COLORREF DarkGreen = RGB(18, 78, 51);       // dải tiêu đề
const COLORREF HeaderAccent = RGB(45, 158, 102);  // vạch nhấn dưới tiêu đề
const COLORREF Ink = RGB(27, 36, 32);
const COLORREF SoftInk = RGB(66, 77, 72);
const COLORREF Muted = RGB(96, 108, 102);
const COLORREF Green = RGB(21, 112, 70);
const COLORREF Amber = RGB(146, 92, 12);
const COLORREF Red = RGB(196, 44, 30);
const COLORREF RedDark = RGB(155, 32, 24);
const COLORREF BorderColor = RGB(212, 220, 216);
const COLORREF HeaderText = RGB(255, 255, 255);
const COLORREF HeaderSubText = RGB(212, 232, 222);
const COLORREF LinkRed = RGB(5, 99, 193);         // liên kết theo xanh Office
const COLORREF PanelBg = RGB(246, 248, 247);
const COLORREF White = RGB(255, 255, 255);

int dpiX();
int dpiY();
int sx(int px96);
int sy(int px96);

HFONT createFont(double points, bool bold = false, bool italic = false, bool underline = false, const wchar_t* face = L"Segoe UI");
void destroyFonts(HFONT* fonts, size_t count);

HWND control(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, DWORD exStyle, int id,
             int x96, int y96, int w96, int h96, HFONT font);
HWND label(HWND parent, int id, const std::wstring& text, int x96, int y96, int w96, int h96, HFONT font,
           DWORD extraStyle = 0);

void setText(HWND dlg, int id, const std::wstring& text);
std::wstring getText(HWND dlg, int id);
void setFont(HWND dlg, int id, HFONT font);
void enableControl(HWND dlg, int id, bool enabled);

void sizeDialogClient(HWND dlg, int clientW96, int clientH96);
void centerWindow(HWND hwnd, HWND owner);

void fillRectColor(HDC hdc, const RECT& rc, COLORREF color);
void drawTextLine(HDC hdc, const std::wstring& text, RECT rc, HFONT font, COLORREF color, UINT flags);

void setDialogIcon(HWND dlg, HINSTANCE instance, int iconId);
std::wstring messageText(HINSTANCE instance, UINT messageId);

} // namespace ui
