#include "dialogs.h"
#include "resource.h"
#include "localization.h"
#include "app_error.h"
#include "dispatch.h"
#include "log.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include <string>
#include <vector>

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

struct DialogGfx
{
    HBRUSH brCream = nullptr;
    HBRUSH brFooter = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HBRUSH brPanel = nullptr;
    HFONT title = nullptr;
    HFONT subtitle = nullptr;
    HFONT body = nullptr;
    HFONT smallFont = nullptr;
    HFONT smallBold = nullptr;
    HFONT mono = nullptr;
    HFONT undo = nullptr;
    HFONT btn = nullptr;
    HICON logo = nullptr;

    void init(HINSTANCE hInst, double titlePt, int logoSize)
    {
        brCream = CreateSolidBrush(ui::Cream);
        brFooter = CreateSolidBrush(ui::FooterBg);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        brPanel = CreateSolidBrush(ui::PanelBg);
        title = ui::createFont(titlePt, true, false, false, L"Cambria");
        subtitle = ui::createFont(9.2, false, false, false, L"Segoe UI");
        body = ui::createFont(9.75, false, false, false, L"Segoe UI");
        smallFont = ui::createFont(8.75, false, false, false, L"Segoe UI");
        smallBold = ui::createFont(8.25, true, false, false, L"Segoe UI");
        mono = ui::createFont(10.0, false, false, false, L"Consolas");
        undo = ui::createFont(9.0, true, false, false, L"Segoe UI");
        btn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(logoSize), ui::sy(logoSize), LR_DEFAULTCOLOR);
    }

    void destroy()
    {
        HBRUSH brushes[] = { brCream, brFooter, brHeader, brWhite, brPanel };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { title, subtitle, body, smallFont, smallBold, mono, undo, btn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brFooter = brHeader = brWhite = brPanel = nullptr;
        title = subtitle = body = smallFont = smallBold = mono = undo = btn = nullptr;
        logo = nullptr;
    }
};

int footerBtnY(int footerTop) { return footerTop + 30; }

HWND createEdit(HWND dlg, int id, DWORD extraStyle, int x, int y, int w, int h, HFONT font)
{
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | ES_NOHIDESEL | extraStyle;
    return ui::control(dlg, L"EDIT", L"", style, WS_EX_CLIENTEDGE, id, x, y, w, h, font);
}

HWND createMemo(HWND dlg, int id, int x, int y, int w, int h, HFONT font)
{
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN | ES_NOHIDESEL;
    return ui::control(dlg, L"EDIT", L"", style, WS_EX_CLIENTEDGE, id, x, y, w, h, font);
}

bool isChecked(HWND dlg, int id)
{
    return SendMessageW(GetDlgItem(dlg, id), BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void collectPreferences(HWND dlg, OptionsDialogData* data)
{
    if (!data) return;
    data->skipYellow = isChecked(dlg, IDC_CHK_SKIP_YELLOW);
    data->skipBookmark = isChecked(dlg, IDC_CHK_SKIP_BOOKMARK);
    data->protectedText = ui::getText(dlg, IDC_PROTECTED_EDIT);
}

void setEditText(HWND dlg, int id, const std::wstring& text)
{
    HWND edit = GetDlgItem(dlg, id);
    if (!edit) return;
    SendMessageW(edit, WM_SETREDRAW, FALSE, 0);
    SetWindowTextW(edit, text.c_str());
    SendMessageW(edit, EM_SETSEL, 0, 0);
    SendMessageW(edit, EM_SCROLLCARET, 0, 0);
    SendMessageW(edit, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(edit, nullptr, TRUE);
}

void showError(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
}

void showInfo(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
}

// ======================================================================
// Result dialog
// ======================================================================

std::wstring buildResultSummary(const ResultDialogData& d)
{
    std::wstring out;
    auto line = [&out](const std::wstring& s) { out += s; out += L"\r\n"; };

    if (d.autoDetect && d.detection)
    {
        line(loc::f(L"result.auto_detected", { loc::standard(d.detection->standard) }));
        std::vector<std::wstring> reasons = loc::reasons(*d.detection);
        if (!reasons.empty()) line(loc::f(L"result.signals", { loc::joinReasons(*d.detection, 5) }));
        else line(loc::t(L"result.no_signals"));
        line(L"");
    }

    const wd::ApplySummary& s = *d.summary;
    line(loc::t(L"result.section_text"));
    if (!s.textApplied)
    {
        line(loc::t(L"result.text_disabled"));
    }
    else
    {
        auto appendCount = [&line, &s](int value, const wchar_t* countKey) {
            if (value > 0) line(L"  • " + std::to_wstring(value) + L" " + loc::countLabel(countKey));
        };
        appendCount(s.counts.dash, L"dash");
        appendCount(s.counts.quote, L"quote");
        appendCount(s.counts.ampersand, L"ampersand");
        appendCount(s.counts.commaBeforeVa, L"commaBeforeVa");
        appendCount(s.counts.pageRange, L"pageRange");
        if (s.counts.total() == 0)
            line(loc::t(L"result.no_text_changes"));
        else
            line(loc::f(L"result.replaced", { std::to_wstring(s.replacements), std::to_wstring(s.changedParagraphs), std::to_wstring(s.processedParagraphs) }));
    }
    line(L"");

    if (s.layoutApplied && s.hasLayoutStandard)
    {
        line(loc::f(L"result.section_layout", { loc::standard(s.layoutStandard) }));
        for (const auto& pair : s.layoutCounts)
        {
            if (pair.second > 0) line(L"  • " + loc::styleKind(pair.first) + L" ×" + std::to_wstring(pair.second));
        }
        line(loc::t(L"result.layout_applied"));
        line(L"");
    }

    if (s.wroteChanges && s.revisionCount > 0 && (s.trackRequested || s.wordTrackWasOn))
    {
        line(loc::t(L"result.section_track"));
        std::wstring countText = std::to_wstring(s.revisionCount);
        if (s.trackRequested)
            line(loc::f(L"result.track_recorded", { countText }));
        else
            line(loc::f(L"result.track_word_was_on", { countText }));
        line(L"");
    }

    if (!s.notes.empty())
    {
        line(loc::t(L"result.section_notes"));
        for (const auto& note : s.notes) line(loc::f(L"result.one_note", { loc::noteText(note) }));
        line(L"");
    }

    if (s.skippedParagraphs > 0)
    {
        line(loc::f(L"result.skipped", { std::to_wstring(s.skippedParagraphs) }));
        line(L"");
    }

    line(loc::t(L"result.general_note"));
    return out;
}

struct ResultState
{
    HINSTANCE hInst = nullptr;
    const ResultDialogData* data = nullptr;
    DialogGfx gfx;
    COLORREF undoColor = ui::Green;
    int footerTop = 0;
};

LRESULT onResultCtlColor(HDC hdc, HWND control, ResultState* state)
{
    int id = GetDlgCtrlID(control);
    if (id == IDC_HEADER_TITLE)
    {
        SetTextColor(hdc, ui::HeaderText);
        SetBkColor(hdc, ui::DarkGreen);
        return (LRESULT)state->gfx.brHeader;
    }
    if (id == IDC_HEADER_SUBTITLE)
    {
        SetTextColor(hdc, ui::HeaderSubText);
        SetBkColor(hdc, ui::DarkGreen);
        return (LRESULT)state->gfx.brHeader;
    }
    if (id == IDC_RESULT_BODY)
    {
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::White);
        return (LRESULT)state->gfx.brWhite;
    }
    if (id == IDC_FOOTER_UNDO)
    {
        SetTextColor(hdc, state->undoColor);
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)state->gfx.brFooter;
    }
    SetTextColor(hdc, ui::Ink);
    SetBkColor(hdc, ui::Cream);
    return (LRESULT)state->gfx.brCream;
}

// Result dialog cần cả state và data; dùng biến static truyền qua lParam.
struct ResultInit
{
    ResultState* state;
    const ResultDialogData* data;
};

INT_PTR CALLBACK ResultDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    ResultState* state = (ResultState*)GetWindowLongPtrW(hwnd, DWLP_USER);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        ResultInit* init = (ResultInit*)lParam;
        state = init->state;
        state->data = init->data;
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)state);
        const ResultDialogData& d = *state->data;

        ui::setDialogIcon(hwnd, state->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 680, 620);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"result.window_title"));

        state->footerTop = 620 - 96;
        state->gfx.init(state->hInst, 16.5, 44);
        const bool tracked = d.summary->wroteChanges && d.summary->revisionCount > 0 &&
                             (d.summary->trackRequested || d.summary->wordTrackWasOn);
        state->undoColor = (d.summary->undoGrouped || !d.summary->wroteChanges) ? ui::Green : ui::Amber;

        ui::label(hwnd, IDC_HEADER_TITLE, loc::t(L"result.title"), 76, 12, 580, 34, state->gfx.title, SS_NOPREFIX);
        std::wstring subtitle = loc::f(L"result.standard_line",
            { loc::standard(d.resolved), loc::t(d.useSelection ? L"scope.selection" : L"scope.document") });
        ui::label(hwnd, IDC_HEADER_SUBTITLE, subtitle, 78, 48, 584, 24, state->gfx.subtitle, SS_NOPREFIX);

        HWND body = createEdit(hwnd, IDC_RESULT_BODY, 0, 16, 98, 648, 416, state->gfx.body);
        SetWindowTextW(body, buildResultSummary(d).c_str());

        const wchar_t* undoKey;
        if (tracked) undoKey = d.summary->undoGrouped ? L"result.undo_grouped_tracked" : L"result.undo_not_grouped_tracked";
        else if (!d.summary->wroteChanges) undoKey = L"result.nothing_written";
        else undoKey = d.summary->undoGrouped ? L"result.undo_grouped" : L"result.undo_not_grouped";
        std::wstring undoText = loc::t(undoKey);
        ui::label(hwnd, IDC_FOOTER_UNDO, undoText, 18, state->footerTop + 16, 524, 64, state->gfx.undo, SS_NOPREFIX);

        HWND close = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_close")).c_str(),
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDOK,
                                 560, state->footerTop + 30, 100, 36, state->gfx.btn);
        SetFocus(close);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!state) break;
        return onResultCtlColor((HDC)wParam, (HWND)lParam, state);
    }
    case WM_CTLCOLORBTN:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)state->gfx.brFooter;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        if (!state) break;
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        ui::fillRectColor(hdc, rc, ui::Cream);
        RECT header = { 0, 0, rc.right, ui::sy(86) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT footer = { 0, ui::sy(state->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(state->footerTop), rc.right, ui::sy(state->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (state->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(20), state->gfx.logo, ui::sx(44), ui::sy(44), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, IDOK);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

// ======================================================================
// Options dialog
// ======================================================================

struct OptionsState
{
    HINSTANCE hInst = nullptr;
    OptionsDialogData* data = nullptr;
    DialogGfx gfx;
    int footerTop = 0;
    HWND dlg = nullptr;
};

struct OptionsInit
{
    OptionsState* state;
    OptionsDialogData* data;
};

StandardId manualStandardFromCombo(HWND dlg)
{
    HWND combo = GetDlgItem(dlg, IDC_CBO_STD);
    int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    switch (sel)
    {
    case 1: return StandardId::General;
    case 2: return StandardId::Admin;
    case 3: return StandardId::Apa;
    default: return (StandardId)(-1);
    }
}

bool isManualStandard(HWND dlg) { return (int)manualStandardFromCombo(dlg) >= 0; }

void invalidatePreview(HWND dlg)
{
    setEditText(dlg, IDC_SUMMARY_EDIT, loc::t(L"options.preview_placeholder"));
    setEditText(dlg, IDC_PREVIEW_EDIT, L"");
}

void updateStandardInfo(HWND dlg, OptionsState* state)
{
    HWND chkLayout = GetDlgItem(dlg, IDC_CHK_LAYOUT);
    StandardId manual = manualStandardFromCombo(dlg);
    if ((int)manual < 0)
    {
        EnableWindow(chkLayout, TRUE);
        std::wstring info = loc::t(L"options.auto.line1");
        info += L"\r\n\r\n";
        info += loc::t(L"options.auto.admin"); info += L"\r\n";
        info += loc::t(L"options.auto.academic"); info += L"\r\n";
        info += loc::t(L"options.auto.other"); info += L"\r\n\r\n";
        info += loc::t(L"options.auto.note");
        setEditText(dlg, IDC_INFO_EDIT, info);
        return;
    }

    EnableWindow(chkLayout, manual != StandardId::General);
    SendMessageW(chkLayout, BM_SETCHECK, manual != StandardId::General ? BST_CHECKED : BST_UNCHECKED, 0);

    std::wstring text = loc::standard(manual);
    text += L"\r\n";
    text += loc::guideShort(manual);
    text += L"\r\n\r\n";
    text += loc::t(L"options.info.rules_heading");
    text += L"\r\n";
    for (const auto& bullet : loc::guideBullets(manual))
    {
        text += L"• ";
        text += bullet;
        text += L"\r\n";
    }
    text += L"\r\n";
    if (manual == StandardId::Admin) { text += loc::t(L"options.info.admin_note"); text += L"\r\n"; }
    else if (manual == StandardId::Apa) { text += loc::t(L"options.info.apa_note"); text += L"\r\n"; }
    setEditText(dlg, IDC_INFO_EDIT, text);
    (void)state;
}

void resolveStandard(HWND dlg, const std::wstring& text, StandardId& resolved, bool& autoDetected, DetectionResult& detection)
{
    StandardId manual = manualStandardFromCombo(dlg);
    if ((int)manual >= 0)
    {
        resolved = manual;
        autoDetected = false;
        return;
    }
    detection = detect(text);
    resolved = detection.standard;
    autoDetected = true;
}

void runPreview(HWND dlg, OptionsState* state)
{
    try
    {
        bool textOn = isChecked(dlg, IDC_CHK_TEXT);
        bool layoutOn = isChecked(dlg, IDC_CHK_LAYOUT);
        bool selection = isChecked(dlg, IDC_RAD_SEL);
        bool trackOn = isChecked(dlg, IDC_CHK_TRACK);
        wd::SkipOptions skip;
        skip.yellowHighlight = isChecked(dlg, IDC_CHK_SKIP_YELLOW);
        skip.bookmark = isChecked(dlg, IDC_CHK_SKIP_BOOKMARK);
        std::vector<std::wstring> terms = parseProtectedTerms(ui::getText(dlg, IDC_PROTECTED_EDIT));

        wd::WordSnapshot snapshot = wd::readSnapshot(state->data->app, selection, true, skip);
        if (snapshot.paragraphs.empty())
        {
            showInfo(dlg, loc::t(L"options.err_no_paragraphs"));
            return;
        }
        if (snapshot.skippedParagraphs == (int)snapshot.paragraphs.size())
        {
            showError(dlg, loc::t(L"err.all_skipped"));
            return;
        }

        StandardId resolved = StandardId::General;
        bool autoDetected = false;
        DetectionResult detection;
        resolveStandard(dlg, snapshot.processableText, resolved, autoDetected, detection);
        bool wantsLayout = layoutOn && (resolved == StandardId::Admin || resolved == StandardId::Apa);
        if (!textOn && !wantsLayout)
        {
            showInfo(dlg, loc::t(L"err.no_action"));
            return;
        }

        // Xem trước từng đoạn: đoạn bị bỏ qua giữ nguyên, đoạn khác áp dụng từ điển bảo vệ.
        NormalizeResult normalized;
        if (textOn)
        {
            std::wstring previewText;
            bool first = true;
            for (const auto& p : snapshot.paragraphs)
            {
                NormalizeResult one;
                if (p.skipped) one.text = p.text;
                else one = normalizeText(p.text, resolved, terms);
                normalized.counts.add(one.counts);
                if (!first) previewText.push_back(L'\n');
                first = false;
                previewText += one.text;
            }
            normalized.text = previewText;
        }
        else
        {
            normalized.text = snapshot.text;
        }

        LayoutPlan plan;
        bool hasPlan = false;
        if (wantsLayout)
        {
            std::vector<ParagraphInfo> infos;
            infos.reserve(snapshot.paragraphs.size());
            for (const auto& p : snapshot.paragraphs)
            {
                std::wstring normalizedParagraph = p.text;
                if (textOn && !p.skipped) normalizedParagraph = normalizeText(p.text, resolved, terms).text;
                infos.push_back(ParagraphInfo(normalizedParagraph, p.inTable, p.isCentered, p.isBold, p.skipped));
            }
            plan = resolved == StandardId::Apa ? planApa(infos) : planAdmin(infos);
            hasPlan = true;
        }

        std::wstring summary;
        auto line = [&summary](const std::wstring& s) { summary += s; summary += L"\r\n"; };

        line(loc::f(autoDetected ? L"preview.standard_auto" : L"preview.standard_manual", { loc::standard(resolved) }));
        line(loc::f(L"preview.scope", { loc::t(selection ? L"scope.selection" : L"scope.document"), std::to_wstring(snapshot.paragraphs.size()) }));
        if (snapshot.skippedParagraphs > 0) line(loc::f(L"preview.skipped", { std::to_wstring(snapshot.skippedParagraphs) }));
        if (!terms.empty()) line(loc::f(L"preview.protected", { std::to_wstring(terms.size()) }));
        if (trackOn) line(loc::t(L"preview.track_on"));
        if (autoDetected)
        {
            std::vector<std::wstring> reasons = loc::reasons(detection);
            if (!reasons.empty()) line(loc::f(L"preview.signals", { loc::joinReasons(detection, 5) }));
            else line(loc::t(L"preview.no_signals"));
        }
        line(L"");

        if (textOn)
        {
            summary += loc::t(L"preview.text_prefix");
            if (normalized.counts.total() == 0)
            {
                line(loc::t(L"preview.text_none"));
            }
            else
            {
                std::wstring parts;
                auto addPart = [&parts, &normalized](int value, const wchar_t* key) {
                    if (value <= 0) return;
                    if (!parts.empty()) parts += L", ";
                    parts += std::to_wstring(value) + L" " + loc::countLabel(key);
                };
                addPart(normalized.counts.dash, L"dash");
                addPart(normalized.counts.quote, L"quote");
                addPart(normalized.counts.ampersand, L"ampersand");
                addPart(normalized.counts.commaBeforeVa, L"commaBeforeVa");
                addPart(normalized.counts.pageRange, L"pageRange");
                line(loc::f(L"preview.changes", { std::to_wstring(normalized.counts.total()), parts }));
            }
        }
        else
        {
            line(std::wstring(loc::t(L"preview.text_prefix")) + loc::t(L"preview.text_off"));
        }

        if (hasPlan)
        {
            line(loc::f(L"preview.layout_heading", { loc::shortStandard(resolved) }));
            std::wstring counts;
            for (const auto& pair : plan.counts)
            {
                if (pair.second > 0) counts += L"  " + loc::styleKind(pair.first) + L" ×" + std::to_wstring(pair.second) + L";";
            }
            line(counts);
            line(loc::t(L"preview.layout_note"));
        }
        setEditText(dlg, IDC_SUMMARY_EDIT, summary);

        const size_t limit = 30000;
        std::wstring previewSource = normalized.text;
        bool truncated = previewSource.size() > limit;
        std::wstring shown = truncated ? previewSource.substr(0, limit) : previewSource;
        if (truncated)
        {
            shown += L"\n";
            shown += loc::f(L"preview.truncated", { std::to_wstring(previewSource.size() - limit) });
        }
        // Chuẩn hóa xuống dòng cho EDIT (CRLF).
        std::wstring editText;
        editText.reserve(shown.size() + shown.size() / 16 + 16);
        for (size_t i = 0; i < shown.size(); i++)
        {
            wchar_t c = shown[i];
            if (c == L'\r')
            {
                if (i + 1 < shown.size() && shown[i + 1] == L'\n') i++;
                editText += L"\r\n";
            }
            else if (c == L'\n') editText += L"\r\n";
            else editText.push_back(c);
        }
        setEditText(dlg, IDC_PREVIEW_EDIT, editText);
    }
    catch (const AppError& ex)
    {
        showError(dlg, ex.wideMessage);
    }
    catch (const std::exception& ex)
    {
        showError(dlg, util::utf8ToWide(ex.what()));
    }
    catch (...)
    {
        showError(dlg, L"Có lỗi không xác định.");
    }
}

void requestApply(HWND dlg, OptionsState* state)
{
    try
    {
        bool selection = isChecked(dlg, IDC_RAD_SEL);
        bool textOn = isChecked(dlg, IDC_CHK_TEXT);
        bool layoutOn = isChecked(dlg, IDC_CHK_LAYOUT);
        bool trackOn = isChecked(dlg, IDC_CHK_TRACK);
        wd::SkipOptions skip;
        skip.yellowHighlight = isChecked(dlg, IDC_CHK_SKIP_YELLOW);
        skip.bookmark = isChecked(dlg, IDC_CHK_SKIP_BOOKMARK);

        // Luôn đọc thử phạm vi để báo lỗi (chưa chọn vùng, tài liệu trống…) trước khi đóng hộp thoại.
        wd::WordSnapshot snapshot = wd::readSnapshot(state->data->app, selection, false, skip);
        if (snapshot.skippedParagraphs == (int)snapshot.paragraphs.size())
        {
            showError(dlg, loc::t(L"err.all_skipped"));
            return;
        }

        StandardId resolved = StandardId::General;
        bool autoDetected = false;
        DetectionResult detection;
        resolveStandard(dlg, snapshot.processableText, resolved, autoDetected, detection);

        bool wantsLayout = layoutOn && (resolved == StandardId::Admin || resolved == StandardId::Apa);
        if (!textOn && !wantsLayout)
        {
            showInfo(dlg, loc::t(L"err.no_action"));
            return;
        }

        OptionsDialogData* data = state->data;
        data->resolvedStandard = resolved;
        data->autoDetected = autoDetected;
        data->hasDetection = autoDetected;
        data->detection = detection;
        data->useSelection = selection;
        data->applyTextRules = textOn;
        data->applyLayoutRules = wantsLayout;
        data->trackChanges = trackOn;
        collectPreferences(dlg, data);
        data->applyRequested = true;
        EndDialog(dlg, IDOK);
    }
    catch (const AppError& ex)
    {
        showError(dlg, ex.wideMessage);
    }
    catch (const std::exception& ex)
    {
        showError(dlg, util::utf8ToWide(ex.what()));
    }
    catch (...)
    {
        showError(dlg, L"Có lỗi không xác định.");
    }
}

INT_PTR CALLBACK OptionsDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    OptionsState* state = (OptionsState*)GetWindowLongPtrW(hwnd, DWLP_USER);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        OptionsInit* init = (OptionsInit*)lParam;
        state = init->state;
        state->data = init->data;
        state->dlg = hwnd;
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)state);
        OptionsDialogData& d = *state->data;

        ui::setDialogIcon(hwnd, state->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 980, 832);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"options.window_title"));

        state->footerTop = 832 - 96;
        state->gfx.init(state->hInst, 16.0, 44);
        DialogGfx& g = state->gfx;

        ui::label(hwnd, IDC_HEADER_TITLE, loc::t(L"options.title"), 76, 10, 860, 32, g.title, SS_NOPREFIX);
        ui::label(hwnd, IDC_HEADER_SUBTITLE, loc::t(L"options.subtitle"), 78, 44, 880, 22, g.subtitle, SS_NOPREFIX);

        // Hai panel trắng.
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_WHITERECT, 0, IDC_PANEL_LEFT, 18, 90, 300, 632, nullptr);
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_WHITERECT, 0, IDC_PANEL_RIGHT, 330, 90, 632, 632, nullptr);

        // Cột trái.
        ui::label(hwnd, IDC_STD_LABEL, loc::t(L"options.standard_label"), 30, 102, 276, 18, g.smallBold, SS_NOPREFIX);
        HWND combo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                 0, IDC_CBO_STD, 30, 122, 276, 220, g.body);
        const wchar_t* standardItems[] = {
            L"options.standard.auto", L"options.standard.general", L"options.standard.admin", L"options.standard.apa"
        };
        for (const wchar_t* key : standardItems)
        {
            std::wstring item = loc::t(key);
            SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);

        ui::label(hwnd, IDC_SCOPE_LABEL, loc::t(L"options.scope_label"), 30, 160, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.scope.document")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP, 0, IDC_RAD_DOC,
                    30, 181, 270, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.scope.selection")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON, 0, IDC_RAD_SEL,
                    30, 205, 276, 22, g.body);

        ui::label(hwnd, IDC_WHAT_LABEL, loc::t(L"options.what_label"), 30, 242, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_text")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_TEXT,
                    30, 263, 276, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_layout")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_LAYOUT,
                    30, 288, 276, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_track")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_TRACK,
                    30, 313, 276, 22, g.body);
        ui::label(hwnd, IDC_TRACK_HINT, loc::t(L"options.track_hint"), 30, 338, 276, 46, g.smallFont, SS_NOPREFIX);

        ui::label(hwnd, IDC_SKIP_LABEL, loc::t(L"options.skip_label"), 30, 390, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_skip_yellow")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_SKIP_YELLOW,
                    30, 411, 282, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_skip_bookmark")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_SKIP_BOOKMARK,
                    30, 435, 282, 22, g.body);

        ui::label(hwnd, IDC_INFO_LABEL, loc::t(L"options.info_label"), 30, 464, 276, 18, g.smallBold, SS_NOPREFIX);
        createEdit(hwnd, IDC_INFO_EDIT, 0, 30, 484, 276, 222, g.smallFont);

        // Cột phải.
        ui::label(hwnd, IDC_PREVIEW_LABEL, loc::t(L"options.preview_label"), 342, 102, 608, 18, g.smallBold, SS_NOPREFIX);
        createEdit(hwnd, IDC_SUMMARY_EDIT, 0, 342, 122, 608, 142, g.body);

        ui::label(hwnd, IDC_PREVIEW_TEXT_LABEL, loc::t(L"options.preview_text_label"), 342, 274, 608, 18, g.smallBold, SS_NOPREFIX);
        createEdit(hwnd, IDC_PREVIEW_EDIT, ES_AUTOHSCROLL | WS_HSCROLL | ES_NOHIDESEL, 342, 294, 608, 196, g.mono);

        ui::label(hwnd, IDC_PROTECTED_LABEL, loc::t(L"options.protected_label"), 342, 500, 608, 18, g.smallBold, SS_NOPREFIX);
        createMemo(hwnd, IDC_PROTECTED_EDIT, 342, 520, 608, 186, g.body);

        // Footer.
        ui::label(hwnd, IDC_FOOTER_HINT, loc::t(L"options.caution"), 18, state->footerTop + 12, 560, 72, g.smallFont, SS_NOPREFIX);
        HWND btnApply = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_apply")).c_str(),
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_BTN_APPLY,
                                    600, footerBtnY(state->footerTop), 130, 36, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_preview")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_PREVIEW,
                    740, footerBtnY(state->footerTop), 126, 36, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDCANCEL,
                    876, footerBtnY(state->footerTop), 90, 36, g.btn);

        // Giá trị ban đầu.
        SendMessageW(GetDlgItem(hwnd, IDC_RAD_DOC), BM_SETCHECK, d.initialSelection ? BST_UNCHECKED : BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_RAD_SEL), BM_SETCHECK, d.initialSelection ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_TEXT), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_LAYOUT), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_TRACK), BM_SETCHECK, d.initialTrackChanges ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_SKIP_YELLOW), BM_SETCHECK, d.initialSkipYellow ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_SKIP_BOOKMARK), BM_SETCHECK, d.initialSkipBookmark ? BST_CHECKED : BST_UNCHECKED, 0);
        updateStandardInfo(hwnd, state);
        setEditText(hwnd, IDC_SUMMARY_EDIT, loc::t(L"options.preview_placeholder"));
        setEditText(hwnd, IDC_PREVIEW_EDIT, L"");
        setEditText(hwnd, IDC_PROTECTED_EDIT, d.initialProtectedText);

        SetFocus(btnApply);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        HWND control = (HWND)lParam;
        int id = GetDlgCtrlID(control);
        DialogGfx& g = state->gfx;
        switch (id)
        {
        case IDC_HEADER_TITLE:
            SetTextColor(hdc, ui::HeaderText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)g.brHeader;
        case IDC_HEADER_SUBTITLE:
            SetTextColor(hdc, ui::HeaderSubText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)g.brHeader;
        case IDC_FOOTER_HINT:
            SetTextColor(hdc, ui::Amber); SetBkColor(hdc, ui::FooterBg); return (LRESULT)g.brFooter;
        case IDC_STD_LABEL:
        case IDC_SCOPE_LABEL:
        case IDC_WHAT_LABEL:
        case IDC_TRACK_HINT:
        case IDC_SKIP_LABEL:
        case IDC_INFO_LABEL:
        case IDC_PREVIEW_LABEL:
        case IDC_PREVIEW_TEXT_LABEL:
        case IDC_PROTECTED_LABEL:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_RAD_DOC:
        case IDC_RAD_SEL:
        case IDC_CHK_TEXT:
        case IDC_CHK_LAYOUT:
        case IDC_CHK_TRACK:
        case IDC_CHK_SKIP_YELLOW:
        case IDC_CHK_SKIP_BOOKMARK:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_PANEL_LEFT:
        case IDC_PANEL_RIGHT:
            SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_INFO_EDIT:
        case IDC_SUMMARY_EDIT:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::PanelBg); return (LRESULT)g.brPanel;
        case IDC_PREVIEW_EDIT:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        default:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        }
    }
    case WM_CTLCOLOREDIT:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        HWND control = (HWND)lParam;
        if (GetDlgCtrlID(control) == IDC_PROTECTED_EDIT)
        {
            SetTextColor(hdc, ui::Ink);
            SetBkColor(hdc, ui::White);
            return (LRESULT)state->gfx.brWhite;
        }
        break;
    }
    case WM_CTLCOLORBTN:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::FooterBg);
        return (LRESULT)state->gfx.brFooter;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        if (!state) break;
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        ui::fillRectColor(hdc, rc, ui::Cream);
        RECT header = { 0, 0, rc.right, ui::sy(76) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT footer = { 0, ui::sy(state->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(state->footerTop), rc.right, ui::sy(state->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (state->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(16), state->gfx.logo, ui::sx(44), ui::sy(44), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!state) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_CBO_STD && code == CBN_SELCHANGE)
        {
            invalidatePreview(hwnd);
            updateStandardInfo(hwnd, state);
            return TRUE;
        }
        if ((id == IDC_RAD_DOC || id == IDC_RAD_SEL || id == IDC_CHK_TEXT || id == IDC_CHK_LAYOUT || id == IDC_CHK_TRACK ||
             id == IDC_CHK_SKIP_YELLOW || id == IDC_CHK_SKIP_BOOKMARK) && code == BN_CLICKED)
        {
            invalidatePreview(hwnd);
            return TRUE;
        }
        if (id == IDC_PROTECTED_EDIT && code == EN_CHANGE)
        {
            invalidatePreview(hwnd);
            return TRUE;
        }
        if (id == IDC_BTN_PREVIEW && code == BN_CLICKED) { runPreview(hwnd, state); return TRUE; }
        if (id == IDC_BTN_APPLY && code == BN_CLICKED) { requestApply(hwnd, state); return TRUE; }
        if (id == IDCANCEL)
        {
            collectPreferences(hwnd, state->data);
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        if (state) collectPreferences(hwnd, state->data);
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

void showResultDialog(HINSTANCE hInst, HWND owner, const ResultDialogData& data)
{
    ResultState state;
    state.hInst = hInst;
    ResultInit init;
    init.state = &state;
    init.data = &data;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_RESULT), owner, ResultDlgProc, (LPARAM)&init);
    state.gfx.destroy();
}

bool showOptionsDialog(HINSTANCE hInst, HWND owner, OptionsDialogData& data)
{
    OptionsState state;
    state.hInst = hInst;
    state.data = &data;
    data.skipYellow = data.initialSkipYellow;
    data.skipBookmark = data.initialSkipBookmark;
    data.protectedText = data.initialProtectedText;
    OptionsInit init;
    init.state = &state;
    init.data = &data;
    INT_PTR result = DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_OPTIONS), owner, OptionsDlgProc, (LPARAM)&init);
    state.gfx.destroy();
    return result == IDOK && data.applyRequested;
}
