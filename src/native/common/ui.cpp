#include "ui.h"
#include <cmath>

namespace ui {

int dpiX()
{
    HDC dc = GetDC(nullptr);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(nullptr, dc);
    return dpi > 0 ? dpi : 96;
}

int dpiY()
{
    HDC dc = GetDC(nullptr);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(nullptr, dc);
    return dpi > 0 ? dpi : 96;
}

int sx(int px96) { return MulDiv(px96, dpiX(), 96); }
int sy(int px96) { return MulDiv(px96, dpiY(), 96); }

HFONT createFont(double points, bool bold, bool italic, bool underline, const wchar_t* face)
{
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -MulDiv((int)std::lround(points * 10.0), dpiY(), 720);
    lf.lfWeight = bold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = italic ? TRUE : FALSE;
    lf.lfUnderline = underline ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    wcsncpy_s(lf.lfFaceName, face, _TRUNCATE);
    return CreateFontIndirectW(&lf);
}

void destroyFonts(HFONT* fonts, size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
        if (fonts[i]) { DeleteObject(fonts[i]); fonts[i] = nullptr; }
    }
}

HWND control(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, DWORD exStyle, int id,
             int x96, int y96, int w96, int h96, HFONT font)
{
    HWND h = CreateWindowExW(exStyle, cls, text, style, sx(x96), sy(y96), sx(w96), sy(h96),
                             parent, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    if (h && font) SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
    return h;
}

HWND label(HWND parent, int id, const std::wstring& text, int x96, int y96, int w96, int h96, HFONT font, DWORD extraStyle)
{
    return control(parent, L"STATIC", text.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | extraStyle, 0, id,
                   x96, y96, w96, h96, font);
}

void setText(HWND dlg, int id, const std::wstring& text)
{
    SetDlgItemTextW(dlg, id, text.c_str());
}

std::wstring getText(HWND dlg, int id)
{
    HWND h = GetDlgItem(dlg, id);
    if (!h) return L"";
    int len = GetWindowTextLengthW(h);
    std::wstring buf((size_t)len + 1, L'\0');
    int got = GetWindowTextW(h, &buf[0], len + 1);
    buf.resize((size_t)got);
    return buf;
}

void setFont(HWND dlg, int id, HFONT font)
{
    HWND h = GetDlgItem(dlg, id);
    if (h && font) SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
}

void enableControl(HWND dlg, int id, bool enabled)
{
    HWND h = GetDlgItem(dlg, id);
    if (h) EnableWindow(h, enabled ? TRUE : FALSE);
}

void sizeDialogClient(HWND dlg, int clientW96, int clientH96)
{
    int cw = sx(clientW96);
    int ch = sy(clientH96);
    DWORD style = (DWORD)GetWindowLongPtrW(dlg, GWL_STYLE);
    DWORD exStyle = (DWORD)GetWindowLongPtrW(dlg, GWL_EXSTYLE);
    RECT rc = { 0, 0, cw, ch };
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);
    SetWindowPos(dlg, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void centerWindow(HWND hwnd, HWND owner)
{
    RECT target = { 0, 0, 0, 0 };
    bool hasTarget = false;
    if (owner && IsWindow(owner) && IsWindowVisible(owner))
    {
        GetWindowRect(owner, &target);
        hasTarget = true;
    }
    else
    {
        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(mon, &mi))
        {
            target = mi.rcWork;
            hasTarget = true;
        }
    }
    RECT wr;
    GetWindowRect(hwnd, &wr);
    int w = wr.right - wr.left;
    int h = wr.bottom - wr.top;
    int x = hasTarget ? target.left + ((target.right - target.left) - w) / 2 : 0;
    int y = hasTarget ? target.top + ((target.bottom - target.top) - h) / 2 : 0;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void fillRectColor(HDC hdc, const RECT& rc, COLORREF color)
{
    SetBkColor(hdc, color);
    ExtTextOutW(hdc, 0, 0, ETO_OPAQUE, &rc, L"", 0, nullptr);
}

void drawTextLine(HDC hdc, const std::wstring& text, RECT rc, HFONT font, COLORREF color, UINT flags)
{
    HGDIOBJ old = font ? SelectObject(hdc, font) : nullptr;
    int oldMode = SetBkMode(hdc, TRANSPARENT);
    COLORREF oldColor = SetTextColor(hdc, color);
    DrawTextW(hdc, text.c_str(), (int)text.size(), &rc, flags);
    SetTextColor(hdc, oldColor);
    SetBkMode(hdc, oldMode);
    if (old) SelectObject(hdc, old);
}

void setDialogIcon(HWND dlg, HINSTANCE instance, int iconId)
{
    HICON big = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(iconId), IMAGE_ICON,
                                  GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    HICON small = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(iconId), IMAGE_ICON,
                                    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (big) SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)big);
    if (small) SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)small);
}

std::wstring messageText(HINSTANCE instance, UINT messageId)
{
    wchar_t* buf = nullptr;
    int len = LoadStringW(instance, messageId, (LPWSTR)&buf, 0);
    if (len <= 0 || !buf) return L"";
    return std::wstring(buf, (size_t)len);
}

} // namespace ui
