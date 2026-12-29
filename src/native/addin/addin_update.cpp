#include "addin_update.h"
#include "resource.h"
#include "localization.h"
#include "log.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include "../version.h"

#include <winhttp.h>
#include <shellapi.h>
#include <ctime>
#include <cstdlib>
#include <memory>
#include <vector>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")

namespace addin_update {
namespace {

const wchar_t* const kSettingsPath = L"Software\\BeSuaIT\\Gotchu";
const wchar_t* const kReleasesUrl = L"https://github.com/BeSuaIT/gotchu/releases";
const wchar_t* const kNotifyClass = L"GotchuUpdateNotifyWindow";
const UINT WM_APP_UPDATE_FOUND = WM_APP + 0x51;
const UINT WM_APP_UPDATE_NONE = WM_APP + 0x52;
const long long kCheckIntervalSeconds = 24 * 60 * 60;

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

struct NotifyData
{
    std::wstring version;
    std::wstring url;
};

bool readJsonStringField(const std::string& json, const std::string& key, std::string& out)
{
    out.clear();
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.size() || json[pos] != '"') return false;
    pos++;
    std::string value;
    while (pos < json.size())
    {
        char c = json[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < json.size())
        {
            char esc = json[pos++];
            switch (esc)
            {
            case 'n': value.push_back('\n'); break;
            case 'r': value.push_back('\r'); break;
            case 't': value.push_back('\t'); break;
            case 'u':
                if (pos + 4 <= json.size())
                {
                    unsigned code = 0;
                    for (int i = 0; i < 4; i++)
                    {
                        char h = json[pos++];
                        code <<= 4;
                        if (h >= '0' && h <= '9') code |= (unsigned)(h - '0');
                        else if (h >= 'a' && h <= 'f') code |= (unsigned)(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code |= (unsigned)(h - 'A' + 10);
                    }
                    if (code < 0x80) value.push_back((char)code);
                    else value.push_back('?');
                }
                break;
            default: value.push_back(esc); break;
            }
        }
        else
        {
            value.push_back(c);
        }
    }
    out = value;
    return true;
}

std::string httpGetLatestRelease(std::wstring& error)
{
    error.clear();
    std::string body;
    HINTERNET session = WinHttpOpen(L"Gotchu/" GOTCHU_VERSION_WSTR,
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { error = L"WinHttpOpen"; return body; }
    WinHttpSetTimeouts(session, 5000, 5000, 5000, 5000);
    HINTERNET connect = WinHttpConnect(session, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) { error = L"WinHttpConnect"; WinHttpCloseHandle(session); return body; }
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", L"/repos/BeSuaIT/gotchu/releases/latest",
                                           nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           WINHTTP_FLAG_SECURE);
    if (!request) { error = L"WinHttpOpenRequest"; WinHttpCloseHandle(connect); WinHttpCloseHandle(session); return body; }

    std::wstring headers = L"User-Agent: Gotchu/" GOTCHU_VERSION_WSTR L"\r\n"
                           L"Accept: application/vnd.github+json\r\n"
                           L"X-GitHub-Api-Version: 2022-11-28\r\n";
    BOOL ok = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(request, nullptr);
    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (ok)
    {
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
            status = 0;
        if (status != 200) { error = L"HTTP " + std::to_wstring(status); ok = FALSE; }
    }
    else
    {
        error = L"WinHTTP request failed";
    }
    if (ok)
    {
        const size_t kMaxBody = 256 * 1024;
        for (;;)
        {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { error = L"WinHttpQueryDataAvailable"; break; }
            if (available == 0) break;
            if (body.size() + available > kMaxBody) available = (DWORD)(kMaxBody - body.size());
            if (available == 0) break;
            std::vector<char> chunk(available);
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read)) { error = L"WinHttpReadData"; break; }
            if (read == 0) break;
            body.append(chunk.data(), read);
        }
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return body;
}

bool fetchLatestRelease(std::wstring& latestVersion, std::wstring& releaseUrl)
{
    std::wstring error;
    std::string body = httpGetLatestRelease(error);
    if (body.empty()) return false;
    std::string tag, url;
    if (!readJsonStringField(body, "tag_name", tag) || tag.empty()) return false;
    std::wstring tagW = trim(util::utf8ToWide(tag));
    if (!tagW.empty() && (tagW[0] == L'v' || tagW[0] == L'V')) tagW.erase(tagW.begin());
    if (tagW.empty()) return false;
    latestVersion = tagW;
    if (readJsonStringField(body, "html_url", url) && !url.empty())
        releaseUrl = util::utf8ToWide(url);
    else
        releaseUrl = kReleasesUrl;
    return true;
}

long long lastCheckTime()
{
    std::wstring value = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"LastUpdateCheck");
    if (value.empty()) return 0;
    return _wtoi64(value.c_str());
}

bool shouldAutoCheckNow()
{
    long long last = lastCheckTime();
    if (last <= 0) return true;
    long long now = (long long)std::time(nullptr);
    if (now < last) return true; // đồng hồ bị chỉnh lùi: cho phép kiểm tra lại
    return now - last >= kCheckIntervalSeconds;
}

void markCheckedNow()
{
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"LastUpdateCheck", std::to_wstring((long long)std::time(nullptr)));
}

struct CheckContext
{
    HWND notify = nullptr;
};

DWORD WINAPI checkThreadProc(LPVOID param)
{
    std::unique_ptr<CheckContext> ctx((CheckContext*)param);
    std::wstring latest, url;
    if (fetchLatestRelease(latest, url) && util::compareVersions(latest, GOTCHU_VERSION_WSTR) > 0)
    {
        NotifyData* data = new NotifyData{ latest, url };
        if (!PostMessageW(ctx->notify, WM_APP_UPDATE_FOUND, 0, (LPARAM)data)) delete data;
    }
    else
    {
        PostMessageW(ctx->notify, WM_APP_UPDATE_NONE, 0, 0);
    }
    return 0;
}

LRESULT CALLBACK notifyWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)wParam;
    switch (msg)
    {
    case WM_APP_UPDATE_FOUND:
    {
        std::unique_ptr<NotifyData> data((NotifyData*)lParam);
        if (data)
        {
            std::wstring text = loc::f(L"update.auto_new_version", { data->version, GOTCHU_VERSION_WSTR });
            if (MessageBoxW(nullptr, text.c_str(), loc::t(L"update.auto_new_title"), MB_OK | MB_ICONINFORMATION) == IDOK)
                ShellExecuteW(nullptr, L"open", data->url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
        DestroyWindow(hwnd);
        return 0;
    }
    case WM_APP_UPDATE_NONE:
        DestroyWindow(hwnd);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool ensureNotifyClass()
{
    static bool registered = false;
    if (registered) return true;
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = notifyWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kNotifyClass;
    if (RegisterClassW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
    {
        registered = true;
        return true;
    }
    return false;
}

// ---------- Hộp thoại Kiểm tra cập nhật ----------

struct UpdateDialogState
{
    HINSTANCE hInst = nullptr;
    bool autoCheck = true;
    HBRUSH brCream = nullptr;
    HBRUSH brHeader = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fVersion = nullptr;
    HFONT fBtn = nullptr;
    HICON logo = nullptr;

    void initGfx()
    {
        brCream = CreateSolidBrush(ui::Cream);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        fTitle = ui::createFont(15.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.0, false, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.75, false, false, false, L"Segoe UI");
        fVersion = ui::createFont(10.0, true, false, false, L"Segoe UI");
        fBtn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroyGfx()
    {
        HBRUSH brushes[] = { brCream, brHeader };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fBody, fSmall, fVersion, fBtn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brHeader = nullptr;
        fTitle = fSubtitle = fBody = fSmall = fVersion = fBtn = nullptr;
        logo = nullptr;
    }
};

UpdateDialogState* updateState(HWND hwnd) { return (UpdateDialogState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

INT_PTR CALLBACK UpdateDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UpdateDialogState* st = updateState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (UpdateDialogState*)lParam;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 620, 410);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"update.dialog_title"));
        st->initGfx();

        ui::label(hwnd, IDC_UPD_HEADING, loc::t(L"update.heading"), 70, 8, 530, 30, st->fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_SUBTITLE, loc::t(L"update.subtitle"), 72, 38, 530, 22, st->fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_VERSION, loc::f(L"update.current_version", { GOTCHU_VERSION_WSTR }), 24, 88, 572, 24, st->fVersion, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_INFO, loc::t(L"update.info"), 24, 122, 572, 116, st->fBody, SS_NOPREFIX);
        HWND chk = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"update.auto_check")).c_str(),
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_UPD_CHK_AUTO,
                               24, 252, 572, 24, st->fBody);
        SendMessageW(chk, BM_SETCHECK, st->autoCheck ? BST_CHECKED : BST_UNCHECKED, 0);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"update.btn_releases")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_UPD_BTN_RELEASES,
                    24, 304, 330, 38, st->fBtn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_UPD_BTN_CLOSE,
                    482, 304, 114, 38, st->fBtn);
        // Nền trắng cho vùng nội dung? Dùng màu cream thống nhất với các hộp thoại khác.
        SetFocus(chk);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_UPD_HEADING || id == IDC_UPD_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_UPD_HEADING ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->brHeader;
        }
        SetTextColor(hdc, id == IDC_UPD_VERSION ? ui::Green : ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->brCream;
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
        if (id == IDC_UPD_CHK_AUTO && code == BN_CLICKED)
        {
            st->autoCheck = SendMessageW(GetDlgItem(hwnd, IDC_UPD_CHK_AUTO), BM_GETCHECK, 0, 0) == BST_CHECKED;
            return TRUE;
        }
        if (id == IDC_UPD_BTN_RELEASES && code == BN_CLICKED)
        {
            HINSTANCE result = ShellExecuteW(hwnd, L"open", kReleasesUrl, nullptr, nullptr, SW_SHOWNORMAL);
            if ((INT_PTR)result <= 32)
            {
                std::wstring message = loc::f(L"update.open_failed", { util::win32ErrorText(GetLastError()) });
                MessageBoxW(hwnd, message.c_str(), loc::t(L"update.dialog_title"), MB_OK | MB_ICONERROR);
            }
            return TRUE;
        }
        if ((id == IDC_UPD_BTN_CLOSE || id == IDCANCEL || id == IDOK) && (code == BN_CLICKED || code == 0))
        {
            st->autoCheck = SendMessageW(GetDlgItem(hwnd, IDC_UPD_CHK_AUTO), BM_GETCHECK, 0, 0) == BST_CHECKED;
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        if (st)
        {
            st->autoCheck = SendMessageW(GetDlgItem(hwnd, IDC_UPD_CHK_AUTO), BM_GETCHECK, 0, 0) == BST_CHECKED;
            EndDialog(hwnd, IDOK);
        }
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

bool autoCheckEnabled()
{
    bool found = false;
    std::wstring value = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"AutoUpdateCheck", 0, &found);
    if (!found) return true;
    std::wstring v = toLower(trim(value));
    return !(v == L"0" || v == L"false" || v == L"off" || v == L"no");
}

void setAutoCheckEnabled(bool enabled)
{
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"AutoUpdateCheck", enabled ? L"1" : L"0");
}

void startAutoCheck()
{
    if (!autoCheckEnabled() || !shouldAutoCheckNow()) return;
    markCheckedNow();
    if (!ensureNotifyClass()) return;
    HWND notify = CreateWindowExW(0, kNotifyClass, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                  GetModuleHandleW(nullptr), nullptr);
    if (!notify) return;
    CheckContext* ctx = new CheckContext{ notify };
    HANDLE th = CreateThread(nullptr, 0, checkThreadProc, ctx, 0, nullptr);
    if (th) CloseHandle(th);
    else { delete ctx; DestroyWindow(notify); }
}

void showUpdateDialog(HINSTANCE hInst, HWND owner, bool autoCheckEnabledValue, bool& outAutoCheck)
{
    UpdateDialogState state;
    state.autoCheck = autoCheckEnabledValue;
    outAutoCheck = autoCheckEnabledValue;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_UPDATE), owner, UpdateDlgProc, (LPARAM)&state);
    state.destroyGfx();
    outAutoCheck = state.autoCheck;
}

} // namespace addin_update
