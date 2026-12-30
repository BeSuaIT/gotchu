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
#include <cmath>
#include <cwchar>
#include <cstdlib>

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
    int footerTop = 338;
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
        ui::sizeDialogClient(hwnd, 580, 420);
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

        ui::control(hwnd, L"BUTTON", loc::t(L"money.insert"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                    0, IDC_MONEY_BTN_INSERT, 276, 354, 182, 38, g.fButton);
        ui::control(hwnd, L"BUTTON", loc::t(L"money.cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_MONEY_BTN_CANCEL, 468, 354, 88, 38, g.fButton);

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

void toolCheckFormatting(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        wt::CheckResult r = wt::checkFormatting(app);
        if (r.total() == 0) { showInfo(owner, loc::t(L"check.none")); return; }
        std::wstring msg = loc::f(L"check.summary", {
            std::to_wstring(r.paragraphs), std::to_wstring(r.comments), std::to_wstring(r.pageIssues),
            std::to_wstring(r.structureIssues), std::to_wstring(r.fontIssues), std::to_wstring(r.sizeIssues),
            std::to_wstring(r.spacingIssues), std::to_wstring(r.indentIssues)
        });
        showInfo(owner, msg);
    });
}

void toolClearCheckComments(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int removed = wt::removeCheckComments(app);
        showInfo(owner, removed > 0 ? loc::f(L"check.cleared", { std::to_wstring(removed) }) : loc::t(L"check.cleared_none"));
    });
}

void toolPageSetup(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int applied = wt::applyPageSetup(app);
        showInfo(owner, loc::f(L"tool.page_setup_done", { std::to_wstring(applied) }));
    });
}

void toolPageNumbers(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int added = wt::insertPageNumbers(app);
        showInfo(owner, loc::f(L"tool.page_numbers_done", { std::to_wstring(added) }));
    });
}

void toolOrientationPage(HWND owner, IDispatch* app, bool landscape)
{
    runTool(owner, [&]() {
        int r = wt::insertOrientationPage(app, landscape);
        if (r == 0) showInfo(owner, loc::t(landscape ? L"tool.page_landscape_already" : L"tool.page_portrait_already"));
    });
}

void toolRemoveTrailingPage(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int r = wt::removeTrailingBlankPage(app);
        if (r == 1) showInfo(owner, loc::t(L"tool.blank_removed"));
        else if (r == 0) showInfo(owner, loc::t(L"tool.blank_none"));
        else showInfo(owner, loc::t(L"tool.blank_failed"));
    });
}

void toolDivider(HWND owner, IDispatch* app, int role)
{
    runTool(owner, [&]() {
        int n = wt::addDividerLine(app, role);
        if (n > 0) showInfo(owner, loc::f(L"tool.divider_done", { std::to_wstring(n) }));
        else showInfo(owner, loc::t(L"tool.divider_none"));
    });
}

void toolCleanBreaks(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        wt::CleanBreakResult c = wt::countCleanBreaks(app);
        if (c.trimmed + c.lineBreaks + c.appendix == 0) { showInfo(owner, loc::t(L"tool.clean_none")); return; }
        std::wstring q = loc::f(L"tool.clean_confirm", { std::to_wstring(c.trimmed), std::to_wstring(c.lineBreaks), std::to_wstring(c.appendix) });
        if (MessageBoxW(owner, q.c_str(), loc::t(L"tools.title"), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        wt::CleanBreakResult a = wt::applyCleanBreaks(app);
        showInfo(owner, loc::f(L"tool.clean_done", { std::to_wstring(a.trimmed), std::to_wstring(a.lineBreaks), std::to_wstring(a.appendix) }));
    });
}

void toolConvertLayout(HWND owner, IDispatch* app, int mode)
{
    runTool(owner, [&]() {
        wt::LayoutConvertResult r = wt::convertLayout(app, mode);
        std::wstring msg;
        auto addLine = [&msg](const std::wstring& line) { if (!msg.empty()) msg += L"\r\n"; msg += line; };
        if (mode == 0 || mode == 2)
        {
            if (r.headerConverted) addLine(loc::t(L"layout.header_converted"));
            else if (r.headerFound) addLine(loc::t(L"layout.header_failed"));
            else addLine(loc::t(L"layout.header_not_found"));
        }
        if (mode == 1 || mode == 2)
        {
            if (r.signerConverted) addLine(loc::t(L"layout.signer_converted"));
            else if (r.signerFound) addLine(loc::t(L"layout.signer_failed"));
            else addLine(loc::t(L"layout.signer_not_found"));
        }
        showInfo(owner, msg);
    });
}

void toolFontSize(HWND owner, IDispatch* app, int size)
{
    runTool(owner, [&]() {
        int n = wt::setBodyFontSize(app, (float)size);
        if (n > 0) showInfo(owner, loc::f(L"tool.fontsize_done", { std::to_wstring(size), std::to_wstring(n) }));
        else showInfo(owner, loc::t(L"tool.fontsize_none"));
    });
}

void toolTone(HWND owner, IDispatch* app, bool newStyle)
{
    runTool(owner, [&]() {
        int chars = 0;
        int paras = wt::applyTonePlacementDoc(app, newStyle, chars);
        if (chars == 0) { showInfo(owner, loc::t(L"tool.tone_none")); return; }
        showInfo(owner, loc::f(newStyle ? L"tool.tone_new_done" : L"tool.tone_old_done", { std::to_wstring(chars), std::to_wstring(paras) }));
    });
}

void toolIy(HWND owner, IDispatch* app, bool useI)
{
    runTool(owner, [&]() {
        int words = 0;
        int paras = wt::applyIyDoc(app, useI, words);
        if (words == 0) { showInfo(owner, loc::t(L"tool.iy_none")); return; }
        showInfo(owner, loc::f(useI ? L"tool.iy_i_done" : L"tool.iy_y_done", { std::to_wstring(words), std::to_wstring(paras) }));
    });
}

void toolDecimalComma(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int numbers = 0;
        int paras = wt::applyDecimalCommaDoc(app, numbers);
        (void)paras;
        if (numbers == 0) { showInfo(owner, loc::t(L"tool.decimal_none")); return; }
        showInfo(owner, loc::f(L"tool.decimal_done", { std::to_wstring(numbers) }));
    });
}

void toolSpacing(HWND owner, IDispatch* app, int dir)
{
    runTool(owner, [&]() {
        bool ok = wt::adjustSelectionSpacing(app, dir);
        if (!ok) showInfo(owner, loc::t(L"tool.spacing_need_selection"));
    });
}

void toolFitOrphan(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        wt::FitResult r = wt::fitSelectedParagraphs(app);
        if (r.noSelection) { showInfo(owner, loc::t(L"tool.fit_no_selection")); return; }
        showInfo(owner, loc::f(L"tool.fit_result", {
            std::to_wstring(r.fixed), std::to_wstring(r.noOrphan), std::to_wstring(r.failed), std::to_wstring(r.skipped)
        }));
    });
}

void toolCleanExcel(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int cells = 0;
        bool ok = wt::cleanExcelTables(app, cells);
        if (!ok) { showInfo(owner, loc::t(L"tool.excel_need_table")); return; }
        if (cells == 0) showInfo(owner, loc::t(L"tool.excel_none"));
        else showInfo(owner, loc::f(L"tool.excel_done", { std::to_wstring(cells) }));
    });
}

namespace {

// Khung giao diện Fluent dùng chung cho các hộp thoại nhỏ (Chèn mã QR, Tùy chọn giãn chữ):
// header xanh đậm + logo + title/subtitle, nền kem, footer kem + nút.
void paintStyledChrome(HWND hwnd, ToolsGfx& gfx, int footerTop)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    ui::fillRectColor(hdc, rc, ui::Cream);
    RECT header = { 0, 0, rc.right, ui::sy(72) };
    ui::fillRectColor(hdc, header, ui::DarkGreen);
    RECT accent = { 0, ui::sy(70), rc.right, ui::sy(72) };
    ui::fillRectColor(hdc, accent, ui::HeaderAccent);
    RECT footer = { 0, ui::sy(footerTop), rc.right, rc.bottom };
    ui::fillRectColor(hdc, footer, ui::FooterBg);
    RECT line = { 0, ui::sy(footerTop), rc.right, ui::sy(footerTop) + 1 };
    ui::fillRectColor(hdc, line, ui::BorderColor);
    if (gfx.logo)
        DrawIconEx(hdc, ui::sx(18), ui::sy(16), gfx.logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
    EndPaint(hwnd, &ps);
}

void selectEditText(HWND dlg, int id)
{
    HWND edit = GetDlgItem(dlg, id);
    if (!edit) return;
    SetFocus(edit);
    SendMessageW(edit, EM_SETSEL, 0, -1);
}

// --- Hộp thoại Chèn mã QR (Fluent, đồng bộ với Đọc số tiền / Thông tin Add-in) ---
struct QrState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    HWND dlg = nullptr;
    ToolsGfx gfx;
    int footerTop = 284;
};

QrState* qrState(HWND hwnd) { return (QrState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

void submitQr(HWND hwnd, QrState* st)
{
    std::wstring text = trim(ui::getText(hwnd, IDC_QR_TEXT));
    if (text.empty())
    {
        MessageBoxW(hwnd, loc::t(L"qr.empty"), loc::t(L"qr.window_title"), MB_OK | MB_ICONINFORMATION);
        selectEditText(hwnd, IDC_QR_TEXT);
        return;
    }
    std::wstring err;
    if (!st || !wt::insertQrCode(st->app, text, err))
    {
        std::wstring msg = loc::f(L"qr.failed", { err });
        MessageBoxW(hwnd, msg.c_str(), loc::t(L"qr.window_title"), MB_OK | MB_ICONERROR);
        selectEditText(hwnd, IDC_QR_TEXT);
        return;
    }
    EndDialog(hwnd, IDOK);
}

INT_PTR CALLBACK QrDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    QrState* st = qrState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (QrState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 560, 372);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"qr.window_title"));
        st->gfx.init(st->hInst);
        ToolsGfx& g = st->gfx;

        ui::label(hwnd, IDC_QR_TITLE, loc::t(L"qr.heading"), 70, 10, 470, 28, g.fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_QR_SUBTITLE, loc::t(L"qr.subtitle"), 72, 39, 470, 20, g.fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_QR_LABEL, loc::t(L"qr.label"), 24, 92, 512, 18, g.fSmallBold, SS_NOPREFIX);
        HWND edit = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                WS_EX_CLIENTEDGE, IDC_QR_TEXT, 24, 112, 512, 30, g.fInput);
        SendMessageW(edit, EM_SETLIMITTEXT, 600, 0);
        ui::label(hwnd, IDC_QR_HINT, loc::t(L"qr.hint"), 24, 154, 512, 44, g.fSmall, SS_NOPREFIX);

        ui::control(hwnd, L"BUTTON", loc::t(L"qr.ok"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                    0, IDC_QR_BTN_INSERT, 252, st->footerTop + 16, 194, 38, g.fButton);
        ui::control(hwnd, L"BUTTON", loc::t(L"qr.cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_QR_BTN_CANCEL, 458, st->footerTop + 16, 78, 38, g.fButton);

        std::wstring initial = wt::selectionText(st->app);
        if (initial.size() <= 600 && !initial.empty()) SetWindowTextW(edit, initial.c_str());
        selectEditText(hwnd, IDC_QR_TEXT);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_QR_TITLE || id == IDC_QR_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_QR_TITLE ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->gfx.brHeader;
        }
        if (id == IDC_QR_LABEL) { SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)st->gfx.brBg; }
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->gfx.brBg;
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
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)st->gfx.brFooter;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        if (!st) break;
        paintStyledChrome(hwnd, st->gfx, st->footerTop);
        return TRUE;
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if ((id == IDC_QR_BTN_INSERT || id == IDOK) && (code == BN_CLICKED || code == 0))
        {
            submitQr(hwnd, st);
            return TRUE;
        }
        if ((id == IDC_QR_BTN_CANCEL || id == IDCANCEL) && (code == BN_CLICKED || code == 0))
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

// --- Hộp thoại Tùy chọn giãn chữ (bước co / giãn mỗi lần bấm) ---
struct SpacingState
{
    HINSTANCE hInst = nullptr;
    HWND dlg = nullptr;
    ToolsGfx gfx;
    int footerTop = 252;
};

SpacingState* spacingState(HWND hwnd) { return (SpacingState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

std::wstring formatStepValue(double value)
{
    wchar_t buf[32];
    swprintf(buf, 32, L"%.2f", value);
    std::wstring s = buf;
    while (s.size() > 1 && s.back() == L'0') s.pop_back();
    if (!s.empty() && s.back() == L'.') s.pop_back();
    if (!loc::isEn())
        for (wchar_t& c : s) if (c == L'.') c = L',';
    return s;
}

bool parseStepValue(const std::wstring& input, double& out)
{
    std::wstring s = trim(input);
    if (s.empty()) return false;
    for (wchar_t& c : s) if (c == L',') c = L'.';
    wchar_t* end = nullptr;
    double v = wcstod(s.c_str(), &end);
    if (end == s.c_str()) return false;
    while (*end == L' ' || *end == L'\t') end++;
    if (*end != 0) return false;
    if (!(v >= 0.05 && v <= 2.0)) return false;
    out = std::round(v * 100.0) / 100.0;
    return true;
}

INT_PTR CALLBACK SpacingDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    SpacingState* st = spacingState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (SpacingState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 560, 340);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"spacing_opts.window_title"));
        st->gfx.init(st->hInst);
        ToolsGfx& g = st->gfx;

        ui::label(hwnd, IDC_QR_TITLE, loc::t(L"spacing_opts.heading"), 70, 10, 470, 28, g.fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_QR_SUBTITLE, loc::t(L"spacing_opts.subtitle"), 72, 39, 470, 20, g.fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_SP_CONDENSE_LABEL, loc::t(L"spacing_opts.condense_label"), 24, 92, 240, 18, g.fSmallBold, SS_NOPREFIX);
        HWND e1 = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                              WS_EX_CLIENTEDGE, IDC_SP_EDIT_CONDENSE, 24, 112, 220, 32, g.fInput);
        SendMessageW(e1, EM_SETLIMITTEXT, 10, 0);
        ui::label(hwnd, IDC_SP_EXPAND_LABEL, loc::t(L"spacing_opts.expand_label"), 296, 92, 240, 18, g.fSmallBold, SS_NOPREFIX);
        HWND e2 = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                              WS_EX_CLIENTEDGE, IDC_SP_EDIT_EXPAND, 296, 112, 220, 32, g.fInput);
        SendMessageW(e2, EM_SETLIMITTEXT, 10, 0);
        SetWindowTextW(e1, formatStepValue(wt::getCharSpacingStep(false)).c_str());
        SetWindowTextW(e2, formatStepValue(wt::getCharSpacingStep(true)).c_str());
        ui::label(hwnd, IDC_SP_HINT, loc::t(L"spacing_opts.hint"), 24, 164, 512, 70, g.fSmall, SS_NOPREFIX);

        ui::control(hwnd, L"BUTTON", loc::t(L"spacing_opts.save"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                    0, IDC_SP_BTN_SAVE, 252, st->footerTop + 16, 194, 38, g.fButton);
        ui::control(hwnd, L"BUTTON", loc::t(L"spacing_opts.cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                    0, IDC_SP_BTN_CANCEL, 458, st->footerTop + 16, 78, 38, g.fButton);
        selectEditText(hwnd, IDC_SP_EDIT_CONDENSE);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_QR_TITLE || id == IDC_QR_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_QR_TITLE ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->gfx.brHeader;
        }
        if (id == IDC_SP_CONDENSE_LABEL || id == IDC_SP_EXPAND_LABEL) { SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)st->gfx.brBg; }
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->gfx.brBg;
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
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)st->gfx.brFooter;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        if (!st) break;
        paintStyledChrome(hwnd, st->gfx, st->footerTop);
        return TRUE;
    case WM_COMMAND:
    {
        if (!st) return TRUE;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if ((id == IDC_SP_BTN_SAVE || id == IDOK) && (code == BN_CLICKED || code == 0))
        {
            double condense = 0.1, expand = 0.1;
            bool ok1 = parseStepValue(ui::getText(hwnd, IDC_SP_EDIT_CONDENSE), condense);
            bool ok2 = parseStepValue(ui::getText(hwnd, IDC_SP_EDIT_EXPAND), expand);
            if (!ok1 || !ok2)
            {
                MessageBoxW(hwnd, loc::t(L"spacing_opts.invalid"), loc::t(L"spacing_opts.window_title"), MB_OK | MB_ICONINFORMATION);
                selectEditText(hwnd, ok1 ? IDC_SP_EDIT_EXPAND : IDC_SP_EDIT_CONDENSE);
                return TRUE;
            }
            wt::setCharSpacingStep(false, condense);
            wt::setCharSpacingStep(true, expand);
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        if ((id == IDC_SP_BTN_CANCEL || id == IDCANCEL) && (code == BN_CLICKED || code == 0))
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

} // namespace

void showQrCodeDialog(HINSTANCE hInst, HWND owner, IDispatch* app)
{
    QrState st;
    st.hInst = hInst;
    st.app = app;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_QR), owner, QrDlgProc, (LPARAM)&st);
    st.gfx.destroy();
}

void showSpacingOptionsDialog(HINSTANCE hInst, HWND owner)
{
    SpacingState st;
    st.hInst = hInst;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_SPACING_OPTS), owner, SpacingDlgProc, (LPARAM)&st);
    st.gfx.destroy();
}

void toolUnicode(HWND owner, IDispatch* app)
{
    runTool(owner, [&]() {
        int chars = 0;
        int paras = wt::convertLegacyToUnicode(app, chars);
        if (paras == 0) { showInfo(owner, loc::t(L"tool.unicode_none")); return; }
        showInfo(owner, loc::f(L"tool.unicode_done", { std::to_wstring(paras), std::to_wstring(chars) }));
    });
}
