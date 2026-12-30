#include "about.h"
#include "resource.h"
#include "localization.h"
#include "dispatch.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../version.h"

#include <shellapi.h>
#include <string>

#pragma comment(lib, "shell32.lib")

namespace {

const wchar_t* const kProjectUrl = L"https://github.com/BeSuaIT/gotchu";

struct AboutState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    std::wstring infoText;
    HBRUSH brCream = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fBtn = nullptr;
    HICON logo = nullptr;

    void initGfx()
    {
        brCream = CreateSolidBrush(ui::Cream);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        fTitle = ui::createFont(15.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.0, false, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.75, false, false, false, L"Segoe UI");
        fBtn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroyGfx()
    {
        HBRUSH brushes[] = { brCream, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fBody, fSmall, fBtn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brHeader = brWhite = nullptr;
        fTitle = fSubtitle = fBody = fSmall = fBtn = nullptr;
        logo = nullptr;
    }
};

AboutState* aboutState(HWND hwnd) { return (AboutState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

std::wstring wordVersionString(IDispatch* app)
{
    if (!app) return L"?";
    std::wstring version, build;
    try { version = disp::toString(disp::getProp(app, L"Version")); } catch (...) {}
    try { build = disp::toString(disp::getProp(app, L"Build")); } catch (...) {}
    if (version.empty()) return L"?";
    if (!build.empty()) version += L" (build " + build + L")";
    return version;
}

std::wstring windowsVersionString()
{
    typedef LONG(WINAPI* RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
    RTL_OSVERSIONINFOW rovi;
    ZeroMemory(&rovi, sizeof(rovi));
    rovi.dwOSVersionInfoSize = sizeof(rovi);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    RtlGetVersionFn fn = ntdll ? (RtlGetVersionFn)GetProcAddress(ntdll, "RtlGetVersion") : nullptr;
    if (fn) fn(&rovi);
    if (rovi.dwMajorVersion == 0) return L"Windows";
    std::wstring out = L"Windows " + std::to_wstring(rovi.dwMajorVersion) + L"." + std::to_wstring(rovi.dwMinorVersion) +
                       L"." + std::to_wstring(rovi.dwBuildNumber);
    return out;
}

std::wstring buildInfoText(IDispatch* app, HINSTANCE hInst)
{
    (void)hInst;
    std::wstring bitness =
#ifdef _WIN64
        L"64-bit";
#else
        L"32-bit";
#endif
    std::wstring lang = loc::isEn() ? L"English" : L"Tiếng Việt";
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&buildInfoText, &self);
    std::wstring path = util::modulePath(self);
    return loc::f(L"about.info", { GOTCHU_VERSION_WSTR, wordVersionString(app), bitness, windowsVersionString(), lang, path });
}

bool copyTextToClipboard(HWND owner, const std::wstring& text)
{
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    bool ok = false;
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem)
    {
        void* dst = GlobalLock(mem);
        if (dst)
        {
            memcpy(dst, text.c_str(), bytes);
            GlobalUnlock(mem);
            if (SetClipboardData(CF_UNICODETEXT, mem)) ok = true;
            else GlobalFree(mem);
        }
        else GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

INT_PTR CALLBACK AboutDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    AboutState* st = aboutState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (AboutState*)lParam;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 600, 440);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"about.title"));
        st->initGfx();
        st->infoText = buildInfoText(st->app, st->hInst);

        ui::label(hwnd, IDC_ABOUT_TITLE, loc::t(L"about.heading"), 70, 8, 510, 30, st->fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_ABOUT_SUBTITLE, loc::t(L"about.subtitle"), 72, 38, 510, 22, st->fSubtitle, SS_NOPREFIX);
        HWND edit = ui::control(hwnd, L"EDIT", st->infoText.c_str(),
                                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | ES_NOHIDESEL,
                                WS_EX_CLIENTEDGE, IDC_ABOUT_INFO, 24, 86, 552, 272, st->fBody);
        (void)edit;
        ui::label(hwnd, IDC_ABOUT_STATUS, L"", 24, 368, 552, 18, st->fSmall, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", loc::t(L"about.btn_copy"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_ABOUT_BTN_COPY, 24, 390, 170, 36, st->fBtn);
        ui::control(hwnd, L"BUTTON", loc::t(L"about.btn_project"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_ABOUT_BTN_PROJECT, 204, 390, 170, 36, st->fBtn);
        ui::control(hwnd, L"BUTTON", loc::t(L"options.btn_close"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                    0, IDC_ABOUT_BTN_CLOSE, 486, 390, 90, 36, st->fBtn);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_ABOUT_TITLE || id == IDC_ABOUT_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_ABOUT_TITLE ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->brHeader;
        }
        SetTextColor(hdc, id == IDC_ABOUT_STATUS ? ui::Green : ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->brCream;
    }
    case WM_CTLCOLOREDIT:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::White);
        return (LRESULT)st->brWhite;
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->brCream;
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
        if (st->logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(14), st->logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_ABOUT_BTN_COPY && code == BN_CLICKED)
        {
            bool ok = copyTextToClipboard(hwnd, st->infoText);
            SetDlgItemTextW(hwnd, IDC_ABOUT_STATUS, loc::t(ok ? L"about.copied" : L"about.copy_failed"));
            return TRUE;
        }
        if (id == IDC_ABOUT_BTN_PROJECT && code == BN_CLICKED)
        {
            ShellExecuteW(hwnd, L"open", kProjectUrl, nullptr, nullptr, SW_SHOWNORMAL);
            return TRUE;
        }
        if ((id == IDC_ABOUT_BTN_CLOSE || id == IDCANCEL || id == IDOK) && (code == BN_CLICKED || code == 0))
        {
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        EndDialog(hwnd, IDOK);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

void showAboutDialog(HINSTANCE hInst, HWND owner, IDispatch* app)
{
    AboutState state;
    state.app = app;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_ABOUT), owner, AboutDlgProc, (LPARAM)&state);
    state.destroyGfx();
}
