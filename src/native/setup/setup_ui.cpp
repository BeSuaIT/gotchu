#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include <memory>

#include "resource.h"
#include "installer.h"
#include "update.h"
#include "setup_strings.h"
#include "../version.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "version.lib")

namespace {

std::wstring g_cmdLanguage; // /lang=vi|en (dùng cho cả GUI lẫn /silent)

#define WM_APP_START_CHECK (WM_APP + 1)
#define WM_APP_CHECK_DONE (WM_APP + 2)
#define WM_APP_PROGRESS_UPDATE (WM_APP + 3)
#define WM_APP_DOWNLOAD_DONE (WM_APP + 4)

struct SetupState
{
    HINSTANCE hInst = nullptr;
    HWND dlg = nullptr;
    HBRUSH brCream = nullptr;
    HBRUSH brFooter = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fLangLabel = nullptr;
    HFONT fHeadline = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fTiny = nullptr;
    HFONT fLink = nullptr;
    HFONT fInfo = nullptr;
    HFONT fUpdate = nullptr;
    HFONT fBtn = nullptr;
    HICON logo = nullptr;
    int footerTop = 0;
    std::wstring lang = L"vi";
    install::InstalledInfo installed;
    bool busy = false;
    bool updateInProgress = false;
    bool manualCheck = false;
    bool checkOk = false;
    bool installerUpdate = false;
    bool addinUpdate = false;
    std::wstring latestVersion;
    std::wstring notesSummary;
    std::wstring statusKey;
    std::vector<std::wstring> statusArgs;
    std::wstring statusText;
    updater::UpdateInfo pending;

    void initGfx()
    {
        brCream = CreateSolidBrush(ui::Cream);
        brFooter = CreateSolidBrush(ui::FooterBg);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        fTitle = ui::createFont(22.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.5, false, false, false, L"Segoe UI");
        fLangLabel = ui::createFont(8.5, false, false, false, L"Segoe UI");
        fHeadline = ui::createFont(14.5, true, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.75, false, false, false, L"Segoe UI");
        fTiny = ui::createFont(8.0, false, false, false, L"Segoe UI");
        fLink = ui::createFont(9.0, false, false, true, L"Segoe UI");
        fInfo = ui::createFont(9.5, false, false, false, L"Segoe UI");
        fUpdate = ui::createFont(9.5, true, false, false, L"Segoe UI");
        fBtn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(54), ui::sy(54), LR_DEFAULTCOLOR);
    }

    void destroyGfx()
    {
        HBRUSH brushes[] = { brCream, brFooter, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fLangLabel, fHeadline, fBody, fSmall, fTiny, fLink, fInfo, fUpdate, fBtn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brFooter = brHeader = brWhite = nullptr;
        fTitle = fSubtitle = fLangLabel = fHeadline = fBody = fSmall = fTiny = fLink = fInfo = fUpdate = fBtn = nullptr;
        logo = nullptr;
    }
};

SetupState* getState(HWND hwnd) { return (SetupState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

void updateButtons(HWND hwnd, SetupState* st)
{
    bool locked = st->busy || st->updateInProgress;
    // Bộ cài có bản mới: khóa cài/gỡ/mở Word cho tới khi người dùng cập nhật bộ cài trước.
    bool blocked = st->checkOk && st->installerUpdate;
    EnableWindow(GetDlgItem(hwnd, IDC_BTN_INSTALL), (!locked && !blocked) ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hwnd, IDC_BTN_UNINSTALL), (!locked && !blocked && st->installed.registered) ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hwnd, IDC_BTN_OPEN_WORD), (!locked && !blocked && st->installed.registered) ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hwnd, IDC_BTN_UPDATE), (!locked && blocked) ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hwnd, IDC_LINK_UPDATE), !locked);
    EnableWindow(GetDlgItem(hwnd, IDC_LANG_COMBO), !locked);
    EnableWindow(GetDlgItem(hwnd, IDC_BTN_CLOSE), !st->busy);
}

void refreshInfo(HWND hwnd, SetupState* st)
{
    st->installed = install::installedInfo();
    install::OfficeInfo office = install::detectOffice();
    std::wstring wordValue;
    if (!office.found)
    {
        wordValue = setup_loc::t(L"word.not_found");
    }
    else
    {
        std::wstring bitness = office.is64 ? L"64-bit" : L"32-bit";
        std::wstring edition = office.edition;
        if (edition.empty() && office.major == 16) edition = setup_loc::t(L"word.edition.16plus");
        if (!edition.empty())
        {
            if (office.edition == L"Microsoft 365")
                wordValue = L"Microsoft 365 (" + bitness + L")";
            else
                wordValue = setup_loc::f(L"word.detected_version", { edition, bitness });
        }
        else
        {
            wordValue = setup_loc::t(office.is64 ? L"word.detected64" : L"word.detected32");
        }
    }
    bool haveLatest = st->checkOk && !st->latestVersion.empty();
    std::wstring installedVer = st->installed.version.empty() ? L"?" : st->installed.version;
    std::wstring installedValue;
    if (!st->installed.registered) installedValue = setup_loc::t(L"installed.no");
    else if (haveLatest && util::compareVersions(st->latestVersion, installedVer) > 0)
        installedValue = setup_loc::f(L"info.installed_update", { installedVer, st->latestVersion });
    else if (haveLatest)
        installedValue = setup_loc::f(L"info.installed_latest", { installedVer });
    else
        installedValue = setup_loc::f(L"installed.yes", { installedVer });

    SetDlgItemTextW(hwnd, IDC_INFO_INSTALLER,
                    (haveLatest ? setup_loc::f(L"info.installer_latest", { install::version3(), st->latestVersion })
                                : setup_loc::f(L"info.installer", { install::version3() })).c_str());
    SetDlgItemTextW(hwnd, IDC_INFO_WORD, setup_loc::f(L"info.word", { wordValue }).c_str());
    SetDlgItemTextW(hwnd, IDC_INFO_INSTALLED, setup_loc::f(L"info.installed", { installedValue }).c_str());
    SetDlgItemTextW(hwnd, IDC_BTN_INSTALL, setup_loc::t(st->addinUpdate ? L"update.btn_update_addin" : (st->installed.registered ? L"btn.reinstall" : L"btn.install")));
    SetDlgItemTextW(hwnd, IDC_BTN_UNINSTALL, setup_loc::t(L"btn.uninstall"));
    updateButtons(hwnd, st);
}

// Cập nhật khối "có bản cập nhật" (bộ cài hoặc Add-in) kèm changelog; khóa thao tác nếu bộ cài cần cập nhật.
void applyUpdatePanel(HWND hwnd, SetupState* st)
{
    st->installed = install::installedInfo();
    bool haveLatest = st->checkOk && !st->latestVersion.empty();
    st->installerUpdate = haveLatest && util::compareVersions(st->latestVersion, install::version3()) > 0;
    st->addinUpdate = haveLatest && !st->installerUpdate && st->installed.registered &&
                      util::compareVersions(st->latestVersion, st->installed.version.empty() ? L"0" : st->installed.version) > 0;

    std::wstring title;
    if (st->installerUpdate)
        title = setup_loc::f(L"update.installer_title", { st->latestVersion });
    else if (st->addinUpdate)
        title = setup_loc::f(L"update.addin_title", { st->latestVersion, st->installed.version });

    HWND titleCtl = GetDlgItem(hwnd, IDC_UPDATE_TITLE);
    HWND labelCtl = GetDlgItem(hwnd, IDC_UPDATE_NOTES_LABEL);
    HWND notesCtl = GetDlgItem(hwnd, IDC_UPDATE_NOTES);
    HWND btnUpd = GetDlgItem(hwnd, IDC_BTN_UPDATE);
    bool show = !title.empty();
    if (titleCtl) { SetWindowTextW(titleCtl, title.c_str()); ShowWindow(titleCtl, show ? SW_SHOW : SW_HIDE); }
    if (labelCtl)
    {
        SetWindowTextW(labelCtl, setup_loc::f(L"update.whats_new", { st->latestVersion }).c_str());
        ShowWindow(labelCtl, show ? SW_SHOW : SW_HIDE);
    }
    if (notesCtl)
    {
        if (show)
        {
            std::wstring notes = st->notesSummary.empty() ? setup_loc::t(L"update.no_notes") : st->notesSummary;
            SetWindowTextW(notesCtl, notes.c_str());
            // Có nút "Cập nhật bộ cài" thì thu hẹp ô changelog; cập nhật Add-in thì dùng hết chiều ngang.
            int w = st->installerUpdate ? 576 : 704;
            SetWindowPos(notesCtl, nullptr, 0, 0, ui::sx(w), ui::sy(86), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        ShowWindow(notesCtl, show ? SW_SHOW : SW_HIDE);
    }
    if (btnUpd)
    {
        SetWindowTextW(btnUpd, setup_loc::t(L"update.btn_update_installer"));
        ShowWindow(btnUpd, st->installerUpdate ? SW_SHOW : SW_HIDE);
    }
    refreshInfo(hwnd, st);
}

void renderStatus(HWND hwnd, SetupState* st)
{
    if (st->statusKey.empty()) st->statusText.clear();
    else if (st->statusArgs.empty()) st->statusText = setup_loc::t(st->statusKey.c_str());
    else st->statusText = setup_loc::f(st->statusKey.c_str(), st->statusArgs);
    SetDlgItemTextW(hwnd, IDC_UPDATE_STATUS, st->statusText.c_str());
}

void applyLanguage(HWND hwnd, SetupState* st)
{
    SetWindowTextW(hwnd, setup_loc::t(L"app.window_title"));
    SetDlgItemTextW(hwnd, IDC_HEADER_TITLE, L"Gọt Chữ");
    SetDlgItemTextW(hwnd, IDC_HEADER_SUBTITLE, setup_loc::t(L"app.subtitle"));
    SetDlgItemTextW(hwnd, IDC_LANG_LABEL, setup_loc::t(L"lang.label"));
    SetDlgItemTextW(hwnd, IDC_HEADLINE, setup_loc::t(L"headline"));
    SetDlgItemTextW(hwnd, IDC_INTRO, setup_loc::t(L"intro"));
    SetDlgItemTextW(hwnd, IDC_BULLETS, setup_loc::t(L"bullets"));
    SetDlgItemTextW(hwnd, IDC_LANG_NOTE, setup_loc::t(L"lang.note"));
    SetDlgItemTextW(hwnd, IDC_LINK_UPDATE, setup_loc::t(L"update.link"));
    SetDlgItemTextW(hwnd, IDC_BTN_OPEN_WORD, setup_loc::t(L"btn.open_word"));
    SetDlgItemTextW(hwnd, IDC_BTN_CLOSE, setup_loc::t(L"btn.close"));
    SetDlgItemTextW(hwnd, IDC_CREDITS, setup_loc::t(L"credits"));
    renderStatus(hwnd, st);
    applyUpdatePanel(hwnd, st);
}

void setProgressMode(HWND hwnd, int mode)
{
    HWND bar = GetDlgItem(hwnd, IDC_PROGRESS);
    if (!bar) return;
    LONG_PTR style = GetWindowLongPtrW(bar, GWL_STYLE);
    if (mode == 1)
    {
        SetWindowLongPtrW(bar, GWL_STYLE, style | PBS_MARQUEE);
        SendMessageW(bar, PBM_SETMARQUEE, TRUE, 30);
        ShowWindow(bar, SW_SHOW);
    }
    else if (mode == 2)
    {
        SendMessageW(bar, PBM_SETMARQUEE, FALSE, 0);
        SetWindowLongPtrW(bar, GWL_STYLE, style & ~PBS_MARQUEE);
        SendMessageW(bar, PBM_SETRANGE32, 0, 100);
        SendMessageW(bar, PBM_SETPOS, 0, 0);
        ShowWindow(bar, SW_SHOW);
    }
    else
    {
        SendMessageW(bar, PBM_SETMARQUEE, FALSE, 0);
        SetWindowLongPtrW(bar, GWL_STYLE, style & ~PBS_MARQUEE);
        ShowWindow(bar, SW_HIDE);
    }
}

void setStatus(HWND hwnd, SetupState* st, const wchar_t* key, const std::vector<std::wstring>& args = {})
{
    st->statusKey = key;
    st->statusArgs = args;
    renderStatus(hwnd, st);
}

// ---------------------------------------------------------------------------
// Luồng kiểm tra cập nhật & tải bộ cài mới
// ---------------------------------------------------------------------------

struct CheckOutcome
{
    bool found = false;
    bool hasError = false;
    std::wstring error;
    updater::UpdateInfo info;
};

DWORD WINAPI checkThreadProc(LPVOID param)
{
    HWND hwnd = (HWND)param;
    CheckOutcome* out = new CheckOutcome();
    out->found = updater::check(out->info, out->error);
    out->hasError = !out->found && !out->error.empty();
    PostMessageW(hwnd, WM_APP_CHECK_DONE, 0, (LPARAM)out);
    return 0;
}

struct DownloadContext
{
    HWND hwnd;
    updater::UpdateInfo info;
};

struct DownloadOutcome
{
    bool ok = false;
    std::wstring path;
    std::wstring error;
};

DWORD WINAPI downloadThreadProc(LPVOID param)
{
    DownloadContext* ctx = (DownloadContext*)param;
    HWND hwnd = ctx->hwnd;
    DownloadOutcome* out = new DownloadOutcome();
    out->path = updater::download(ctx->info,
        [hwnd](int percent) { PostMessageW(hwnd, WM_APP_PROGRESS_UPDATE, (WPARAM)percent, 0); },
        out->error);
    out->ok = !out->path.empty();
    delete ctx;
    PostMessageW(hwnd, WM_APP_DOWNLOAD_DONE, 0, (LPARAM)out);
    return 0;
}

void startCheck(HWND hwnd, SetupState* st, bool manual)
{
    if (st->updateInProgress) return;
    st->updateInProgress = true;
    st->manualCheck = manual;
    updateButtons(hwnd, st);
    setProgressMode(hwnd, 1);
    setStatus(hwnd, st, L"update.checking");
    HANDLE th = CreateThread(nullptr, 0, checkThreadProc, hwnd, 0, nullptr);
    if (th) CloseHandle(th);
    else { st->updateInProgress = false; setProgressMode(hwnd, 0); updateButtons(hwnd, st); }
}

void startInstallerUpdate(HWND hwnd, SetupState* st)
{
    if (st->busy || st->updateInProgress) return;
    if (!st->checkOk || !st->installerUpdate) return;
    if (st->pending.assetUrl.empty())
    {
        MessageBoxW(hwnd, setup_loc::t(L"update.no_asset"), setup_loc::t(L"update.title"), MB_OK | MB_ICONWARNING);
        return;
    }
    st->updateInProgress = true;
    updateButtons(hwnd, st);
    setProgressMode(hwnd, 2);
    setStatus(hwnd, st, L"update.downloading", { st->pending.latestVersion });
    DownloadContext* ctx = new DownloadContext{ hwnd, st->pending };
    HANDLE th = CreateThread(nullptr, 0, downloadThreadProc, ctx, 0, nullptr);
    if (th) CloseHandle(th);
    else
    {
        delete ctx;
        st->updateInProgress = false;
        setProgressMode(hwnd, 0);
        setStatus(hwnd, st, L"update.failed_download", { L"CreateThread failed" });
        updateButtons(hwnd, st);
    }
}

void handleCheckDone(HWND hwnd, SetupState* st, CheckOutcome* out)
{
    std::unique_ptr<CheckOutcome> holder(out);
    st->updateInProgress = false;
    setProgressMode(hwnd, 0);

    if (out->found)
    {
        st->checkOk = true;
        // Nếu GitHub chưa có bản cao hơn (bản dev/local), hiển thị "mới nhất" theo phiên bản đang chạy.
        st->latestVersion = util::compareVersions(out->info.latestVersion, install::version3()) < 0 ? install::version3() : out->info.latestVersion;
        st->pending = out->info;
        st->notesSummary = util::summarizeReleaseNotes(out->info.notes);
        applyUpdatePanel(hwnd, st);
        bool hasUpdate = st->installerUpdate || st->addinUpdate;
        if (hasUpdate)
        {
            setStatus(hwnd, st, L"");
        }
        else
        {
            setStatus(hwnd, st, L"update.latest", { st->latestVersion });
            if (st->manualCheck)
                MessageBoxW(hwnd, st->statusText.c_str(), setup_loc::t(L"update.title"), MB_OK | MB_ICONINFORMATION);
        }
        updateButtons(hwnd, st);
        // Bộ cài có bản mới: buộc cập nhật bộ cài trước; chưa kiểm tra/cài Add-in ở bước này.
        if (st->installerUpdate) SetFocus(GetDlgItem(hwnd, IDC_BTN_UPDATE));
        return;
    }

    st->checkOk = false;
    st->installerUpdate = false;
    st->addinUpdate = false;
    st->latestVersion.clear();
    applyUpdatePanel(hwnd, st);
    if (out->hasError)
    {
        if (st->manualCheck)
        {
            setStatus(hwnd, st, L"update.failed_check_manual", { out->error });
            MessageBoxW(hwnd, st->statusText.c_str(), setup_loc::t(L"update.title"), MB_OK | MB_ICONWARNING);
        }
        else
        {
            setStatus(hwnd, st, L"update.failed_check_auto", { out->error });
        }
    }
    updateButtons(hwnd, st);
}

void handleDownloadDone(HWND hwnd, SetupState* st, DownloadOutcome* out)
{
    std::unique_ptr<DownloadOutcome> holder(out);
    if (out->ok)
    {
        setStatus(hwnd, st, L"update.downloaded_restart", { st->pending.latestVersion });
        UpdateWindow(hwnd);
        Sleep(900);
        std::wstring error;
        if (updater::launchReplacement(out->path, error))
        {
            ExitProcess(0);
        }
        st->updateInProgress = false;
        setProgressMode(hwnd, 0);
        setStatus(hwnd, st, L"update.failed_download", { error });
        updateButtons(hwnd, st);
        std::wstring msg = std::wstring(setup_loc::t(L"update.helper_failed")) + L"\r\n" + out->path + L"\r\n" + error;
        MessageBoxW(hwnd, msg.c_str(), setup_loc::t(L"update.title"), MB_OK | MB_ICONWARNING);
        return;
    }

    st->updateInProgress = false;
    setProgressMode(hwnd, 0);
    setStatus(hwnd, st, L"update.failed_download", { out->error });
    updateButtons(hwnd, st);
    MessageBoxW(hwnd, st->statusText.c_str(), setup_loc::t(L"update.title"), MB_OK | MB_ICONWARNING);
}

bool queryWordAppPath(HKEY root, REGSAM view, std::wstring& out)
{
    out.clear();
    HKEY h = nullptr;
    if (RegOpenKeyExW(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\Winword.exe", 0, KEY_READ | view, &h) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, bytes = 0;
    LONG r = RegQueryValueExW(h, nullptr, nullptr, &type, nullptr, &bytes);
    bool ok = false;
    if (r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && bytes >= sizeof(wchar_t))
    {
        std::wstring buf(bytes / sizeof(wchar_t), L'\0');
        r = RegQueryValueExW(h, nullptr, nullptr, &type, (LPBYTE)&buf[0], &bytes);
        if (r == ERROR_SUCCESS)
        {
            while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
            std::wstring path = gotchu::trim(buf);
            if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"') path = path.substr(1, path.size() - 2);
            if (type == REG_EXPAND_SZ)
            {
                wchar_t expanded[32768];
                DWORD n = ExpandEnvironmentStringsW(path.c_str(), expanded, _countof(expanded));
                if (n > 0 && n < _countof(expanded)) path = expanded;
            }
            if (!path.empty() && util::fileExists(path))
            {
                out = path;
                ok = true;
            }
        }
    }
    RegCloseKey(h);
    return ok;
}

std::wstring findWordExecutable()
{
    std::wstring path;
    const REGSAM views[2] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    if (install::isWindows64())
    {
        for (REGSAM v : views) if (queryWordAppPath(HKEY_CURRENT_USER, v, path)) return path;
        for (REGSAM v : views) if (queryWordAppPath(HKEY_LOCAL_MACHINE, v, path)) return path;
    }
    else
    {
        if (queryWordAppPath(HKEY_CURRENT_USER, 0, path)) return path;
        if (queryWordAppPath(HKEY_LOCAL_MACHINE, 0, path)) return path;
    }
    return L"";
}

void launchWord(HWND hwnd)
{
    std::wstring exe = findWordExecutable();
    const wchar_t* target = exe.empty() ? L"winword.exe" : exe.c_str();
    HINSTANCE result = ShellExecuteW(hwnd, L"open", target, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32)
    {
        std::wstring msg = setup_loc::f(L"open_word.failed", { util::win32ErrorText(GetLastError()) });
        MessageBoxW(hwnd, msg.c_str(), L"Gọt Chữ", MB_OK | MB_ICONWARNING);
    }
}

void doInstall(HWND hwnd, SetupState* st)
{
    if (st->busy || st->updateInProgress) return;
    if (st->checkOk && st->installerUpdate) return;
    if (install::isWordRunning())
    {
        MessageBoxW(hwnd, setup_loc::t(L"install.word_running"), L"Gọt Chữ", MB_OK | MB_ICONWARNING);
        return;
    }
    st->busy = true;
    updateButtons(hwnd, st);
    HCURSOR oldCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    try
    {
        install::install(st->lang);
        st->busy = false;
        applyUpdatePanel(hwnd, st);
        std::wstring msg = setup_loc::f(L"install.success", { install::version3() });
        MessageBoxW(hwnd, msg.c_str(), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
    }
    catch (const std::exception& ex)
    {
        st->busy = false;
        applyUpdatePanel(hwnd, st);
        std::wstring msg = setup_loc::f(L"install.failed", { util::utf8ToWide(ex.what()) });
        MessageBoxW(hwnd, msg.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
    }
    SetCursor(oldCursor);
    updateButtons(hwnd, st);
    if (st->dlg)
    {
        HWND openBtn = GetDlgItem(hwnd, IDC_BTN_OPEN_WORD);
        SetFocus(openBtn && IsWindowEnabled(openBtn) ? openBtn : GetDlgItem(hwnd, IDC_BTN_INSTALL));
    }
}

void doUninstall(HWND hwnd, SetupState* st)
{
    if (st->busy || st->updateInProgress) return;
    if (st->checkOk && st->installerUpdate) return;
    if (install::isWordRunning())
    {
        MessageBoxW(hwnd, setup_loc::t(L"uninstall.word_running"), L"Gọt Chữ", MB_OK | MB_ICONWARNING);
        return;
    }
    if (MessageBoxW(hwnd, setup_loc::t(L"uninstall.confirm"), L"Gọt Chữ", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    st->busy = true;
    updateButtons(hwnd, st);
    HCURSOR oldCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    try
    {
        install::uninstall();
        st->busy = false;
        applyUpdatePanel(hwnd, st);
        MessageBoxW(hwnd, setup_loc::t(L"uninstall.success"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
    }
    catch (const std::exception& ex)
    {
        st->busy = false;
        applyUpdatePanel(hwnd, st);
        std::wstring msg = setup_loc::f(L"uninstall.failed", { util::utf8ToWide(ex.what()) });
        MessageBoxW(hwnd, msg.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
    }
    SetCursor(oldCursor);
    updateButtons(hwnd, st);
    if (st->dlg) SetFocus(GetDlgItem(hwnd, IDC_BTN_INSTALL));
}

INT_PTR CALLBACK SetupDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    SetupState* st = getState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (SetupState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);

        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 760, 720);
        ui::centerWindow(hwnd, nullptr);
        st->footerTop = 720 - 96;
        st->initGfx();

        // Ngôn ngữ ban đầu: ưu tiên /lang=…; nếu không có thì theo bản đã cài, rồi theo ngôn ngữ Windows.
        install::InstalledInfo initial = install::installedInfo();
        std::wstring lang = g_cmdLanguage;
        if (lang != L"vi" && lang != L"en") lang = initial.language;
        if (lang != L"vi" && lang != L"en")
        {
            LANGID uiLang = GetUserDefaultUILanguage();
            lang = ((uiLang & 0x3FF) == 0x2A) ? L"vi" : L"en";
        }
        st->lang = lang;
        setup_loc::g_lang = lang;

        ui::label(hwnd, IDC_HEADER_TITLE, L"Gọt Chữ", 94, 16, 300, 42, st->fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_HEADER_SUBTITLE, setup_loc::t(L"app.subtitle"), 96, 55, 360, 24, st->fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_LANG_LABEL, setup_loc::t(L"lang.label"), 450, 33, 160, 20, st->fLangLabel, SS_RIGHT | SS_NOPREFIX);
        HWND combo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                 0, IDC_LANG_COMBO, 620, 26, 116, 200, st->fBody);
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"Tiếng Việt");
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"English");
        SendMessageW(combo, CB_SETCURSEL, lang == L"en" ? 1 : 0, 0);

        ui::label(hwnd, IDC_HEADLINE, setup_loc::t(L"headline"), 28, 114, 704, 28, st->fHeadline, SS_NOPREFIX);
        ui::label(hwnd, IDC_INTRO, setup_loc::t(L"intro"), 28, 144, 704, 36, st->fBody, SS_NOPREFIX);
        ui::label(hwnd, IDC_BULLETS, setup_loc::t(L"bullets"), 28, 184, 704, 104, st->fBody, SS_NOPREFIX);

        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_WHITERECT, 0, IDC_PANEL_INFO, 28, 294, 704, 86, nullptr);
        ui::label(hwnd, IDC_INFO_INSTALLER, L"", 44, 303, 672, 20, st->fInfo, SS_NOPREFIX);
        ui::label(hwnd, IDC_INFO_WORD, L"", 44, 325, 672, 20, st->fInfo, SS_NOPREFIX);
        ui::label(hwnd, IDC_INFO_INSTALLED, L"", 44, 347, 672, 20, st->fInfo, SS_NOPREFIX);

        ui::label(hwnd, IDC_LANG_NOTE, setup_loc::t(L"lang.note"), 28, 386, 704, 32, st->fSmall, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPDATE_STATUS, L"", 28, 422, 704, 26, st->fUpdate, SS_NOPREFIX);
        HWND bar = ui::control(hwnd, PROGRESS_CLASSW, L"", WS_CHILD | PBS_SMOOTH, 0, IDC_PROGRESS, 28, 452, 704, 8, nullptr);
        SendMessageW(bar, PBM_SETRANGE32, 0, 100);
        ui::label(hwnd, IDC_LINK_UPDATE, setup_loc::t(L"update.link"), 28, 464, 320, 22, st->fLink, SS_NOTIFY | SS_NOPREFIX);

        // Khối thông báo cập nhật (bộ cài hoặc Add-in) + changelog ngắn gọn; ẩn cho tới khi kiểm tra xong.
        ui::label(hwnd, IDC_UPDATE_TITLE, L"", 28, 492, 704, 20, st->fUpdate, SS_NOPREFIX);
        ShowWindow(GetDlgItem(hwnd, IDC_UPDATE_TITLE), SW_HIDE);
        ui::label(hwnd, IDC_UPDATE_NOTES_LABEL, L"", 28, 512, 704, 16, st->fSmall, SS_NOPREFIX);
        ShowWindow(GetDlgItem(hwnd, IDC_UPDATE_NOTES_LABEL), SW_HIDE);
        HWND notesEdit = ui::control(hwnd, L"EDIT", L"", WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                                     WS_VSCROLL | ES_NOHIDESEL, WS_EX_CLIENTEDGE, IDC_UPDATE_NOTES, 28, 530, 576, 86, st->fSmall);
        ShowWindow(notesEdit, SW_HIDE);
        HWND btnUpdate = ui::control(hwnd, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_UPDATE,
                                     616, 530, 116, 36, st->fBtn);
        ShowWindow(btnUpdate, SW_HIDE);

        ui::label(hwnd, IDC_CREDITS, setup_loc::t(L"credits"), 24, st->footerTop + 14, 224, 70, st->fTiny, SS_NOPREFIX);
        HWND btnInstall = ui::control(hwnd, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_BTN_INSTALL,
                                      264, st->footerTop + 28, 126, 38, st->fBtn);
        ui::control(hwnd, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_UNINSTALL,
                    398, st->footerTop + 28, 116, 38, st->fBtn);
        ui::control(hwnd, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_OPEN_WORD,
                    522, st->footerTop + 28, 118, 38, st->fBtn);
        ui::control(hwnd, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_CLOSE,
                    648, st->footerTop + 28, 82, 38, st->fBtn);

        applyLanguage(hwnd, st);
        setProgressMode(hwnd, 0);
        PostMessageW(hwnd, WM_APP_START_CHECK, 0, 0);
        SetFocus(btnInstall);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        switch (id)
        {
        case IDC_HEADER_TITLE:
            SetTextColor(hdc, ui::HeaderText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)st->brHeader;
        case IDC_HEADER_SUBTITLE:
            SetTextColor(hdc, ui::HeaderSubText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)st->brHeader;
        case IDC_LANG_LABEL:
            SetTextColor(hdc, ui::HeaderSubText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)st->brHeader;
        case IDC_INFO_INSTALLER:
        case IDC_INFO_WORD:
        case IDC_INFO_INSTALLED:
            SetTextColor(hdc, ui::SoftInk); SetBkColor(hdc, ui::White); return (LRESULT)st->brWhite;
        case IDC_PANEL_INFO:
            SetBkColor(hdc, ui::White); return (LRESULT)st->brWhite;
        case IDC_CREDITS:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::FooterBg); return (LRESULT)st->brFooter;
        case IDC_UPDATE_STATUS:
            SetTextColor(hdc, ui::Green); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        case IDC_UPDATE_TITLE:
            SetTextColor(hdc, ui::Green); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        case IDC_UPDATE_NOTES_LABEL:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        case IDC_LINK_UPDATE:
            SetTextColor(hdc, ui::LinkRed); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        case IDC_LANG_NOTE:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        default:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream); return (LRESULT)st->brCream;
        }
    }
    case WM_CTLCOLOREDIT:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        if (GetDlgCtrlID((HWND)lParam) == IDC_UPDATE_NOTES)
        {
            SetTextColor(hdc, ui::Ink);
            SetBkColor(hdc, ui::White);
            return (LRESULT)st->brWhite;
        }
        break;
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)st->brFooter;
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
        RECT header = { 0, 0, rc.right, ui::sy(102) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        RECT footer = { 0, ui::sy(st->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(st->footerTop), rc.right, ui::sy(st->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (st->logo) DrawIconEx(hdc, ui::sx(24), ui::sy(22), st->logo, ui::sx(54), ui::sy(54), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_APP_START_CHECK:
        if (st) startCheck(hwnd, st, false);
        return 0;
    case WM_APP_CHECK_DONE:
        if (st) handleCheckDone(hwnd, st, (CheckOutcome*)lParam);
        return 0;
    case WM_APP_PROGRESS_UPDATE:
        if (st)
        {
            HWND bar = GetDlgItem(hwnd, IDC_PROGRESS);
            SendMessageW(bar, PBM_SETPOS, (WPARAM)wParam, 0);
        }
        return 0;
    case WM_APP_DOWNLOAD_DONE:
        if (st) handleDownloadDone(hwnd, st, (DownloadOutcome*)lParam);
        return 0;
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_LANG_COMBO && code == CBN_SELCHANGE)
        {
            if (!st->updateInProgress)
            {
                int sel = (int)SendMessageW(GetDlgItem(hwnd, IDC_LANG_COMBO), CB_GETCURSEL, 0, 0);
                st->lang = sel == 1 ? L"en" : L"vi";
                setup_loc::g_lang = st->lang;
                applyLanguage(hwnd, st);
            }
            return TRUE;
        }
        if (id == IDC_BTN_INSTALL && code == BN_CLICKED) { doInstall(hwnd, st); return TRUE; }
        if (id == IDC_BTN_UNINSTALL && code == BN_CLICKED) { doUninstall(hwnd, st); return TRUE; }
        if (id == IDC_BTN_OPEN_WORD && code == BN_CLICKED) { launchWord(hwnd); return TRUE; }
        if (id == IDC_BTN_UPDATE && code == BN_CLICKED) { startInstallerUpdate(hwnd, st); return TRUE; }
        if ((id == IDC_BTN_CLOSE || id == IDCANCEL) && code == BN_CLICKED)
        {
            if (!st->busy) EndDialog(hwnd, 0);
            return TRUE;
        }
        if (id == IDC_LINK_UPDATE && code == STN_CLICKED)
        {
            startCheck(hwnd, st, true);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        if (st && !st->busy) EndDialog(hwnd, 0);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

struct CommandLineOptions
{
    bool silent = false;
    bool uninstall = false;
    bool help = false;
    bool bad = false;
    std::wstring lang;
};

CommandLineOptions parseCommandLine()
{
    CommandLineOptions opt;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return opt;
    for (int i = 1; i < argc; i++)
    {
        std::wstring arg = argv[i] ? argv[i] : L"";
        std::wstring lower = arg;
        for (wchar_t& c : lower) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
        if (lower == L"/silent" || lower == L"-silent" || lower == L"--silent" || lower == L"/s" || lower == L"-s")
        {
            opt.silent = true;
        }
        else if (lower == L"/uninstall" || lower == L"-uninstall" || lower == L"--uninstall" || lower == L"/u" || lower == L"-u")
        {
            opt.uninstall = true;
        }
        else if (lower == L"/help" || lower == L"-help" || lower == L"--help" || lower == L"/?" || lower == L"-h")
        {
            opt.help = true;
        }
        else if (lower.compare(0, 6, L"/lang=") == 0 || lower.compare(0, 6, L"-lang=") == 0 ||
                 lower.compare(0, 7, L"--lang=") == 0)
        {
            size_t eq = lower.find(L'=');
            std::wstring value = lower.substr(eq + 1);
            if (value == L"vi" || value == L"en") opt.lang = value;
            else opt.bad = true;
        }
        else if ((lower == L"/lang" || lower == L"-lang" || lower == L"--lang") && i + 1 < argc)
        {
            std::wstring value = argv[++i] ? argv[i] : L"";
            for (wchar_t& c : value) if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
            if (value == L"vi" || value == L"en") opt.lang = value;
            else opt.bad = true;
        }
        else
        {
            opt.bad = true;
        }
    }
    LocalFree(argv);
    return opt;
}

std::wstring silentLanguage(const CommandLineOptions& opt)
{
    if (opt.lang == L"vi" || opt.lang == L"en") return opt.lang;
    install::InstalledInfo info = install::installedInfo();
    if (info.language == L"vi" || info.language == L"en") return info.language;
    LANGID uiLang = GetUserDefaultUILanguage();
    return ((uiLang & 0x3FF) == 0x2A) ? L"vi" : L"en";
}

// Chế độ /silent: không hiện giao diện, không kiểm tra cập nhật.
// Mã thoát: 0 thành công; 1 lỗi cài/gỡ; 2 Microsoft Word đang mở; 3 tham số không hợp lệ.
int runSilent(const CommandLineOptions& opt)
{
    if (opt.bad || opt.help) return 3;
    std::wstring lang = silentLanguage(opt);
    setup_loc::g_lang = lang;
    if (install::isWordRunning()) return 2;
    try
    {
        if (opt.uninstall) install::uninstall();
        else install::install(lang);
        return 0;
    }
    catch (...)
    {
        return 1;
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
    if (updater::handleApplyUpdateArgs()) return 0;

    CommandLineOptions opt = parseCommandLine();
    g_cmdLanguage = opt.lang;
    if (opt.silent) return runSilent(opt);

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    SetupState state;
    state.hInst = hInstance;
    DialogBoxParamW(hInstance, MAKEINTRESOURCEW(IDD_SETUP), nullptr, SetupDlgProc, (LPARAM)&state);
    state.destroyGfx();
    return 0;
}
