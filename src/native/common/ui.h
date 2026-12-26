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

// Bảng màu Gọt Chữ
const COLORREF Cream = RGB(250, 247, 240);
const COLORREF FooterBg = RGB(245, 240, 230);
const COLORREF DarkGreen = RGB(30, 52, 42);
const COLORREF Ink = RGB(29, 38, 34);
const COLORREF SoftInk = RGB(60, 70, 64);
const COLORREF Muted = RGB(79, 90, 84);
const COLORREF Green = RGB(30, 91, 69);
const COLORREF Amber = RGB(120, 82, 22);
const COLORREF Red = RGB(179, 38, 30);
const COLORREF RedDark = RGB(142, 27, 22);
const COLORREF BorderColor = RGB(180, 165, 140);
const COLORREF HeaderText = RGB(255, 253, 248);
const COLORREF HeaderSubText = RGB(232, 224, 207);
const COLORREF LinkRed = RGB(142, 27, 22);
const COLORREF PanelBg = RGB(251, 247, 238);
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
