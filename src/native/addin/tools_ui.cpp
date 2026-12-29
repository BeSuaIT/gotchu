#include "tools_ui.h"
#include "resource.h"
#include "localization.h"
#include "app_error.h"
#include "word_tools.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/money_text.h"
#include "../core/text_util.h"
#include "../version.h"

#include <string>

namespace {

struct ToolsGfx
{
    HBRUSH brBg = nullptr;
    HBRUSH brFooter = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fSmallBold = nullptr;
    HFONT fInput = nullptr;
    HFONT fPreview = nullptr;
    HFONT fButton = nullptr;
    HICON logo = nullptr;

    void init(HINSTANCE hInst)
    {
        brBg = CreateSolidBrush(ui::Cream);
        brFooter = CreateSolidBrush(ui::FooterBg);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        fTitle = ui::createFont(15.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.0, false, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.5, false, false, false, L"Segoe UI");
        fSmallBold = ui::createFont(8.25, true, false, false, L"Segoe UI");
        fInput = ui::createFont(11.0, false, false, false, L"Segoe UI");
        fPreview = ui::createFont(11.0, false, false, false, L"Segoe UI");
        fButton = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroy()
    {
        HBRUSH brushes[] = { brBg, brFooter, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fBody, fSmall, fSmallBold, fInput, fPreview, fButton };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brBg = brFooter = brHeader = brWhite = nullptr;
        fTitle = fSubtitle = fBody = fSmall = fSmallBold = fInput = fPreview = fButton = nullptr;
        logo = nullptr;
    }
};

struct MoneyState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    HWND dlg = nullptr;
    ToolsGfx gfx;
    int footerTop = 380;
};

MoneyState* moneyState(HWND hwnd) { return (MoneyState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

bool isChecked(HWND dlg, int id)
{
    return SendMessageW(GetDlgItem(dlg, id), BM_GETCHECK, 0, 0) == BST_CHECKED;
}

std::wstring capitalizeFirst(std::wstring s)
{
    if (!s.empty()) CharUpperBuffW(&s[0], 1);
    return s;
}

void updatePreview(HWND dlg, MoneyState* st)
{
    (void)st;
    std::wstring raw = trim(ui::getText(dlg, IDC_MONEY_NUMBER));
    std::wstring preview;
    bool valid = false;
    if (raw.empty())
    {
        preview = loc::t(L"money.preview_hint");
    }
    else
    {
        MoneyReadOptions opts;
        opts.fourAsTu = isChecked(dlg, IDC_MONEY_CHK_TU);
        opts.leAsLe = isChecked(dlg, IDC_MONEY_CHK_LE);
        opts.nganAsNgan = isChecked(dlg, IDC_MONEY_CHK_NGAN);
        std::wstring reading;
        if (tryReadMoneyVietnamese(raw, opts, reading))
        {
            preview = capitalizeFirst(reading);
            valid = true;
        }
        else
        {
            preview = loc::t(L"money.invalid_preview");
        }
    }
    SetDlgItemTextW(dlg, IDC_MONEY_PREVIEW, preview.c_str());
    EnableWindow(GetDlgItem(dlg, IDC_MONEY_BTN_INSERT), valid ? TRUE : FALSE);
}

void insertMoney(HWND hwnd, MoneyState* st)
{
    std::wstring raw = trim(ui::getText(hwnd, IDC_MONEY_NUMBER));
    MoneyReadOptions opts;
    opts.fourAsTu = isChecked(hwnd, IDC_MONEY_CHK_TU);
    opts.leAsLe = isChecked(hwnd, IDC_MONEY_CHK_LE);
    opts.nganAsNgan = isChecked(hwnd, IDC_MONEY_CHK_NGAN);
    std::wstring reading;
    if (!tryReadMoneyVietnamese(raw, opts, reading))
    {
        MessageBoxW(hwnd, loc::t(L"money.invalid"), loc::t(L"money.window_title"), MB_OK | MB_ICONINFORMATION);
        SetFocus(GetDlgItem(hwnd, IDC_MONEY_NUMBER));
        SendMessageW(GetDlgItem(hwnd, IDC_MONEY_NUMBER), EM_SETSEL, 0, -1);
        return;
    }
    reading = capitalizeFirst(reading);
    std::wstring error;
    if (!wt::insertMoneyReading(st->app, reading, error))
    {
        std::wstring msg = loc::f(L"money.insert_failed", { error });
        MessageBoxW(hwnd, msg.c_str(), loc::t(L"money.window_title"), MB_OK | MB_ICONERROR);
        return;
    }
    EndDialog(hwnd, IDOK);
}

INT_PTR CALLBACK MoneyDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MoneyState* st = moneyState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (MoneyState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 580, 460);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"money.window_title"));
        st->gfx.init(st->hInst);
        ToolsGfx& g = st->gfx;

        ui::label(hwnd, IDC_MONEY_TITLE, loc::t(L"money.heading"), 70, 10, 480, 28, g.fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_MONEY_SUBTITLE, loc::t(L"money.subtitle"), 72, 39, 480, 20, g.fSubtitle, SS_NOPREFIX);

        ui::label(hwnd, IDC_MONEY_NUMBER_LABEL, loc::t(L"money.number_label"), 24, 86, 532, 18, g.fSmallBold, SS_NOPREFIX);
        HWND edit = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                WS_EX_CLIENTEDGE, IDC_MONEY_NUMBER, 24, 106, 532, 30, g.fInput);
        SendMessageW(edit, EM_SETLIMITTEXT, 80, 0);
        std::wstring initial = wt::selectionText(st->app);
        if (initial.size() > 78) initial.clear();
        if (!initial.empty()) SetWindowTextW(edit, initial.c_str());

        ui::label(hwnd, IDC_MONEY_PREVIEW_LABEL, loc::t(L"money.preview_label"), 24, 150, 532, 18, g.fSmallBold, SS_NOPREFIX);
        HWND preview = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                                    WS_VSCROLL | ES_NOHIDESEL, WS_EX_CLIENTEDGE, IDC_MONEY_PREVIEW, 24, 170, 532, 80, g.fPreview);
        (void)preview;

        ui::control(hwnd, L"BUTTON", loc::t(L"money.chk_tu"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                    0, IDC_MONEY_CHK_TU, 24, 264, 532, 22, g.fBody);
        ui::control(hwnd, L"BUTTON", loc::t(L"money.chk_le"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                    0, IDC_MONEY_CHK_LE, 24, 288, 532, 22, g.fBody);
        ui::control(hwnd, L"BUTTON", loc::t(L"money.chk_ngan"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                    0, IDC_MONEY_CHK_NGAN, 24, 312, 532, 22, g.fBody);

        ui::label(hwnd, IDC_MONEY_CREDIT, loc::t(L"money.credit"), 24, 348, 532, 20, g.fSmall, SS_NOPREFIX);

        ui::control(hwnd, L"BUTTON", loc::t(L"money.insert"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                    0, IDC_MONEY_BTN_INSERT, 276, 396, 182, 38, g.fButton);
        ui::control(hwnd, L"BUTTON", loc::t(L"money.cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_MONEY_BTN_CANCEL, 468, 396, 88, 38, g.fButton);

        updatePreview(hwnd, st);
        SetFocus(edit);
        if (!initial.empty()) SendMessageW(edit, EM_SETSEL, 0, -1);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_MONEY_TITLE || id == IDC_MONEY_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_MONEY_TITLE ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->gfx.brHeader;
        }
        if (id == IDC_MONEY_PREVIEW)
        {
            SetTextColor(hdc, ui::Green);
            SetBkColor(hdc, ui::White);
            return (LRESULT)st->gfx.brWhite;
        }
        if (id == IDC_MONEY_CREDIT)
        {
            SetTextColor(hdc, ui::Muted);
            SetBkColor(hdc, ui::Cream);
            return (LRESULT)st->gfx.brBg;
        }
        if (id == IDC_MONEY_NUMBER_LABEL || id == IDC_MONEY_PREVIEW_LABEL)
        {
            SetTextColor(hdc, ui::Muted);
            SetBkColor(hdc, ui::Cream);
            return (LRESULT)st->gfx.brBg;
        }
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->gfx.brBg;
    }
    case WM_CTLCOLOREDIT:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_MONEY_PREVIEW)
        {
            SetTextColor(hdc, ui::Green);
            SetBkColor(hdc, ui::White);
            return (LRESULT)st->gfx.brWhite;
        }
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::White);
        return (LRESULT)st->gfx.brWhite;
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)st->gfx.brFooter;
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
        RECT header = { 0, 0, rc.right, ui::sy(72) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, ui::sy(70), rc.right, ui::sy(72) };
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
        int code = HIWORD(wParam);
        if (id == IDC_MONEY_NUMBER && code == EN_CHANGE) { updatePreview(hwnd, st); return TRUE; }
        if ((id == IDC_MONEY_CHK_TU || id == IDC_MONEY_CHK_LE || id == IDC_MONEY_CHK_NGAN) && code == BN_CLICKED)
        {
            updatePreview(hwnd, st);
            return TRUE;
        }
        if (id == IDC_MONEY_BTN_INSERT && code == BN_CLICKED) { insertMoney(hwnd, st); return TRUE; }
        if ((id == IDC_MONEY_BTN_CANCEL || id == IDCANCEL) && (code == BN_CLICKED || code == 0))
        {
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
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

void showInfo(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), loc::t(L"tools.title"), MB_OK | MB_ICONINFORMATION);
}

void showError(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), loc::t(L"tools.title"), MB_OK | MB_ICONERROR);
}

template <typename Fn>
void runTool(HWND owner, Fn&& fn)
{
    try
    {
        fn();
    }
    catch (const AppError& ex)
    {
        showError(owner, ex.wideMessage);
    }
    catch (const std::exception& ex)
    {
        showError(owner, util::utf8ToWide(ex.what()));
    }
    catch (...)
    {
        showError(owner, L"Có lỗi không xác định.");
    }
}

} // namespace

void showMoneyReaderDialog(HINSTANCE hInst, HWND owner, IDispatch* app)
{
    MoneyState state;
    state.app = app;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_MONEY), owner, MoneyDlgProc, (LPARAM)&state);
    state.gfx.destroy();
}

void toolCenterTables(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int count = wt::countTables(app);
        if (count <= 0) { showInfo(owner, loc::t(L"tools.no_tables")); return; }
        std::wstring question = loc::f(L"tools.confirm_tables", { std::to_wstring(count) });
        if (MessageBoxW(owner, question.c_str(), loc::t(L"tools.title"), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        int applied = wt::centerTables(app);
        showInfo(owner, loc::f(L"tools.done_tables", { std::to_wstring(applied) }));
    });
}

void toolCenterImages(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int count = wt::countInlineImages(app);
        if (count <= 0) { showInfo(owner, loc::t(L"tools.no_images")); return; }
        std::wstring question = loc::f(L"tools.confirm_images", { std::to_wstring(count) });
        if (MessageBoxW(owner, question.c_str(), loc::t(L"tools.title"), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        int applied = wt::centerImages(app);
        showInfo(owner, loc::f(L"tools.done_images", { std::to_wstring(applied) }));
    });
}

void toolRepeatHeaderRows(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int count = wt::countTables(app);
        if (count <= 0) { showInfo(owner, loc::t(L"tools.no_tables")); return; }
        int applied = wt::repeatHeaderRows(app);
        showInfo(owner, loc::f(L"tools.done_header_rows", { std::to_wstring(applied) }));
    });
}

void toolAlignTableCells(HWND owner, IDispatch* app, bool centerBoth)
{
    runTool(owner, [&]() {
        int applied = wt::alignSelectionTables(app, centerBoth);
        if (applied <= 0) { showInfo(owner, loc::t(L"tools.need_table_selection")); return; }
        showInfo(owner, loc::f(centerBoth ? L"tools.done_cells_center" : L"tools.done_cells_top", { std::to_wstring(applied) }));
    });
}

void toolKeepWithNext(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int applied = wt::keepWithNext(app);
        if (applied <= 0) { showInfo(owner, loc::t(L"tools.no_paragraphs")); return; }
        showInfo(owner, loc::f(L"tools.done_keep", { std::to_wstring(applied) }));
    });
}

void toolHighlightPlaceholders(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int count = wt::countPlaceholders(app);
        if (count <= 0) { showInfo(owner, loc::t(L"tools.no_placeholders")); return; }
        std::wstring question = loc::f(L"tools.confirm_highlight", { std::to_wstring(count) });
        if (MessageBoxW(owner, question.c_str(), loc::t(L"tools.title"), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        int applied = wt::highlightPlaceholders(app);
        if (applied <= 0) showInfo(owner, loc::t(L"tools.no_placeholders"));
        else showInfo(owner, loc::f(L"tools.done_highlight", { std::to_wstring(applied) }));
    });
}
