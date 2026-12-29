#include "batch.h"
#include "resource.h"
#include "localization.h"
#include "app_error.h"
#include "dispatch.h"
#include "log.h"
#include "word_adapter.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/gotchu_core.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <algorithm>
#include <string>
#include <vector>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

using namespace gotchu;

namespace {

const size_t kMaxBatchFiles = 2000;

struct BatchGfx
{
    HBRUSH brCream = nullptr;
    HBRUSH brFooter = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT title = nullptr;
    HFONT subtitle = nullptr;
    HFONT body = nullptr;
    HFONT smallFont = nullptr;
    HFONT smallBold = nullptr;
    HFONT btn = nullptr;
    HICON logo = nullptr;

    void init(HINSTANCE hInst)
    {
        brCream = CreateSolidBrush(ui::Cream);
        brFooter = CreateSolidBrush(ui::FooterBg);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        title = ui::createFont(15.0, true, false, false, L"Segoe UI");
        subtitle = ui::createFont(9.2, false, false, false, L"Segoe UI");
        body = ui::createFont(9.75, false, false, false, L"Segoe UI");
        smallFont = ui::createFont(8.75, false, false, false, L"Segoe UI");
        smallBold = ui::createFont(8.25, true, false, false, L"Segoe UI");
        btn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroy()
    {
        HBRUSH brushes[] = { brCream, brFooter, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { title, subtitle, body, smallFont, smallBold, btn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brFooter = brHeader = brWhite = nullptr;
        title = subtitle = body = smallFont = smallBold = btn = nullptr;
        logo = nullptr;
    }
};

struct BatchState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    std::vector<std::wstring> protectedTerms;
    Profile initial;
    std::vector<std::wstring> files;
    BatchGfx gfx;
    int footerTop = 0;
    bool busy = false;
    HWND dlg = nullptr;
};

struct BatchSettings
{
    StandardChoice standard = StandardChoice::Auto;
    bool fixText = true;
    bool applyLayout = true;
    bool fixHeaders = false;
    RuleOptions rules;
    CustomLayout customLayout; // dùng khi chọn Thể thức riêng (theo thiết lập hiện tại)
    bool overwrite = false;
    bool addPageNumber = false; // theo tùy chọn chèn thêm số trang của thiết lập hiện tại
};

struct BatchFileResult
{
    bool ok = false;
    bool changed = false;
    int changes = 0;
    bool layoutApplied = false;
    std::wstring outPath;
    std::wstring error;
};

std::wstring changeDetail(int replacements, bool layoutApplied)
{
    std::wstring detail;
    if (replacements > 0)
        detail = loc::f(L"batch.detail.replacements", { std::to_wstring(replacements) });
    if (layoutApplied)
    {
        if (!detail.empty()) detail += L", ";
        detail += loc::t(L"batch.detail.layout");
    }
    if (detail.empty()) detail = loc::f(L"batch.detail.replacements", { L"0" });
    return detail;
}

// Kiểm tra nhanh trước khi nhờ Word mở: tệp đọc được, là gói OOXML (.docx = ZIP),
// và khi ghi đè thì tệp không được chỉ-đọc. Tránh treo Word ở hộp thoại mật khẩu / sửa lỗi.
bool precheckSource(const std::wstring& path, bool overwrite, std::wstring& errKey, std::wstring& errDetail)
{
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        errKey = L"batch.err_missing";
        return false;
    }
    if (overwrite && (attrs & FILE_ATTRIBUTE_READONLY))
    {
        errKey = L"batch.err_readonly";
        return false;
    }
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
    {
        DWORD e = GetLastError();
        errKey = (e == ERROR_SHARING_VIOLATION || e == ERROR_LOCK_VIOLATION) ? L"batch.err_locked" : L"batch.err_access";
        return false;
    }
    unsigned char magic[4] = { 0, 0, 0, 0 };
    DWORD read = 0;
    BOOL got = ReadFile(h, magic, 4, &read, nullptr);
    CloseHandle(h);
    if (!got || read < 4 || magic[0] != 'P' || magic[1] != 'K')
    {
        errKey = L"batch.err_not_docx";
        return false;
    }
    (void)errDetail;
    return true;
}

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

bool isChecked(HWND dlg, int id)
{
    return SendMessageW(GetDlgItem(dlg, id), BM_GETCHECK, 0, 0) == BST_CHECKED;
}

HWND createReadOnlyEdit(HWND dlg, int id, int x, int y, int w, int h, HFONT font)
{
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                  WS_VSCROLL | ES_NOHIDESEL;
    return ui::control(dlg, L"EDIT", L"", style, WS_EX_CLIENTEDGE, id, x, y, w, h, font);
}

void setEditTextRaw(HWND edit, const std::wstring& text)
{
    if (!edit) return;
    bool wasVisible = (GetWindowLongPtrW(edit, GWL_STYLE) & WS_VISIBLE) != 0;
    SendMessageW(edit, WM_SETREDRAW, FALSE, 0);
    SetWindowTextW(edit, text.c_str());
    SendMessageW(edit, WM_SETREDRAW, TRUE, 0);
    if (!wasVisible) ShowWindow(edit, SW_HIDE);
    InvalidateRect(edit, nullptr, TRUE);
}

void scrollEditToTop(HWND edit)
{
    if (!edit) return;
    SendMessageW(edit, EM_SETSEL, 0, 0);
    SendMessageW(edit, EM_SCROLLCARET, 0, 0);
}

std::wstring fileNameOf(const std::wstring& path)
{
    size_t p = path.find_last_of(L"\\/");
    return p == std::wstring::npos ? path : path.substr(p + 1);
}

bool endsWithDocx(const std::wstring& path)
{
    if (path.size() < 5) return false;
    return _wcsicmp(path.c_str() + path.size() - 5, L".docx") == 0;
}

void addCandidate(BatchState* st, std::wstring path)
{
    if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"')
        path = path.substr(1, path.size() - 2);
    if (!endsWithDocx(path)) return;
    if (st->files.size() >= kMaxBatchFiles) return;
    for (const std::wstring& f : st->files)
        if (_wcsicmp(f.c_str(), path.c_str()) == 0) return;
    st->files.push_back(path);
}

void refreshList(HWND dlg, BatchState* st)
{
    HWND list = GetDlgItem(dlg, IDC_BATCH_LIST);
    std::wstring text;
    for (size_t i = 0; i < st->files.size(); i++)
    {
        if (i > 0) text += L"\r\n";
        text += st->files[i];
    }
    setEditTextRaw(list, text);
    scrollEditToTop(list);
    BOOL hasFiles = st->files.empty() ? FALSE : TRUE;
    EnableWindow(GetDlgItem(dlg, IDC_BATCH_BTN_START), hasFiles);
    EnableWindow(GetDlgItem(dlg, IDC_BATCH_BTN_CLEAR), hasFiles);
    std::wstring status = st->files.empty() ? loc::t(L"batch.status_idle")
                                             : loc::f(L"batch.status_files", { std::to_wstring(st->files.size()) });
    SetWindowTextW(GetDlgItem(dlg, IDC_BATCH_STATUS), status.c_str());
    InvalidateRect(GetDlgItem(dlg, IDC_BATCH_STATUS), nullptr, TRUE);
}

void scanFolder(const std::wstring& folder, bool recurse, std::vector<std::wstring>& out)
{
    WIN32_FIND_DATAW fd;
    std::wstring pattern = folder + L"\\*.docx";
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && _wcsnicmp(fd.cFileName, L"~$", 2) != 0)
                out.push_back(folder + L"\\" + fd.cFileName);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (!recurse) return;
    std::wstring allPattern = folder + L"\\*";
    h = FindFirstFileW(allPattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
    {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(fd.cFileName, L".") != 0 && wcscmp(fd.cFileName, L"..") != 0)
            scanFolder(folder + L"\\" + fd.cFileName, true, out);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

void addFilesViaDialog(HWND dlg, BatchState* st)
{
    std::vector<wchar_t> buf(65536, 0);
    std::wstring title = loc::t(L"batch.btn_add_files");
    std::wstring filter = loc::t(L"batch.file_filter");
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = dlg;
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = (DWORD)buf.size();
    ofn.lpstrTitle = title.c_str();
    ofn.lpstrDefExt = L"docx";
    ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return;
    const wchar_t* p = buf.data();
    std::wstring first = p;
    p += first.size() + 1;
    if (*p == 0)
    {
        addCandidate(st, first);
    }
    else
    {
        while (*p)
        {
            std::wstring name = p;
            p += name.size() + 1;
            addCandidate(st, first + L"\\" + name);
        }
    }
    refreshList(dlg, st);
}

bool pickFolder(HWND owner, std::wstring& out)
{
    IFileOpenDialog* dlg = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg));
    if (FAILED(hr) || !dlg) return false;
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(loc::t(L"batch.btn_add_folder"));
    bool ok = false;
    if (SUCCEEDED(dlg->Show(owner)))
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item)
        {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
            {
                out = path;
                CoTaskMemFree(path);
                ok = true;
            }
            item->Release();
        }
    }
    dlg->Release();
    return ok;
}

void addFolderViaDialog(HWND dlg, BatchState* st)
{
    std::wstring folder;
    if (!pickFolder(dlg, folder)) return;
    bool recurse = isChecked(dlg, IDC_BATCH_CHK_RECURSE);
    std::vector<std::wstring> found;
    scanFolder(folder, recurse, found);
    if (found.empty())
    {
        MessageBoxW(dlg, loc::t(L"batch.err_no_docx"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::sort(found.begin(), found.end(), [](const std::wstring& a, const std::wstring& b) {
        return _wcsicmp(a.c_str(), b.c_str()) < 0;
    });
    size_t before = st->files.size();
    for (const std::wstring& f : found) addCandidate(st, f);
    if (st->files.size() == before)
    {
        MessageBoxW(dlg, loc::t(L"batch.err_no_docx"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
        return;
    }
    refreshList(dlg, st);
}

BatchSettings readSettings(HWND dlg)
{
    BatchSettings s;
    int sel = (int)SendMessageW(GetDlgItem(dlg, IDC_BATCH_CBO_STD), CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel > 4) sel = 0;
    s.standard = (StandardChoice)sel;
    s.fixText = isChecked(dlg, IDC_BATCH_CHK_TEXT);
    s.applyLayout = isChecked(dlg, IDC_BATCH_CHK_LAYOUT);
    s.fixHeaders = isChecked(dlg, IDC_BATCH_CHK_HEADERS);
    s.rules.v06Spaces = isChecked(dlg, IDC_BATCH_CHK_V06);
    s.rules.v07Ellipsis = isChecked(dlg, IDC_BATCH_CHK_V07);
    s.rules.v08Bullets = isChecked(dlg, IDC_BATCH_CHK_V08);
    s.rules.v10Dates = isChecked(dlg, IDC_BATCH_CHK_V10);
    int tone = (int)SendMessageW(GetDlgItem(dlg, IDC_BATCH_CBO_V09), CB_GETCURSEL, 0, 0);
    s.rules.v09Tone = tone == 1 ? ToneStyle::Old : (tone == 2 ? ToneStyle::New : ToneStyle::Keep);
    s.overwrite = isChecked(dlg, IDC_BATCH_RAD_OVERWRITE);
    return s;
}

IDispatch* requireObj(const disp::Var& holder)
{
    IDispatch* o = disp::asDispatch(holder.v);
    if (!o) throw AppError(loc::t(L"batch.err_not_active"));
    return o;
}

const wchar_t* standardDocumentKey(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return L"admin";
    case StandardId::Apa: return L"apa";
    case StandardId::Custom: return L"custom";
    default: return L"general";
    }
}

bool documentStandardKey(const std::wstring& key, StandardId& out)
{
    switch (parseStandardChoice(key))
    {
    case StandardChoice::General: out = StandardId::General; return true;
    case StandardChoice::Admin: out = StandardId::Admin; return true;
    case StandardChoice::Apa: out = StandardId::Apa; return true;
    case StandardChoice::Custom: out = StandardId::Custom; return true;
    default: return false;
    }
}

std::wstring copyPathFor(const std::wstring& src)
{
    size_t slash = src.find_last_of(L"\\/");
    size_t dot = src.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash))
        return src + L"-gotchu.docx";
    return src.substr(0, dot) + L"-gotchu" + src.substr(dot);
}

bool isFileOpenInWord(IDispatch* app, const std::wstring& path)
{
    try
    {
        disp::Var docsVar = disp::getProp(app, L"Documents");
        IDispatch* docs = disp::asDispatch(docsVar.v);
        if (!docs) return false;
        long count = disp::toLong(disp::getProp(docs, L"Count"));
        for (long i = 1; i <= count; i++)
        {
            disp::Var dv = disp::call(docs, L"Item", { disp::Var::fromLong(i) });
            IDispatch* d = disp::asDispatch(dv.v);
            if (!d) continue;
            std::wstring full = disp::toString(disp::getProp(d, L"FullName"));
            if (_wcsicmp(full.c_str(), path.c_str()) == 0) return true;
        }
    }
    catch (...)
    {
    }
    return false;
}

BatchFileResult processOneFile(IDispatch* app, const std::wstring& path, const BatchSettings& s,
                                const std::vector<std::wstring>& terms)
{
    BatchFileResult res;
    res.outPath = s.overwrite ? path : copyPathFor(path);
    if (isFileOpenInWord(app, path))
    {
        res.error = loc::t(L"batch.err_open_in_word");
        return res;
    }
    if (!s.overwrite && isFileOpenInWord(app, res.outPath))
    {
        res.error = loc::f(L"batch.err_out_open", { res.outPath });
        return res;
    }
    std::wstring checkKey, checkDetail;
    if (!precheckSource(path, s.overwrite, checkKey, checkDetail))
    {
        res.error = loc::t(checkKey.c_str());
        return res;
    }
    IDispatch* doc = nullptr;
    bool opened = false;
    try
    {
        disp::Var docsVar = disp::getProp(app, L"Documents");
        IDispatch* docs = disp::asDispatch(docsVar.v);
        if (!docs) throw AppError(loc::t(L"batch.err_not_active"));
        disp::Var docVar;
        try
        {
            docVar = disp::call(docs, L"Open", { disp::Var::fromBstr(path) });
        }
        catch (const std::exception& ex)
        {
            throw AppError(loc::f(L"batch.err_open", { util::utf8ToWide(ex.what()) }));
        }
        doc = disp::asDispatch(docVar.v);
        if (!doc) throw AppError(loc::f(L"batch.err_open", { util::utf8ToWide("Documents.Open returned no document") }));
        opened = true;
        try { disp::call(doc, L"Activate", {}); } catch (...) {}
        bool activeOk = false;
        try
        {
            disp::Var aVar = disp::getProp(app, L"ActiveDocument");
            IDispatch* a = disp::asDispatch(aVar.v);
            if (a)
            {
                std::wstring ap = disp::toString(disp::getProp(a, L"FullName"));
                activeOk = _wcsicmp(ap.c_str(), path.c_str()) == 0;
            }
        }
        catch (...)
        {
            activeOk = false;
        }
        if (!activeOk) throw AppError(loc::t(L"batch.err_not_active"));
        // Gọt hàng loạt luôn ghi sạch (không tạo revision), kể cả tệp gốc đang bật Track Changes.
        try { disp::putProp(doc, L"TrackRevisions", disp::Var::fromBool(false)); } catch (...) {}

        wd::SkipOptions skip; // mặc định bỏ qua đoạn tô vàng / bookmark gotchu_skip
        StandardId resolved = StandardId::General;
        if (s.standard == StandardChoice::Auto)
        {
            StandardId saved = StandardId::General;
            if (documentStandardKey(wd::readDocumentStandard(app), saved))
            {
                resolved = saved;
            }
            else
            {
                wd::WordSnapshot snap = wd::readSnapshot(app, false, false, skip, s.fixHeaders);
                DetectionResult det = detect(snap.processableText);
                resolved = det.standard;
            }
        }
        else if (s.standard == StandardChoice::Admin)
        {
            resolved = StandardId::Admin;
        }
        else if (s.standard == StandardChoice::Apa)
        {
            resolved = StandardId::Apa;
        }
        else if (s.standard == StandardChoice::Custom)
        {
            resolved = StandardId::Custom;
        }
        bool wantsLayout = s.applyLayout && standardHasLayout(resolved);
        if (!s.fixText && !wantsLayout) throw AppError(loc::t(L"batch.err_no_action_file"));

        wd::ApplySummary summary = wd::apply(app, false, resolved, s.fixText, wantsLayout, false, skip, terms, s.rules, s.fixHeaders,
                                             s.standard == StandardChoice::Custom ? s.customLayout : CustomLayout(), s.addPageNumber);
        wd::writeDocumentStandard(app, standardDocumentKey(resolved));
        res.changes = summary.replacements;
        res.changed = summary.wroteChanges;
        res.layoutApplied = wantsLayout && summary.layoutApplied;
        if (summary.wroteChanges)
        {
            if (s.overwrite)
            {
                try { disp::call(doc, L"Save", {}); }
                catch (const std::exception& ex)
                {
                    throw AppError(loc::f(L"batch.err_save", { util::utf8ToWide(ex.what()) }));
                }
            }
            else
            {
                DeleteFileW(res.outPath.c_str());
                try { disp::call(doc, L"SaveAs", { disp::Var::fromBstr(res.outPath), disp::Var::fromLong(12) }); }
                catch (const std::exception& ex)
                {
                    throw AppError(loc::f(L"batch.err_save", { util::utf8ToWide(ex.what()) }));
                }
            }
        }
        res.ok = true;
    }
    catch (const AppError& ex)
    {
        res.error = ex.wideMessage;
    }
    catch (const std::exception& ex)
    {
        res.error = util::utf8ToWide(ex.what());
    }
    catch (...)
    {
        res.error = L"Unknown error";
    }
    if (opened && doc)
    {
        try { disp::call(doc, L"Close", { disp::Var::fromLong(0) }); } catch (...) {}
    }
    return res;
}

void setInputsEnabled(HWND dlg, BOOL on)
{
    static const int ids[] = {
        IDC_BATCH_BTN_ADD_FILES, IDC_BATCH_BTN_ADD_FOLDER, IDC_BATCH_BTN_CLEAR, IDC_BATCH_CHK_RECURSE,
        IDC_BATCH_CBO_STD, IDC_BATCH_CHK_TEXT, IDC_BATCH_CHK_LAYOUT, IDC_BATCH_CHK_HEADERS,
        IDC_BATCH_CHK_V06, IDC_BATCH_CHK_V07, IDC_BATCH_CHK_V08, IDC_BATCH_CHK_V10, IDC_BATCH_CBO_V09,
        IDC_BATCH_RAD_COPY, IDC_BATCH_RAD_OVERWRITE, IDC_BATCH_BTN_START, IDC_BATCH_BTN_CLOSE
    };
    for (int id : ids) EnableWindow(GetDlgItem(dlg, id), on);
}

void runBatch(HWND dlg, BatchState* st)
{
    if (st->busy) return;
    if (st->files.empty())
    {
        MessageBoxW(dlg, loc::t(L"batch.err_no_files"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
        return;
    }
    BatchSettings s = readSettings(dlg);
    s.customLayout = st->initial.custom;
    s.addPageNumber = st->initial.addPageNumberWhenHeaderNotEmpty;
    if (s.overwrite)
    {
        std::wstring question = loc::f(L"batch.confirm_overwrite", { std::to_wstring(st->files.size()) });
        if (MessageBoxW(dlg, question.c_str(), L"Gọt Chữ", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }

    st->busy = true;
    setInputsEnabled(dlg, FALSE);
    HWND resEdit = GetDlgItem(dlg, IDC_BATCH_RESULT);
    HWND status = GetDlgItem(dlg, IDC_BATCH_STATUS);
    setEditTextRaw(resEdit, L"");

    IDispatch* app = st->app;
    bool oldScreen = true;
    long oldAlerts = -1;
    try { oldScreen = disp::toBool(disp::getProp(app, L"ScreenUpdating")); } catch (...) {}
    try { oldAlerts = disp::toLong(disp::getProp(app, L"DisplayAlerts")); } catch (...) {}
    disp::Var origVar;
    IDispatch* origDoc = nullptr;
    try
    {
        origVar = disp::getProp(app, L"ActiveDocument");
        origDoc = disp::asDispatch(origVar.v);
    }
    catch (...) {}
    try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(false)); } catch (...) {}
    try { disp::putProp(app, L"DisplayAlerts", disp::Var::fromLong(0)); } catch (...) {}

    int okCount = 0, failCount = 0;
    std::wstring resultText;
    for (size_t i = 0; i < st->files.size(); i++)
    {
        const std::wstring& path = st->files[i];
        std::wstring statusText = loc::f(L"batch.status_running",
                                         { std::to_wstring(i + 1), std::to_wstring(st->files.size()), fileNameOf(path) });
        SetWindowTextW(status, statusText.c_str());
        UpdateWindow(status);

        BatchFileResult r = processOneFile(app, path, s, st->protectedTerms);
        std::wstring line;
        if (!r.ok)
        {
            failCount++;
            line = loc::f(L"batch.line.error", { path, r.error });
        }
        else
        {
            okCount++;
            if (!r.changed) line = loc::f(L"batch.line.no_change", { path });
            else if (s.overwrite) line = loc::f(L"batch.line.ok_overwrite", { path, changeDetail(r.changes, r.layoutApplied) });
            else line = loc::f(L"batch.line.ok_copy", { path, r.outPath, changeDetail(r.changes, r.layoutApplied) });
        }
        if (!resultText.empty()) resultText += L"\r\n";
        resultText += line;
        setEditTextRaw(resEdit, resultText);
        int len = (int)resultText.size();
        SendMessageW(resEdit, EM_SETSEL, len, len);
        SendMessageW(resEdit, EM_SCROLLCARET, 0, 0);
        UpdateWindow(resEdit);
    }

    if (origDoc)
    {
        try { disp::call(origDoc, L"Activate", {}); } catch (...) {}
    }
    try { disp::putProp(app, L"DisplayAlerts", disp::Var::fromLong(oldAlerts)); } catch (...) {}
    try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(oldScreen)); } catch (...) {}

    st->busy = false;
    setInputsEnabled(dlg, TRUE);
    BOOL hasFiles = st->files.empty() ? FALSE : TRUE;
    EnableWindow(GetDlgItem(dlg, IDC_BATCH_BTN_START), hasFiles);
    EnableWindow(GetDlgItem(dlg, IDC_BATCH_BTN_CLEAR), hasFiles);
    std::wstring done = loc::f(L"batch.status_done",
                               { std::to_wstring(st->files.size()), std::to_wstring(okCount), std::to_wstring(failCount) });
    SetWindowTextW(status, done.c_str());
    InvalidateRect(status, nullptr, TRUE);
    UpdateWindow(status);
}

INT_PTR CALLBACK BatchDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BatchState* st = (BatchState*)GetWindowLongPtrW(hwnd, DWLP_USER);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (BatchState*)lParam;
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        st->dlg = hwnd;
        HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        ui::setDialogIcon(hwnd, hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 780, 660);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"batch.window_title"));
        st->footerTop = 660 - 44;
        st->gfx.init(hInst);
        BatchGfx& g = st->gfx;

        ui::label(hwnd, IDC_BATCH_TITLE, loc::t(L"batch.title"), 70, 10, 690, 32, g.title, SS_NOPREFIX);
        ui::label(hwnd, IDC_BATCH_SUBTITLE, loc::t(L"batch.subtitle"), 72, 46, 690, 22, g.subtitle, SS_NOPREFIX);

        // Hai panel trắng.
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_WHITERECT, 0, IDC_BATCH_PANEL_LEFT, 18, 88, 370, 412, nullptr);
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_WHITERECT, 0, IDC_BATCH_PANEL_RIGHT, 400, 88, 362, 412, nullptr);

        // Cột trái: danh sách tệp.
        ui::label(hwnd, IDC_BATCH_FILES_LABEL, loc::t(L"batch.files_label"), 30, 98, 346, 18, g.smallBold, SS_NOPREFIX);
        createReadOnlyEdit(hwnd, IDC_BATCH_LIST, 30, 118, 346, 306, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.btn_add_files")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BATCH_BTN_ADD_FILES, 30, 432, 108, 30, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.btn_add_folder")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BATCH_BTN_ADD_FOLDER, 144, 432, 120, 30, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.btn_clear")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BATCH_BTN_CLEAR, 270, 432, 106, 30, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.chk_recurse")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_BATCH_CHK_RECURSE, 30, 470, 346, 20, g.smallFont);

        // Cột phải: thiết lập.
        ui::label(hwnd, IDC_BATCH_STD_LABEL, loc::t(L"batch.std_label"), 412, 98, 338, 18, g.smallBold, SS_NOPREFIX);
        HWND comboStd = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                    0, IDC_BATCH_CBO_STD, 412, 118, 338, 220, g.body);
        const wchar_t* stdKeys[] = { L"options.standard.auto", L"options.standard.general", L"options.standard.admin", L"options.standard.apa", L"options.standard.custom" };
        for (const wchar_t* key : stdKeys)
        {
            std::wstring item = loc::t(key);
            SendMessageW(comboStd, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        int initialStd = (int)st->initial.standard;
        if (initialStd < 0 || initialStd > 4) initialStd = 0;
        SendMessageW(comboStd, CB_SETCURSEL, initialStd, 0);

        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_text")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_BATCH_CHK_TEXT, 412, 148, 338, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_layout")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_BATCH_CHK_LAYOUT, 412, 172, 338, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_headers_footers")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_BATCH_CHK_HEADERS, 412, 196, 338, 22, g.body);

        ui::label(hwnd, IDC_BATCH_RULES_LABEL, loc::t(L"batch.rules_label"), 412, 226, 338, 16, g.smallBold, SS_NOPREFIX);
        struct RuleCheck { int id; const wchar_t* key; int y; bool value; };
        RuleCheck checks[] = {
            { IDC_BATCH_CHK_V06, L"options.rules.v06", 246, st->initial.rules.v06Spaces },
            { IDC_BATCH_CHK_V07, L"options.rules.v07", 266, st->initial.rules.v07Ellipsis },
            { IDC_BATCH_CHK_V08, L"options.rules.v08", 286, st->initial.rules.v08Bullets },
            { IDC_BATCH_CHK_V10, L"options.rules.v10", 306, st->initial.rules.v10Dates }
        };
        for (const RuleCheck& rc : checks)
        {
            HWND chk = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(rc.key)).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, rc.id, 412, rc.y, 338, 20, g.smallFont);
            SendMessageW(chk, BM_SETCHECK, rc.value ? BST_CHECKED : BST_UNCHECKED, 0);
        }
        ui::label(hwnd, IDC_BATCH_V09_LABEL, loc::t(L"options.rules.v09"), 412, 330, 338, 18, g.body, SS_NOPREFIX);
        HWND comboTone = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                     0, IDC_BATCH_CBO_V09, 412, 350, 338, 200, g.body);
        const wchar_t* toneKeys[] = { L"options.rules.v09.keep", L"options.rules.v09.old", L"options.rules.v09.new" };
        for (const wchar_t* key : toneKeys)
        {
            std::wstring item = loc::t(key);
            SendMessageW(comboTone, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        int toneSel = st->initial.rules.v09Tone == ToneStyle::Old ? 1 : (st->initial.rules.v09Tone == ToneStyle::New ? 2 : 0);
        SendMessageW(comboTone, CB_SETCURSEL, toneSel, 0);

        ui::label(hwnd, IDC_BATCH_SAVE_LABEL, loc::t(L"batch.save_label"), 412, 382, 338, 16, g.smallBold, SS_NOPREFIX);
        HWND radCopy = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.rad_copy")).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP, 0, IDC_BATCH_RAD_COPY, 412, 402, 338, 20, g.body);
        HWND radOver = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.rad_overwrite")).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON, 0, IDC_BATCH_RAD_OVERWRITE, 412, 424, 338, 20, g.body);
        SendMessageW(radCopy, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(radOver, BM_SETCHECK, BST_UNCHECKED, 0);
        ui::label(hwnd, IDC_BATCH_SAVE_HINT, loc::t(L"batch.save_hint"), 412, 448, 338, 44, g.smallFont, SS_NOPREFIX);

        // Kết quả + footer.
        ui::label(hwnd, IDC_BATCH_RESULT_LABEL, loc::t(L"batch.result_label"), 18, 508, 200, 18, g.smallBold, SS_NOPREFIX);
        HWND resEdit = createReadOnlyEdit(hwnd, IDC_BATCH_RESULT, 18, 528, 744, 80, g.smallFont);
        setEditTextRaw(resEdit, loc::t(L"batch.result_placeholder"));

        ui::label(hwnd, IDC_BATCH_STATUS, loc::t(L"batch.status_idle"), 18, st->footerTop + 10, 496, 20, g.smallFont, SS_NOPREFIX);
        HWND btnStart = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.btn_start")).c_str(),
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_BATCH_BTN_START, 528, st->footerTop + 8, 150, 30, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"batch.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BATCH_BTN_CLOSE, 688, st->footerTop + 8, 74, 30, g.btn);

        SendMessageW(GetDlgItem(hwnd, IDC_BATCH_CHK_TEXT), BM_SETCHECK, st->initial.fixText ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_BATCH_CHK_LAYOUT), BM_SETCHECK, st->initial.applyLayout ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_BATCH_CHK_HEADERS), BM_SETCHECK, st->initial.fixHeadersFooters ? BST_CHECKED : BST_UNCHECKED, 0);

        refreshList(hwnd, st);
        SetFocus(GetDlgItem(hwnd, IDC_BATCH_BTN_ADD_FILES));
        (void)btnStart;
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        HWND control = (HWND)lParam;
        int id = GetDlgCtrlID(control);
        switch (id)
        {
        case IDC_BATCH_TITLE:
            SetTextColor(hdc, ui::HeaderText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)st->gfx.brHeader;
        case IDC_BATCH_SUBTITLE:
            SetTextColor(hdc, ui::HeaderSubText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)st->gfx.brHeader;
        case IDC_BATCH_STATUS:
            SetTextColor(hdc, ui::Amber); SetBkColor(hdc, ui::FooterBg); return (LRESULT)st->gfx.brFooter;
        case IDC_BATCH_RESULT_LABEL:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)st->gfx.brCream;
        case IDC_BATCH_PANEL_LEFT:
        case IDC_BATCH_PANEL_RIGHT:
        case IDC_BATCH_LIST:
        case IDC_BATCH_RESULT:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)st->gfx.brWhite;
        case IDC_BATCH_FILES_LABEL:
        case IDC_BATCH_STD_LABEL:
        case IDC_BATCH_RULES_LABEL:
        case IDC_BATCH_SAVE_LABEL:
        case IDC_BATCH_SAVE_HINT:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::White); return (LRESULT)st->gfx.brWhite;
        default:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)st->gfx.brWhite;
        }
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_BATCH_BTN_START || id == IDC_BATCH_BTN_CLOSE)
        {
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::FooterBg); return (LRESULT)st->gfx.brFooter;
        }
        SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)st->gfx.brWhite;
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
        RECT header = { 0, 0, rc.right, ui::sy(76) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        RECT footer = { 0, ui::sy(st->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(st->footerTop), rc.right, ui::sy(st->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (st->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(16), st->gfx.logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        if (id == IDC_BATCH_BTN_ADD_FILES && HIWORD(wParam) == BN_CLICKED)
        {
            if (!st->busy) addFilesViaDialog(hwnd, st);
            return TRUE;
        }
        if (id == IDC_BATCH_BTN_ADD_FOLDER && HIWORD(wParam) == BN_CLICKED)
        {
            if (!st->busy) addFolderViaDialog(hwnd, st);
            return TRUE;
        }
        if (id == IDC_BATCH_BTN_CLEAR && HIWORD(wParam) == BN_CLICKED)
        {
            if (st->busy) return TRUE;
            st->files.clear();
            refreshList(hwnd, st);
            setEditTextRaw(GetDlgItem(hwnd, IDC_BATCH_RESULT), loc::t(L"batch.result_placeholder"));
            return TRUE;
        }
        if (id == IDC_BATCH_BTN_START && HIWORD(wParam) == BN_CLICKED)
        {
            runBatch(hwnd, st);
            return TRUE;
        }
        if (id == IDC_BATCH_BTN_CLOSE || id == IDCANCEL)
        {
            if (st->busy) return TRUE;
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        if (st && st->busy) return TRUE;
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

void showBatchDialog(HINSTANCE hInst, HWND owner, IDispatch* app,
                     const std::vector<std::wstring>& protectedTerms, const Profile& initial)
{
    BatchState state;
    state.hInst = hInst;
    state.app = app;
    state.protectedTerms = protectedTerms;
    state.initial = initial;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_BATCH), owner, BatchDlgProc, (LPARAM)&state);
    state.gfx.destroy();
}
