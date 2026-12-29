#include "report.h"
#include "resource.h"
#include "localization.h"
#include "dispatch.h"
#include "log.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include "../version.h"

#include <commdlg.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <vector>
#include <string>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdiplus.lib")

namespace {

std::wstring escapeAmp(const std::wstring& s)
{
    std::wstring out;
    out.reserve(s.size() + 4);
    for (wchar_t c : s)
    {
        if (c == L'&') out += L"&&";
        else out.push_back(c);
    }
    return out;
}

struct ReportGfx
{
    HBRUSH brCream = nullptr;
    HBRUSH brFooter = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fSmallBold = nullptr;
    HFONT fButton = nullptr;
    HICON logo = nullptr;

    void init(HINSTANCE hInst)
    {
        brCream = CreateSolidBrush(ui::Cream);
        brFooter = CreateSolidBrush(ui::FooterBg);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        fTitle = ui::createFont(15.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.0, false, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.5, false, false, false, L"Segoe UI");
        fSmallBold = ui::createFont(8.75, true, false, false, L"Segoe UI");
        fButton = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroy()
    {
        HBRUSH brushes[] = { brCream, brFooter, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fBody, fSmall, fSmallBold, fButton };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brFooter = brHeader = brWhite = nullptr;
        fTitle = fSubtitle = fBody = fSmall = fSmallBold = fButton = nullptr;
        logo = nullptr;
    }
};

struct ReportResult
{
    bool sent = false;
    bool imageProvided = false;
    bool imageCopied = false;
};

struct ReportState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    ReportResult* result = nullptr;
    ReportGfx gfx;
    HWND dlg = nullptr;
    int footerTop = 574;
};

ReportState* reportState(HWND hwnd) { return (ReportState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

bool looksLikeEmail(const std::wstring& raw)
{
    std::wstring s = trim(raw);
    if (s.empty()) return true;
    if (s.find_first_of(L" \t\r\n") != std::wstring::npos) return false;
    size_t at = s.find(L'@');
    if (at == std::wstring::npos || at == 0 || at + 1 >= s.size()) return false;
    if (s.find(L'@', at + 1) != std::wstring::npos) return false;
    size_t dot = s.find(L'.', at + 1);
    if (dot == std::wstring::npos || dot == at + 1 || dot + 1 >= s.size()) return false;
    return true;
}

bool fileStartsWith(const std::vector<unsigned char>& data, const unsigned char* prefix, size_t len)
{
    if (data.size() < len) return false;
    for (size_t i = 0; i < len; i++) if (data[i] != prefix[i]) return false;
    return true;
}

// Sao chép ảnh vào clipboard dưới dạng CF_DIB (24-bit, nền trắng) và thêm định dạng PNG nếu có.
bool copyImageToClipboard(const std::wstring& path)
{
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return false;
    bool ok = false;
    HBITMAP hbm = nullptr;
    {
        Gdiplus::Bitmap bmp(path.c_str());
        if (bmp.GetLastStatus() == Gdiplus::Ok)
            bmp.GetHBITMAP(Gdiplus::Color(255, 255, 255, 255), &hbm);
    }
    if (hbm)
    {
        BITMAP bm;
        ZeroMemory(&bm, sizeof(bm));
        if (GetObjectW(hbm, sizeof(bm), &bm) && bm.bmWidth > 0 && bm.bmHeight > 0)
        {
            int width = bm.bmWidth;
            int height = bm.bmHeight;
            int stride = ((width * 3 + 3) / 4) * 4;
            DWORD imageSize = (DWORD)(stride * height);
            BITMAPINFO bi;
            ZeroMemory(&bi, sizeof(bi));
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = width;
            bi.bmiHeader.biHeight = height;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 24;
            bi.bmiHeader.biCompression = BI_RGB;
            bi.bmiHeader.biSizeImage = imageSize;

            HGLOBAL dib = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + imageSize);
            if (dib)
            {
                unsigned char* mem = (unsigned char*)GlobalLock(dib);
                if (mem)
                {
                    memcpy(mem, &bi.bmiHeader, sizeof(BITMAPINFOHEADER));
                    HDC hdc = GetDC(nullptr);
                    int rows = GetDIBits(hdc, hbm, 0, (UINT)height, mem + sizeof(BITMAPINFOHEADER), &bi, DIB_RGB_COLORS);
                    ReleaseDC(nullptr, hdc);
                    GlobalUnlock(dib);
                    if (rows == height)
                    {
                        std::vector<unsigned char> pngBytes;
                        const bool hasPng = util::readFileBytes(path, pngBytes) && pngBytes.size() > 8 &&
                                            fileStartsWith(pngBytes, (const unsigned char*)"\x89PNG\r\n\x1A\n", 8);
                        bool opened = false;
                        for (int attempt = 0; attempt < 8 && !opened; attempt++)
                        {
                            opened = OpenClipboard(nullptr) != 0;
                            if (!opened) Sleep(30);
                        }
                        if (opened)
                        {
                            EmptyClipboard();
                            bool owned = SetClipboardData(CF_DIB, dib) != nullptr;
                            if (owned) ok = true; else GlobalFree(dib);
                            if (hasPng)
                            {
                                UINT pngFmt = RegisterClipboardFormatW(L"PNG");
                                if (pngFmt)
                                {
                                    HGLOBAL pngMem = GlobalAlloc(GMEM_MOVEABLE, pngBytes.size());
                                    if (pngMem)
                                    {
                                        void* dst = GlobalLock(pngMem);
                                        if (dst)
                                        {
                                            memcpy(dst, pngBytes.data(), pngBytes.size());
                                            GlobalUnlock(pngMem);
                                            if (!SetClipboardData(pngFmt, pngMem)) GlobalFree(pngMem);
                                        }
                                        else GlobalFree(pngMem);
                                    }
                                }
                            }
                            CloseClipboard();
                        }
                        else
                        {
                            GlobalFree(dib);
                        }
                    }
                    else
                    {
                        GlobalFree(dib);
                    }
                }
                else
                {
                    GlobalFree(dib);
                }
            }
        }
        DeleteObject(hbm);
    }
    Gdiplus::GdiplusShutdown(token);
    return ok;
}

std::wstring urlEncode(const std::wstring& text)
{
    static const wchar_t* kHex = L"0123456789ABCDEF";
    std::string utf8 = util::wideToUtf8(text);
    std::wstring out;
    out.reserve(utf8.size() * 2);
    for (unsigned char c : utf8)
    {
        bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                          c == '-' || c == '_' || c == '.' || c == '~';
        if (unreserved)
        {
            out.push_back((wchar_t)c);
        }
        else
        {
            out.push_back(L'%');
            out.push_back(kHex[c >> 4]);
            out.push_back(kHex[c & 0x0F]);
        }
    }
    return out;
}

std::wstring encodeWithLimit(const std::wstring& text, size_t maxEncoded, bool& truncated)
{
    truncated = false;
    std::wstring encoded = urlEncode(text);
    if (encoded.size() <= maxEncoded) return encoded;
    truncated = true;
    size_t lo = 0, hi = text.size();
    while (lo < hi)
    {
        size_t mid = (lo + hi + 1) / 2;
        size_t adjust = mid;
        if (adjust > 1 && adjust <= text.size() && text[adjust - 1] >= 0xD800 && text[adjust - 1] <= 0xDBFF) adjust--;
        if (urlEncode(text.substr(0, adjust)).size() <= maxEncoded) lo = adjust;
        else hi = adjust - 1;
    }
    return urlEncode(text.substr(0, lo));
}

std::wstring wordVersionString(IDispatch* app)
{
    if (!app) return L"?";
    try
    {
        std::wstring version = disp::toString(disp::getProp(app, L"Version"));
        std::wstring build = disp::toString(disp::getProp(app, L"Build"));
        if (!build.empty()) version += L" (build " + build + L")";
        return version.empty() ? L"?" : version;
    }
    catch (...)
    {
        return L"?";
    }
}

std::wstring buildIssueBody(ReportState* st, const std::wstring& email, const std::wstring& details)
{
    std::wstring body;
    body += loc::t(L"report.body.heading");
    body += L"\r\n\r\n";
    body += details;
    body += L"\r\n\r\n";
    if (!email.empty())
    {
        body += loc::t(L"report.body.email");
        body += L": ";
        body += email;
        body += L"\r\n\r\n";
    }
    body += L"---\r\n";
    body += L"**";
    body += loc::t(L"report.body.system");
    body += L"**\r\n\r\n";
    body += L"- ";
    body += loc::t(L"report.body.app_version");
    body += L": ";
    body += GOTCHU_VERSION_WSTR;
    body += L"\r\n";
    body += L"- ";
    body += loc::t(L"report.body.word_version");
    body += L": ";
    body += wordVersionString(st->app);
    body += L"\r\n";
    body += L"- ";
    body += loc::t(L"report.body.ui_language");
    body += L": ";
    body += loc::g_lang;
    body += L"\r\n";
    return body;
}

void browseImage(HWND dlg)
{
    wchar_t path[32768] = { 0 };
    std::wstring filter = loc::t(L"report.image_filter");
    filter.push_back(L'\0');
    filter += L"*.png;*.jpg;*.jpeg;*.gif;*.bmp";
    filter.push_back(L'\0');
    filter += loc::t(L"options.settings.filter_all");
    filter.push_back(L'\0');
    filter += L"*.*";
    filter.push_back(L'\0');
    filter.push_back(L'\0');
    std::wstring title = loc::t(L"report.image_browse");
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = dlg;
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = path;
    ofn.nMaxFile = (DWORD)_countof(path);
    ofn.lpstrTitle = title.c_str();
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return;
    SetDlgItemTextW(dlg, IDC_REP_IMAGE, path);
}

void showFieldError(HWND dlg, const wchar_t* key, int controlId)
{
    MessageBoxW(dlg, loc::t(key), loc::t(L"report.window_title"), MB_OK | MB_ICONINFORMATION);
    HWND h = GetDlgItem(dlg, controlId);
    if (h) SetFocus(h);
}

void submitReport(HWND hwnd, ReportState* st)
{
    std::wstring email = trim(ui::getText(hwnd, IDC_REP_EMAIL));
    std::wstring title = trim(ui::getText(hwnd, IDC_REP_TITLE));
    std::wstring details = trim(ui::getText(hwnd, IDC_REP_DETAILS));
    std::wstring imagePath = trim(ui::getText(hwnd, IDC_REP_IMAGE));

    if (!looksLikeEmail(email)) { showFieldError(hwnd, L"report.email_invalid", IDC_REP_EMAIL); return; }
    if (title.empty()) { showFieldError(hwnd, L"report.title_empty", IDC_REP_TITLE); return; }
    if (details.empty()) { showFieldError(hwnd, L"report.details_empty", IDC_REP_DETAILS); return; }
    if (!imagePath.empty() && !util::fileExists(imagePath))
    {
        std::wstring msg = loc::f(L"report.image_missing", { imagePath });
        MessageBoxW(hwnd, msg.c_str(), loc::t(L"report.window_title"), MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(hwnd, IDC_REP_IMAGE));
        return;
    }

    bool imageProvided = !imagePath.empty();
    bool imageCopied = false;
    if (imageProvided) imageCopied = copyImageToClipboard(imagePath);

    std::wstring body = buildIssueBody(st, email, details);
    const size_t kMaxTitleEncoded = 400;
    const size_t kMaxBodyEncoded = 5800;
    bool titleTruncated = false, bodyTruncated = false;
    std::wstring titleEnc = encodeWithLimit(title, kMaxTitleEncoded, titleTruncated);
    std::wstring bodyEnc = encodeWithLimit(body, kMaxBodyEncoded, bodyTruncated);
    if (bodyTruncated)
    {
        std::wstring marker = L"\r\n\r\n";
        marker += loc::t(L"report.body.truncated");
        bodyEnc += urlEncode(marker);
    }
    std::wstring url = L"https://github.com/BeSuaIT/gotchu/issues/new?title=" + titleEnc + L"&body=" + bodyEnc;
    HINSTANCE result = ShellExecuteW(hwnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32)
    {
        std::wstring msg = loc::f(L"report.browser_failed", { util::win32ErrorText(GetLastError()) });
        MessageBoxW(hwnd, msg.c_str(), loc::t(L"report.window_title"), MB_OK | MB_ICONERROR);
        return;
    }

    // Ghi lại kết quả (kể cả ảnh đã sao chép hay chưa) để hiển thị hướng dẫn sau khi đóng hộp thoại.
    // Lưu tạm vào state; showReportDialog đọc sau khi DialogBoxParam trả về.
    st->result->sent = true;
    st->result->imageProvided = imageProvided;
    st->result->imageCopied = imageCopied;
    EndDialog(hwnd, IDOK);
}

INT_PTR CALLBACK ReportDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    ReportState* st = reportState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (ReportState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 700, 670);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"report.window_title"));
        st->gfx.init(st->hInst);
        ReportGfx& g = st->gfx;

        ui::label(hwnd, IDC_REP_HEADING, loc::t(L"report.heading"), 68, 8, 610, 30, g.fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_REP_SUBTITLE, loc::t(L"report.subtitle"), 70, 38, 610, 22, g.fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_REP_NOTE, loc::t(L"report.note"), 24, 82, 652, 48, g.fSmall, SS_NOPREFIX);

        ui::label(hwnd, IDC_REP_EMAIL_LABEL, loc::t(L"report.email_label"), 24, 134, 652, 18, g.fSmallBold, SS_NOPREFIX);
        HWND email = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 WS_EX_CLIENTEDGE, IDC_REP_EMAIL, 24, 154, 652, 24, g.fBody);
        SendMessageW(email, EM_SETLIMITTEXT, 254, 0);

        ui::label(hwnd, IDC_REP_TITLE_LABEL, loc::t(L"report.title_label"), 24, 188, 652, 18, g.fSmallBold, SS_NOPREFIX);
        HWND title = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 WS_EX_CLIENTEDGE, IDC_REP_TITLE, 24, 208, 652, 24, g.fBody);
        SendMessageW(title, EM_SETLIMITTEXT, 150, 0);

        ui::label(hwnd, IDC_REP_DETAILS_LABEL, loc::t(L"report.details_label"), 24, 242, 652, 18, g.fSmallBold, SS_NOPREFIX);
        HWND details = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL |
                                   ES_WANTRETURN | WS_VSCROLL | ES_NOHIDESEL,
                                   WS_EX_CLIENTEDGE, IDC_REP_DETAILS, 24, 262, 652, 170, g.fBody);
        SendMessageW(details, EM_SETLIMITTEXT, 8000, 0);

        ui::label(hwnd, IDC_REP_IMAGE_LABEL, loc::t(L"report.image_label"), 24, 444, 652, 18, g.fSmallBold, SS_NOPREFIX);
        ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                    WS_EX_CLIENTEDGE, IDC_REP_IMAGE, 24, 464, 420, 24, g.fBody);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"report.image_browse")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_REP_BROWSE, 452, 462, 132, 28, g.fButton);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"report.image_clear")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_REP_CLEAR, 592, 462, 84, 28, g.fButton);
        ui::label(hwnd, IDC_REP_IMAGE_NOTE, loc::t(L"report.image_note"), 24, 500, 652, 30, g.fSmall, SS_NOPREFIX);

        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"report.cancel")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_REP_BTN_CANCEL, 392, 590, 108, 38, g.fButton);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"report.send")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_REP_BTN_SEND, 510, 590, 166, 38, g.fButton);
        SetFocus(email);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_REP_HEADING || id == IDC_REP_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_REP_HEADING ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->gfx.brHeader;
        }
        if (id == IDC_REP_NOTE || id == IDC_REP_IMAGE_NOTE)
        {
            SetTextColor(hdc, ui::Muted);
            SetBkColor(hdc, ui::Cream);
            return (LRESULT)st->gfx.brCream;
        }
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->gfx.brCream;
    }
    case WM_CTLCOLOREDIT:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::White);
        return (LRESULT)st->gfx.brWhite;
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->gfx.brCream;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        if (!st) break;
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        ui::fillRectColor(hdc, rc, ui::Cream);
        RECT header = { 0, 0, rc.right, ui::sy(68) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        RECT footer = { 0, ui::sy(st->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(st->footerTop), rc.right, ui::sy(st->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (st->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(14), st->gfx.logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_REP_BROWSE && code == BN_CLICKED) { browseImage(hwnd); return TRUE; }
        if (id == IDC_REP_CLEAR && code == BN_CLICKED) { SetDlgItemTextW(hwnd, IDC_REP_IMAGE, L""); return TRUE; }
        if (id == IDC_REP_BTN_SEND && code == BN_CLICKED) { submitReport(hwnd, st); return TRUE; }
        if ((id == IDC_REP_BTN_CANCEL || id == IDCANCEL) && code == BN_CLICKED) { EndDialog(hwnd, IDCANCEL); return TRUE; }
        break;
    }
    case WM_CLOSE:
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

void showReportDialog(HINSTANCE hInst, HWND owner, IDispatch* app)
{
    ReportResult result;
    ReportState state;
    state.app = app;
    state.result = &result;
    INT_PTR ret = DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_REPORT), owner, ReportDlgProc, (LPARAM)&state);
    state.gfx.destroy();
    if (ret == IDOK && result.sent)
    {
        if (result.imageProvided)
        {
            if (result.imageCopied)
            {
                MessageBoxW(owner, loc::t(L"report.after_send_image"), loc::t(L"report.window_title"), MB_OK | MB_ICONINFORMATION);
            }
            else
            {
                std::wstring msg = std::wstring(loc::t(L"report.image_copy_failed")) + L"\r\n\r\n" + loc::t(L"report.after_send");
                MessageBoxW(owner, msg.c_str(), loc::t(L"report.window_title"), MB_OK | MB_ICONWARNING);
            }
        }
        else
        {
            MessageBoxW(owner, loc::t(L"report.after_send"), loc::t(L"report.window_title"), MB_OK | MB_ICONINFORMATION);
        }
    }
}
