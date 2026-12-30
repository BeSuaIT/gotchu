#include "dialogs.h"
#include "resource.h"
#include "localization.h"
#include "app_error.h"
#include "dispatch.h"
#include "log.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#define _RICHEDIT_VER 0x0210
#include <richedit.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cwchar>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "comdlg32.lib")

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
        title = ui::createFont(titlePt, true, false, false, L"Segoe UI");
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
    HWND lang = GetDlgItem(dlg, IDC_OPT_LANG_COMBO);
    if (lang)
        data->selectedLanguage = (int)SendMessageW(lang, CB_GETCURSEL, 0, 0) == 1 ? L"en" : L"vi";
}

void setEditText(HWND dlg, int id, const std::wstring& text)
{
    HWND edit = GetDlgItem(dlg, id);
    if (!edit) return;
    bool wasVisible = (GetWindowLongPtrW(edit, GWL_STYLE) & WS_VISIBLE) != 0;
    SendMessageW(edit, WM_SETREDRAW, FALSE, 0);
    SetWindowTextW(edit, text.c_str());
    SendMessageW(edit, EM_SETSEL, 0, 0);
    SendMessageW(edit, EM_SCROLLCARET, 0, 0);
    SendMessageW(edit, WM_SETREDRAW, TRUE, 0);
    // WM_SETREDRAW TRUE có thể bật lại WS_VISIBLE cho EDIT đang ẩn — giữ nguyên trạng thái ẩn.
    if (!wasVisible) ShowWindow(edit, SW_HIDE);
    InvalidateRect(edit, nullptr, TRUE);
}

// ======================================================================
// Colored preview (RichEdit) + change classification
// ======================================================================

struct StyledRange
{
    int start = 0; // vị trí trong richText (ký tự, '\r' = xuống dòng)
    int len = 0;
    int kind = 0;  // 1 = thêm (xanh), 2 = bỏ (đỏ + gạch ngang)
};

std::wstring g_richClass;

bool ensureRichEditClass()
{
    if (!g_richClass.empty()) return true;
    if (LoadLibraryW(L"Msftedit.dll")) { g_richClass = L"RICHEDIT50W"; return true; }
    if (LoadLibraryW(L"Riched20.dll")) { g_richClass = L"RichEdit20W"; return true; }
    return false;
}

HWND createPreviewControl(HWND dlg, int id, int x, int y, int w, int h, HFONT font, bool& rich)
{
    if (ensureRichEditClass())
    {
        DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | ES_NOHIDESEL;
        HWND ctrl = ui::control(dlg, g_richClass.c_str(), L"", style, WS_EX_CLIENTEDGE, id, x, y, w, h, font);
        if (ctrl)
        {
            rich = true;
            SendMessageW(ctrl, EM_SETBKGNDCOLOR, 0, (LPARAM)RGB(255, 255, 255));
            SendMessageW(ctrl, EM_SETEVENTMASK, 0, 0);
            SendMessageW(ctrl, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(4, 4));
            return ctrl;
        }
    }
    rich = false;
    return createEdit(dlg, id, ES_AUTOHSCROLL | WS_HSCROLL | ES_NOHIDESEL, x, y, w, h, font);
}

void setPreviewContent(HWND ctrl, bool rich, const std::wstring& richText,
                       const std::vector<StyledRange>& ranges, const std::wstring& fallbackText)
{
    if (!ctrl) return;
    bool wasVisible = (GetWindowLongPtrW(ctrl, GWL_STYLE) & WS_VISIBLE) != 0;
    SendMessageW(ctrl, WM_SETREDRAW, FALSE, 0);
    if (!rich)
    {
        std::wstring text;
        text.reserve(fallbackText.size() + fallbackText.size() / 16 + 16);
        for (wchar_t c : fallbackText)
        {
            if (c == L'\r') continue;
            if (c == L'\n') text += L"\r\n";
            else text.push_back(c);
        }
        SetWindowTextW(ctrl, text.c_str());
        SendMessageW(ctrl, EM_SETSEL, 0, 0);
        SendMessageW(ctrl, EM_SCROLLCARET, 0, 0);
        SendMessageW(ctrl, WM_SETREDRAW, TRUE, 0);
        if (!wasVisible) ShowWindow(ctrl, SW_HIDE);
        InvalidateRect(ctrl, nullptr, TRUE);
        return;
    }

    SetWindowTextW(ctrl, richText.c_str());
    CHARRANGE all = { 0, -1 };
    SendMessageW(ctrl, EM_EXSETSEL, 0, (LPARAM)&all);
    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR | CFM_BOLD | CFM_ITALIC | CFM_STRIKEOUT | CFM_CHARSET;
    cf.dwEffects = 0;
    cf.yHeight = 190; // 9.5 pt
    cf.crTextColor = ui::Ink;
    cf.bCharSet = DEFAULT_CHARSET;
    wcscpy_s(cf.szFaceName, L"Consolas");
    SendMessageW(ctrl, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

    for (const StyledRange& range : ranges)
    {
        if (range.len <= 0) continue;
        CHARRANGE cr = { range.start, range.start + range.len };
        SendMessageW(ctrl, EM_EXSETSEL, 0, (LPARAM)&cr);
        CHARFORMAT2W sf;
        ZeroMemory(&sf, sizeof(sf));
        sf.cbSize = sizeof(sf);
        sf.dwMask = CFM_COLOR | CFM_BOLD | CFM_STRIKEOUT;
        if (range.kind == 2)
        {
            sf.dwEffects = CFE_STRIKEOUT;
            sf.crTextColor = RGB(185, 28, 28); // đỏ
        }
        else
        {
            sf.dwEffects = CFE_BOLD;
            sf.crTextColor = RGB(21, 128, 61); // xanh
        }
        SendMessageW(ctrl, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&sf);
    }
    CHARRANGE top = { 0, 0 };
    SendMessageW(ctrl, EM_EXSETSEL, 0, (LPARAM)&top);
    SendMessageW(ctrl, EM_SCROLLCARET, 0, 0);
    SendMessageW(ctrl, WM_SETREDRAW, TRUE, 0);
    if (!wasVisible) ShowWindow(ctrl, SW_HIDE);
    InvalidateRect(ctrl, nullptr, TRUE);
}

bool isDashVariantChar(wchar_t c)
{
    return (c >= 0x2010 && c <= 0x2015) || c == 0x2212 || c == 0xFE58 || c == 0xFE63 || c == 0xFF0D;
}

bool isAnyQuoteChar(wchar_t c)
{
    return c == L'"' || c == L'\'' || c == 0x2018 || c == 0x2019 || c == 0x201C || c == 0x201D;
}

bool isAllSpaceOrTab(const std::wstring& s)
{
    for (wchar_t c : s)
    {
        if (c != L' ' && c != L'\t') return false;
    }
    return true;
}

bool containsOldToneCluster(const std::wstring& s)
{
    static const wchar_t* kA = L"àáảãạÀÁẢÃẠ";
    static const wchar_t* kE = L"èéẻẽẹÈÉẺẼẸ";
    static const wchar_t* kY = L"ỳýỷỹỵỲÝỶỸỴ";
    for (size_t i = 0; i + 1 < s.size(); i++)
    {
        wchar_t a = s[i], b = s[i + 1];
        if ((a == L'o' || a == L'O') && (wcschr(kA, b) || wcschr(kE, b))) return true;
        if ((a == L'u' || a == L'U') && wcschr(kY, b) &&
            !(i > 0 && (s[i - 1] == L'q' || s[i - 1] == L'Q'))) return true;
    }
    return false;
}

bool containsNewToneCluster(const std::wstring& s)
{
    static const wchar_t* kO = L"òóỏõọÒÓỎÕỌ";
    static const wchar_t* kU = L"ùúủũụÙÚỦŨỤ";
    for (size_t i = 0; i + 1 < s.size(); i++)
    {
        wchar_t a = s[i], b = s[i + 1];
        if (wcschr(kO, a) && (b == L'a' || b == L'A' || b == L'e' || b == L'E')) return true;
        if (wcschr(kU, a) && (b == L'y' || b == L'Y') &&
            !(i > 0 && (s[i - 1] == L'q' || s[i - 1] == L'Q'))) return true;
    }
    return false;
}

bool looksLikeDatePadding(const std::wstring& oldText, const std::wstring& newText)
{
    std::wstring o = trim(oldText);
    std::wstring nw = trim(newText);
    if (o.size() == 1 && isAsciiDigit(o[0]) && nw.size() == 2 && nw[0] == L'0' && nw[1] == o[0]) return true;
    std::wstring oldLower = toLower(oldText);
    std::wstring newLower = toLower(newText);
    const wchar_t* cues[] = { L"ngày", L"tháng", L"năm" };
    for (const wchar_t* cue : cues)
    {
        if (oldLower.find(cue) != std::wstring::npos || newLower.find(cue) != std::wstring::npos) return true;
    }
    return false;
}

// Gắn nhãn quy tắc cho một hunk thay đổi (theo ký tự cũ → mới). Có thể gồm nhiều quy tắc.
std::wstring classifyHunkRules(const std::wstring& oldText, const std::wstring& newText, StandardId standard)
{
    bool hasDash = false, hasAmp = false, hasComma = false, hasQuote = false;
    bool oldRangeSep = false;
    for (wchar_t c : oldText)
    {
        if (isDashVariantChar(c)) hasDash = true;
        if (c == L'&') hasAmp = true;
        if (c == L',') hasComma = true;
        if (isAnyQuoteChar(c)) hasQuote = true;
        if (c == L'-' || c == 0x2013) oldRangeSep = true;
    }
    for (wchar_t c : newText)
    {
        if (isAnyQuoteChar(c)) hasQuote = true;
    }
    bool newHasVa = newText.find(L"và") != std::wstring::npos || newText.find(L"Và") != std::wstring::npos;
    bool newHasSingleCurly = newText.find(0x2018) != std::wstring::npos || newText.find(0x2019) != std::wstring::npos;
    bool newHasEnDash = newText.find(0x2013) != std::wstring::npos;

    std::vector<std::wstring> keys;
    if (hasDash && newText.find(L'-') != std::wstring::npos) keys.push_back(L"rule.v01");
    if (hasQuote) keys.push_back(newHasSingleCurly ? L"rule.v05" : L"rule.v02");
    if (hasAmp && newHasVa) keys.push_back(L"rule.v03");
    // V04: bỏ phẩy trước "và" — hunk có thể là ", " → " " hoặc phẩy bị xóa riêng (new rỗng).
    if (hasComma && (newHasVa || newText.empty() || newText.find(L',') == std::wstring::npos)) keys.push_back(L"rule.v04");
    // APA: đổi dấu nối giữa hai số thành en dash — hunk thường chỉ là '-' → '–'.
    if (standard == StandardId::Apa && oldRangeSep && newHasEnDash) keys.push_back(L"rule.apa");

    // Quy tắc tùy chọn V06–V10 (nhãn heuristic từ cặp ký tự cũ → mới).
    // V06: hunk chỉ gồm khoảng trắng/tab (xoá space, gộp nhiều space thành một, cắt cuối đoạn).
    if (isAllSpaceOrTab(oldText) && isAllSpaceOrTab(newText) && oldText != newText &&
        !looksLikeDatePadding(oldText, newText) && !(oldText.find(L"...") != std::wstring::npos))
        keys.push_back(L"rule.v06");
    // V07: ba dấu chấm → dấu ba chấm đơn.
    if (oldText.find(L"...") != std::wstring::npos && newText.find(0x2026) != std::wstring::npos)
        keys.push_back(L"rule.v07");
    // V08: ký hiệu gạch đầu dòng (•, ▪, +) → "-".
    {
        std::wstring o = trimLeft(oldText);
        std::wstring nw = trimLeft(newText);
        if (!o.empty() && !nw.empty() && nw[0] == L'-' &&
            (o[0] == 0x2022 || o[0] == 0x25AA ||
             (o[0] == L'+' && (o.size() == 1 || o[1] == L' ' || o[1] == L'\t' || isLetter(o[1])))))
            keys.push_back(L"rule.v08");
    }
    // V09: đổi kiểu đặt dấu thanh (kiểu cũ ↔ kiểu mới).
    if ((containsOldToneCluster(oldText) && containsNewToneCluster(newText)) ||
        (containsNewToneCluster(oldText) && containsOldToneCluster(newText)))
        keys.push_back(L"rule.v09");
    // V10: đệm 0 cho ngày/tháng ("5" → "05") hoặc hunk chứa ngày/tháng/năm.
    if (looksLikeDatePadding(oldText, newText)) keys.push_back(L"rule.v10");
    if (keys.empty()) return loc::t(L"rule.other");
    std::wstring out;
    for (size_t i = 0; i < keys.size(); i++)
    {
        if (i > 0) out += L" + ";
        out += loc::t(keys[i].c_str());
    }
    return out;
}

// Ký hiệu ẩn (footnote/endnote ref, neo hình) do word_adapter chèn để giữ toạ độ 1:1 với Word:
// chỉ dùng cho tính toán/diff, khi hiển thị (preview/details/báo cáo) thì bỏ đi.
const wchar_t kHiddenMarkerChar = 0xFFFC;

std::wstring stripHiddenMarkers(const std::wstring& s)
{
    if (s.find(kHiddenMarkerChar) == std::wstring::npos) return s;
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) if (c != kHiddenMarkerChar) out.push_back(c);
    return out;
}

// Trong Chi tiết thay đổi: chuỗi chỉ gồm space/tab được hiển thị trực quan
// (space → '·', tab → '→') để người dùng thấy rõ khoảng trắng bị bỏ/thêm.
std::wstring visualizeWhitespace(const std::wstring& s)
{
    if (s.empty()) return s;
    bool allWs = true;
    for (wchar_t c : s)
    {
        if (c != L' ' && c != L'\t') { allWs = false; break; }
    }
    if (!allWs) return s;
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) out.push_back(c == L'\t' ? 0x2192 : 0x00B7);
    return out;
}

// Diff theo token (từ/số, cụm khoảng trắng, dấu câu) cho danh sách "Chi tiết thay đổi":
// dễ đọc hơn diff ký tự khi một chỗ đổi nhiều thứ liền nhau (ví dụ "hoà" → "hòa", "5" → "05").
struct DetailToken
{
    int start = 0;
    int end = 0;
};

struct DetailHunkRange
{
    int oldStart = 0, oldEnd = 0, newStart = 0, newEnd = 0;
};

struct DetailChange
{
    std::wstring before;
    std::wstring after;
};

bool detailIsSpaceOrTab(wchar_t c) { return c == L' ' || c == L'\t'; }

std::vector<DetailToken> tokenizeForDetails(const std::wstring& s)
{
    std::vector<DetailToken> tokens;
    size_t p = 0, len = s.size();
    while (p < len)
    {
        wchar_t c = s[p];
        size_t q = p + 1;
        if (detailIsSpaceOrTab(c))
        {
            while (q < len && detailIsSpaceOrTab(s[q])) q++;
        }
        else if (isWordChar(c))
        {
            while (q < len && isWordChar(s[q])) q++;
        }
        DetailToken t;
        t.start = (int)p;
        t.end = (int)q;
        tokens.push_back(t);
        p = q;
    }
    return tokens;
}

std::vector<DetailChange> detailHunks(const std::wstring& oldText, const std::wstring& newText)
{
    std::vector<DetailChange> result;
    if (oldText == newText) return result;
    auto fallback = [&oldText, &newText]() {
        std::vector<DetailChange> list;
        for (const Hunk& h : hunkDiff(oldText, newText))
        {
            DetailChange c;
            c.before = oldText.substr((size_t)h.start, (size_t)(h.end - h.start));
            c.after = h.text;
            list.push_back(c);
        }
        return list;
    };

    std::vector<DetailToken> a = tokenizeForDetails(oldText);
    std::vector<DetailToken> b = tokenizeForDetails(newText);
    size_t n = a.size(), m = b.size();
    if (n == 0 || m == 0 || n > 1500 || m > 1500 || n * m > 1200000) return fallback();

    auto sameToken = [&oldText, &newText, &a, &b](size_t i, size_t j) {
        return oldText.compare((size_t)a[i].start, (size_t)(a[i].end - a[i].start), newText,
                               (size_t)b[j].start, (size_t)(b[j].end - b[j].start)) == 0;
    };

    // LCS DP (số token vừa phải); ưu tiên xoá trước khi hoà giải để hunk ổn định.
    const size_t cols = m + 1;
    std::vector<int> dp((n + 1) * cols, 0);
    auto at = [&dp, cols](size_t i, size_t j) -> int& { return dp[i * cols + j]; };
    for (size_t i = n; i-- > 0;)
    {
        for (size_t j = m; j-- > 0;)
        {
            if (sameToken(i, j)) at(i, j) = at(i + 1, j + 1) + 1;
            else at(i, j) = at(i + 1, j) >= at(i, j + 1) ? at(i + 1, j) : at(i, j + 1);
        }
    }

    std::vector<DetailHunkRange> raw;
    size_t i = 0, j = 0;
    int oldPos = 0, newPos = 0;
    bool inHunk = false;
    DetailHunkRange cur;
    auto flush = [&raw, &inHunk, &cur]() {
        if (inHunk) { raw.push_back(cur); inHunk = false; }
    };
    while (i < n || j < m)
    {
        bool eq = (i < n && j < m) && sameToken(i, j);
        if (eq)
        {
            flush();
            oldPos = a[i].end;
            newPos = b[j].end;
            i++;
            j++;
            continue;
        }
        // Khi hoà giải (bằng nhau) ưu tiên chèn token mới trước để giữ nguyên cụm từ khớp nhau
        // (ví dụ "nói" vẫn khớp dù có khoảng trắng bị bỏ ở trước).
        bool del = (j >= m) || (i < n && at(i + 1, j) > at(i, j + 1));
        if (!inHunk)
        {
            cur.oldStart = oldPos; cur.oldEnd = oldPos;
            cur.newStart = newPos; cur.newEnd = newPos;
            inHunk = true;
        }
        if (del)
        {
            cur.oldEnd = a[i].end;
            oldPos = a[i].end;
            i++;
        }
        else
        {
            cur.newEnd = b[j].end;
            newPos = b[j].end;
            j++;
        }
    }
    flush();

    // Gộp hai hunk liền kề chỉ cách nhau 1–2 khoảng trắng (ví dụ `" ...  ` → `”… `) cho dễ đọc.
    std::vector<DetailHunkRange> merged;
    for (const DetailHunkRange& h : raw)
    {
        if (!merged.empty())
        {
            DetailHunkRange& prev = merged.back();
            if (h.oldStart >= prev.oldEnd && h.newStart >= prev.newEnd)
            {
                std::wstring gapOld = oldText.substr((size_t)prev.oldEnd, (size_t)(h.oldStart - prev.oldEnd));
                std::wstring gapNew = newText.substr((size_t)prev.newEnd, (size_t)(h.newStart - prev.newEnd));
                bool wsGap = gapOld == gapNew && !gapOld.empty() && gapOld.size() <= 2;
                if (wsGap) for (wchar_t c : gapOld) if (!detailIsSpaceOrTab(c)) { wsGap = false; break; }
                if (wsGap)
                {
                    prev.oldEnd = h.oldEnd;
                    prev.newEnd = h.newEnd;
                    continue;
                }
            }
        }
        merged.push_back(h);
    }
    for (const DetailHunkRange& r : merged)
    {
        DetailChange c;
        if (r.oldEnd > r.oldStart) c.before = oldText.substr((size_t)r.oldStart, (size_t)(r.oldEnd - r.oldStart));
        if (r.newEnd > r.newStart) c.after = newText.substr((size_t)r.newStart, (size_t)(r.newEnd - r.newStart));
        result.push_back(c);
    }
    if (result.empty()) return fallback();
    return result;
}

void showError(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
}

void showInfo(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
}

std::wstring originLabel(const wd::ParagraphSnapshot& p)
{
    std::wstring idx = std::to_wstring(p.originIndex);
    switch (p.origin)
    {
    case wd::ParagraphOrigin::Footnote: return loc::f(L"origin.footnote", { idx });
    case wd::ParagraphOrigin::Endnote: return loc::f(L"origin.endnote", { idx });
    case wd::ParagraphOrigin::TextBox: return loc::f(L"origin.textbox", { idx });
    case wd::ParagraphOrigin::Header:
        return loc::f(p.originSlot == 2 ? L"origin.header.first" : (p.originSlot == 3 ? L"origin.header.even" : L"origin.header"),
                      { idx });
    case wd::ParagraphOrigin::Footer:
        return loc::f(p.originSlot == 2 ? L"origin.footer.first" : (p.originSlot == 3 ? L"origin.footer.even" : L"origin.footer"),
                      { idx });
    default:
        return idx;
    }
}

// ======================================================================
// Custom layout helpers (thể thức riêng)
// ======================================================================

// Số thập phân hiển thị theo ngôn ngữ (vi: dấu phẩy, en: dấu chấm), bỏ số 0 thừa.
std::wstring formatNum(double value, int decimals = 2)
{
    wchar_t buf[64];
    swprintf_s(buf, L"%.*f", decimals, value);
    std::wstring s = buf;
    if (s.find(L'.') != std::wstring::npos)
    {
        while (!s.empty() && s.back() == L'0') s.pop_back();
        if (!s.empty() && s.back() == L'.') s.pop_back();
    }
    if (s == L"-0") s = L"0";
    if (!loc::isEn())
    {
        for (size_t i = 0; i < s.size(); i++) if (s[i] == L'.') s[i] = L',';
    }
    return s;
}

// Giá trị hiển thị trong ô nhập (luôn dùng dấu chấm, bỏ số 0 thừa; người dùng vẫn nhập được dấu phẩy).
std::wstring formatEditNum(float value)
{
    wchar_t buf[64];
    swprintf_s(buf, L"%.3f", (double)value);
    std::wstring s = buf;
    if (s.find(L'.') != std::wstring::npos)
    {
        while (!s.empty() && s.back() == L'0') s.pop_back();
        if (!s.empty() && s.back() == L'.') s.pop_back();
    }
    if (s == L"-0") s = L"0";
    return s;
}

bool parseCustomNum(const std::wstring& raw, double& out)
{
    std::wstring s = trim(raw);
    for (size_t i = 0; i < s.size(); i++) if (s[i] == L',') s[i] = L'.';
    if (s.empty()) return false;
    wchar_t* end = nullptr;
    double d = wcstod(s.c_str(), &end);
    if (end == s.c_str()) return false;
    while (*end && isWhiteSpace(*end)) end++;
    if (*end != 0) return false;
    out = d;
    return true;
}

const wchar_t* pageNumberPlaceUiKey(PageNumberPlace place)
{
    switch (place)
    {
    case PageNumberPlace::HeaderLeft: return L"options.custom.pagenum.header_left";
    case PageNumberPlace::HeaderCenter: return L"options.custom.pagenum.header_center";
    case PageNumberPlace::HeaderRight: return L"options.custom.pagenum.header_right";
    case PageNumberPlace::FooterLeft: return L"options.custom.pagenum.footer_left";
    case PageNumberPlace::FooterCenter: return L"options.custom.pagenum.footer_center";
    case PageNumberPlace::FooterRight: return L"options.custom.pagenum.footer_right";
    default: return L"options.custom.pagenum.none";
    }
}

const wchar_t* customAlignUiKey(PlanAlign align)
{
    switch (align)
    {
    case PlanAlign::Left: return L"options.custom.align.left";
    case PlanAlign::Center: return L"options.custom.align.center";
    case PlanAlign::Right: return L"options.custom.align.right";
    default: return L"options.custom.align.justify";
    }
}

std::wstring customLayoutSummaryText(const CustomLayout& c)
{
    std::wstring out;
    auto add = [&out](const std::wstring& s) {
        if (!out.empty()) out += L", ";
        out += s;
    };
    add(loc::f(L"custom.summary.page", { formatNum(c.pageWidthCm), formatNum(c.pageHeightCm) }));
    add(loc::f(L"custom.summary.margins", { formatNum(c.marginTopCm), formatNum(c.marginBottomCm),
                                            formatNum(c.marginLeftCm), formatNum(c.marginRightCm) }));
    add(loc::f(L"custom.summary.font", { c.fontName, formatNum(c.fontSize) }));
    add(loc::f(L"custom.summary.line", { formatNum(c.lineSpacing) }));
    add(loc::f(L"custom.summary.indent", { formatNum(c.firstLineIndentCm) }));
    add(loc::f(L"custom.summary.align", { loc::t(customAlignUiKey(c.align)) }));
    add(loc::f(L"custom.summary.spacing", { formatNum(c.spaceBeforePt), formatNum(c.spaceAfterPt) }));
    if (c.pageNumber == PageNumberPlace::None)
    {
        add(loc::t(L"custom.summary.no_page_number"));
    }
    else
    {
        add(loc::f(L"custom.summary.page_number", { loc::t(pageNumberPlaceUiKey(c.pageNumber)) }));
        if (c.hideFirstPage) add(loc::t(L"custom.summary.hide_first"));
    }
    return out;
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
        appendCount(s.counts.spaces, L"spaces");
        appendCount(s.counts.ellipsis, L"ellipsis");
        appendCount(s.counts.bullet, L"bullet");
        appendCount(s.counts.tone, L"tone");
        appendCount(s.counts.date, L"date");
        if (s.counts.total() == 0)
            line(loc::t(L"result.no_text_changes"));
        else
            line(loc::f(L"result.replaced", { std::to_wstring(s.replacements), std::to_wstring(s.changedParagraphs), std::to_wstring(s.processedParagraphs) }));
    }
    line(L"");

    if (s.footnoteParagraphs > 0 || s.endnoteParagraphs > 0 || s.textBoxParagraphs > 0 ||
        s.headerFooterParagraphs > 0 || s.extraSkippedParagraphs > 0)
    {
        line(loc::t(L"result.section_extras"));
        auto appendExtra = [&line](int value, const wchar_t* key) {
            if (value > 0) line(L"  • " + loc::f(key, { std::to_wstring(value) }));
        };
        appendExtra(s.footnoteParagraphs, L"extras.part.footnote");
        appendExtra(s.endnoteParagraphs, L"extras.part.endnote");
        appendExtra(s.textBoxParagraphs, L"extras.part.textbox");
        appendExtra(s.headerFooterParagraphs, L"extras.part.headerfooter");
        appendExtra(s.extraSkippedParagraphs, L"extras.part.skipped");
        line(L"");
    }

    if (s.layoutApplied && s.hasLayoutStandard)
    {
        line(loc::f(L"result.section_layout", { loc::standard(s.layoutStandard) }));
        for (const auto& pair : s.layoutCounts)
        {
            if (pair.second > 0) line(L"  • " + loc::styleKind(pair.first) + L" ×" + std::to_wstring(pair.second));
        }
        if (s.layoutStandard == StandardId::Custom)
            line(loc::f(L"result.custom_layout", { customLayoutSummaryText(s.customLayout) }));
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
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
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

struct PreviewResult
{
    std::wstring summary;
    std::wstring richText;   // RichEdit: '\r' xuống dòng
    std::wstring finalText;  // văn bản sau Gọt (dùng cho fallback / báo cáo)
    std::wstring detailsText;
    std::wstring reportText;
    std::vector<StyledRange> ranges;
};

struct OptionsState
{
    HINSTANCE hInst = nullptr;
    OptionsDialogData* data = nullptr;
    DialogGfx gfx;
    int footerTop = 0;
    HWND dlg = nullptr;
    bool updatingPreset = false;
    bool loadingCustom = false; // đang nạp giá trị thể thức riêng vào controls (bỏ qua EN_CHANGE/CBN_SELCHANGE)
    bool richPreview = false; // IDC_PREVIEW_EDIT là RichEdit (tô màu)
    bool hasPreview = false;
    PreviewResult preview;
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
    case 4: return StandardId::Custom;
    default: return (StandardId)(-1);
    }
}

bool isManualStandard(HWND dlg) { return (int)manualStandardFromCombo(dlg) >= 0; }

void invalidatePreview(HWND dlg, OptionsState* state)
{
    if (state)
    {
        state->hasPreview = false;
        state->preview = PreviewResult();
    }
    setEditText(dlg, IDC_SUMMARY_EDIT, loc::t(L"options.preview_placeholder"));
    setPreviewContent(GetDlgItem(dlg, IDC_PREVIEW_EDIT), state && state->richPreview, L"", std::vector<StyledRange>(), L"");
    setEditText(dlg, IDC_DETAILS_EDIT, loc::t(L"options.details_empty"));
    EnableWindow(GetDlgItem(dlg, IDC_BTN_COPY_REPORT), FALSE);
}

void scrollReadOnlyToTop(HWND ctrl)
{
    if (!ctrl) return;
    SendMessageW(ctrl, EM_SETSEL, 0, 0);
    SendMessageW(ctrl, EM_SCROLLCARET, 0, 0);
}

void showTabPage(HWND dlg, int tab)
{
    bool previewTab = tab == 0;
    bool detailsTab = tab == 1;
    bool protectedTab = tab == 2;
    bool rulesTab = tab == 3;
    bool customTab = tab == 4;
    ShowWindow(GetDlgItem(dlg, IDC_PREVIEW_LEGEND), previewTab ? SW_SHOW : SW_HIDE);
    HWND preview = GetDlgItem(dlg, IDC_PREVIEW_EDIT);
    ShowWindow(preview, previewTab ? SW_SHOW : SW_HIDE);
    HWND details = GetDlgItem(dlg, IDC_DETAILS_EDIT);
    ShowWindow(details, detailsTab ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(dlg, IDC_PROTECTED_LABEL), protectedTab ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(dlg, IDC_PROTECTED_EDIT), protectedTab ? SW_SHOW : SW_HIDE);
    static const int kRuleControls[] = {
        IDC_RULES_HEADING, IDC_CHK_V06, IDC_V06_DESC, IDC_CHK_V07, IDC_V07_DESC,
        IDC_CHK_V08, IDC_V08_DESC, IDC_RULES_V09_LABEL, IDC_V09_DESC, IDC_CBO_V09,
        IDC_CHK_V10, IDC_V10_DESC, IDC_RULES_NOTE
    };
    for (int id : kRuleControls) ShowWindow(GetDlgItem(dlg, id), rulesTab ? SW_SHOW : SW_HIDE);
    static const int kCustomControls[] = {
        IDC_CUSTOM_HEADING, IDC_CUSTOM_PAGE_LABEL, IDC_CUSTOM_CBO_PAGE,
        IDC_CUSTOM_WIDTH_LABEL, IDC_CUSTOM_EDIT_WIDTH, IDC_CUSTOM_HEIGHT_LABEL, IDC_CUSTOM_EDIT_HEIGHT,
        IDC_CUSTOM_MARGIN_TOP_LABEL, IDC_CUSTOM_EDIT_MARGIN_TOP, IDC_CUSTOM_MARGIN_BOTTOM_LABEL, IDC_CUSTOM_EDIT_MARGIN_BOTTOM,
        IDC_CUSTOM_MARGIN_LEFT_LABEL, IDC_CUSTOM_EDIT_MARGIN_LEFT, IDC_CUSTOM_MARGIN_RIGHT_LABEL, IDC_CUSTOM_EDIT_MARGIN_RIGHT,
        IDC_CUSTOM_HEADER_DIST_LABEL, IDC_CUSTOM_EDIT_HEADER_DIST, IDC_CUSTOM_FOOTER_DIST_LABEL, IDC_CUSTOM_EDIT_FOOTER_DIST,
        IDC_CUSTOM_FONT_LABEL, IDC_CUSTOM_CBO_FONT, IDC_CUSTOM_FONT_SIZE_LABEL, IDC_CUSTOM_EDIT_FONT_SIZE,
        IDC_CUSTOM_LINE_SPACING_LABEL, IDC_CUSTOM_EDIT_LINE_SPACING, IDC_CUSTOM_ALIGN_LABEL, IDC_CUSTOM_CBO_ALIGN,
        IDC_CUSTOM_INDENT_LABEL, IDC_CUSTOM_EDIT_INDENT, IDC_CUSTOM_SPACE_BEFORE_LABEL, IDC_CUSTOM_EDIT_SPACE_BEFORE,
        IDC_CUSTOM_SPACE_AFTER_LABEL, IDC_CUSTOM_EDIT_SPACE_AFTER, IDC_CUSTOM_PAGE_NUMBER_LABEL, IDC_CUSTOM_CBO_PAGE_NUMBER,
        IDC_CUSTOM_CHK_HIDE_FIRST, IDC_CUSTOM_NOTE
    };
    for (int id : kCustomControls) ShowWindow(GetDlgItem(dlg, id), customTab ? SW_SHOW : SW_HIDE);
    // Xóa vệt chữ cũ của trang trước: vẽ lại nền Cream vùng nội dung tab (tab control chỉ còn dải tab).
    RECT page = { ui::sx(342), ui::sy(330), ui::sx(950), ui::sy(706) };
    InvalidateRect(dlg, &page, FALSE);
    UpdateWindow(dlg);
    if (previewTab) scrollReadOnlyToTop(preview);
    if (detailsTab) scrollReadOnlyToTop(details);
}

bool copyToClipboard(HWND owner, const std::wstring& text)
{
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    bool ok = false;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
    if (mem)
    {
        wchar_t* dst = (wchar_t*)GlobalLock(mem);
        if (dst)
        {
            memcpy(dst, text.c_str(), text.size() * sizeof(wchar_t));
            dst[text.size()] = 0;
            GlobalUnlock(mem);
            if (SetClipboardData(CF_UNICODETEXT, mem)) ok = true;
        }
        if (!ok) GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

void copyReport(HWND dlg, OptionsState* state)
{
    if (!state || !state->hasPreview)
    {
        showInfo(dlg, loc::t(L"options.copy_empty"));
        return;
    }
    if (copyToClipboard(dlg, state->preview.reportText)) showInfo(dlg, loc::t(L"options.copy_done"));
    else showInfo(dlg, loc::t(L"options.copy_failed"));
}

// ---- Thể thức riêng (tab Custom layout) ----

const float kPagePresetW[4] = { 21.0f, 14.8f, 21.59f, 21.59f };
const float kPagePresetH[4] = { 29.7f, 21.0f, 27.94f, 35.56f };

int pagePresetIndex(float w, float h)
{
    for (int i = 0; i < 4; i++)
    {
        if (fabs((double)w - kPagePresetW[i]) < 0.05 && fabs((double)h - kPagePresetH[i]) < 0.05) return i;
    }
    return 4; // Tùy chỉnh
}

void setCtlText(HWND dlg, int id, const std::wstring& text)
{
    HWND h = GetDlgItem(dlg, id);
    if (h) SetWindowTextW(h, text.c_str());
}

double readNumLenient(HWND dlg, int id, double fallback, double lo, double hi)
{
    double v = 0.0;
    if (!parseCustomNum(ui::getText(dlg, id), v)) return fallback;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    return v;
}

PlanAlign readAlignCombo(HWND dlg)
{
    int sel = (int)SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_ALIGN), CB_GETCURSEL, 0, 0);
    switch (sel)
    {
    case 0: return PlanAlign::Left;
    case 1: return PlanAlign::Center;
    case 2: return PlanAlign::Right;
    default: return PlanAlign::Justify;
    }
}

PageNumberPlace readPageNumberCombo(HWND dlg)
{
    int sel = (int)SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_PAGE_NUMBER), CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel > 6) sel = 5; // FooterCenter
    return (PageNumberPlace)sel;
}

std::wstring cleanFontField(const std::wstring& raw)
{
    std::wstring s = trim(raw);
    for (size_t i = 0; i < s.size(); i++) if (s[i] < 0x20) s[i] = L' ';
    s = trim(s);
    if (s.size() > 64) s.resize(64);
    s = trimRight(s);
    return s;
}

CustomLayout readCustomLenient(HWND dlg)
{
    CustomLayout c;
    c.pageWidthCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_WIDTH, 21.0, 5.0, 60.0);
    c.pageHeightCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_HEIGHT, 29.7, 5.0, 60.0);
    c.marginTopCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_MARGIN_TOP, 2.0, 0.0, 10.0);
    c.marginBottomCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_MARGIN_BOTTOM, 2.0, 0.0, 10.0);
    c.marginLeftCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_MARGIN_LEFT, 3.0, 0.0, 10.0);
    c.marginRightCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_MARGIN_RIGHT, 1.5, 0.0, 10.0);
    c.headerDistanceCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_HEADER_DIST, 1.0, 0.0, 10.0);
    c.footerDistanceCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_FOOTER_DIST, 1.0, 0.0, 10.0);
    std::wstring font = cleanFontField(ui::getText(dlg, IDC_CUSTOM_CBO_FONT));
    c.fontName = font.empty() ? L"Times New Roman" : font;
    c.fontSize = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_FONT_SIZE, 14.0, 6.0, 72.0);
    c.lineSpacing = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_LINE_SPACING, 1.5, 0.8, 5.0);
    c.firstLineIndentCm = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_INDENT, 1.0, -5.0, 5.0);
    c.align = readAlignCombo(dlg);
    c.spaceBeforePt = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_SPACE_BEFORE, 0.0, 0.0, 100.0);
    c.spaceAfterPt = (float)readNumLenient(dlg, IDC_CUSTOM_EDIT_SPACE_AFTER, 6.0, 0.0, 100.0);
    c.pageNumber = readPageNumberCombo(dlg);
    c.hideFirstPage = isChecked(dlg, IDC_CUSTOM_CHK_HIDE_FIRST);
    return c;
}

void loadCustomIntoControls(HWND dlg, OptionsState* state, const CustomLayout& c)
{
    bool prev = state ? state->loadingCustom : false;
    if (state) state->loadingCustom = true;
    setCtlText(dlg, IDC_CUSTOM_EDIT_WIDTH, formatEditNum(c.pageWidthCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_HEIGHT, formatEditNum(c.pageHeightCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_MARGIN_TOP, formatEditNum(c.marginTopCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_MARGIN_BOTTOM, formatEditNum(c.marginBottomCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_MARGIN_LEFT, formatEditNum(c.marginLeftCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_MARGIN_RIGHT, formatEditNum(c.marginRightCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_HEADER_DIST, formatEditNum(c.headerDistanceCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_FOOTER_DIST, formatEditNum(c.footerDistanceCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_FONT_SIZE, formatEditNum(c.fontSize));
    setCtlText(dlg, IDC_CUSTOM_EDIT_LINE_SPACING, formatEditNum(c.lineSpacing));
    setCtlText(dlg, IDC_CUSTOM_EDIT_INDENT, formatEditNum(c.firstLineIndentCm));
    setCtlText(dlg, IDC_CUSTOM_EDIT_SPACE_BEFORE, formatEditNum(c.spaceBeforePt));
    setCtlText(dlg, IDC_CUSTOM_EDIT_SPACE_AFTER, formatEditNum(c.spaceAfterPt));
    SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_PAGE), CB_SETCURSEL, pagePresetIndex(c.pageWidthCm, c.pageHeightCm), 0);
    HWND fontCombo = GetDlgItem(dlg, IDC_CUSTOM_CBO_FONT);
    LRESULT found = SendMessageW(fontCombo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)c.fontName.c_str());
    if (found != CB_ERR) SendMessageW(fontCombo, CB_SETCURSEL, (WPARAM)found, 0);
    else { SendMessageW(fontCombo, CB_SETCURSEL, (WPARAM)-1, 0); SetWindowTextW(fontCombo, c.fontName.c_str()); }
    SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_ALIGN), CB_SETCURSEL, (WPARAM)(int)c.align, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_PAGE_NUMBER), CB_SETCURSEL, (WPARAM)(int)c.pageNumber, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CHK_HIDE_FIRST), BM_SETCHECK, c.hideFirstPage ? BST_CHECKED : BST_UNCHECKED, 0);
    if (state) state->loadingCustom = prev;
}

void showCustomFieldError(HWND dlg, const std::wstring& error, int badControl)
{
    showError(dlg, error);
    HWND h = badControl ? GetDlgItem(dlg, badControl) : nullptr;
    if (h)
    {
        SetFocus(h);
        wchar_t cls[32] = { 0 };
        GetClassNameW(h, cls, 32);
        if (_wcsicmp(cls, L"Edit") == 0) SendMessageW(h, EM_SETSEL, 0, -1);
    }
}

// Kiểm tra chặt giá trị các ô Thể thức riêng; trả về thông báo lỗi và control cần focus nếu sai.
bool validateCustomControls(HWND dlg, CustomLayout& out, std::wstring& error, int& badControl)
{
    error.clear();
    badControl = 0;
    CustomLayout c;
    auto range = [&](int id, const wchar_t* labelKey, double lo, double hi, float& target) -> bool {
        double v = 0.0;
        if (!parseCustomNum(ui::getText(dlg, id), v) || v < lo - 1e-9 || v > hi + 1e-9)
        {
            std::wstring loText = formatNum(lo, 2);
            std::wstring hiText = formatNum(hi, 2);
            error = loc::f(L"options.custom.err.range", { loc::t(labelKey), loText, hiText });
            badControl = id;
            return false;
        }
        target = (float)v;
        return true;
    };
    if (!range(IDC_CUSTOM_EDIT_WIDTH, L"options.custom.width", 5.0, 60.0, c.pageWidthCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_HEIGHT, L"options.custom.height", 5.0, 60.0, c.pageHeightCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_MARGIN_TOP, L"options.custom.margin_top", 0.0, 10.0, c.marginTopCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_MARGIN_BOTTOM, L"options.custom.margin_bottom", 0.0, 10.0, c.marginBottomCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_MARGIN_LEFT, L"options.custom.margin_left", 0.0, 10.0, c.marginLeftCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_MARGIN_RIGHT, L"options.custom.margin_right", 0.0, 10.0, c.marginRightCm)) return false;
    if (c.marginLeftCm + c.marginRightCm > c.pageWidthCm - 1.0f + 1e-4f ||
        c.marginTopCm + c.marginBottomCm > c.pageHeightCm - 1.0f + 1e-4f)
    {
        error = loc::t(L"options.custom.err.margins");
        badControl = IDC_CUSTOM_EDIT_MARGIN_LEFT;
        return false;
    }
    if (!range(IDC_CUSTOM_EDIT_HEADER_DIST, L"options.custom.header_distance", 0.0, 10.0, c.headerDistanceCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_FOOTER_DIST, L"options.custom.footer_distance", 0.0, 10.0, c.footerDistanceCm)) return false;
    std::wstring font = cleanFontField(ui::getText(dlg, IDC_CUSTOM_CBO_FONT));
    if (font.empty())
    {
        error = loc::t(L"options.custom.err.font");
        badControl = IDC_CUSTOM_CBO_FONT;
        return false;
    }
    c.fontName = font;
    if (!range(IDC_CUSTOM_EDIT_FONT_SIZE, L"options.custom.font_size", 6.0, 72.0, c.fontSize)) return false;
    if (!range(IDC_CUSTOM_EDIT_LINE_SPACING, L"options.custom.line_spacing", 0.8, 5.0, c.lineSpacing)) return false;
    if (!range(IDC_CUSTOM_EDIT_INDENT, L"options.custom.indent", -5.0, 5.0, c.firstLineIndentCm)) return false;
    if (!range(IDC_CUSTOM_EDIT_SPACE_BEFORE, L"options.custom.space_before", 0.0, 100.0, c.spaceBeforePt)) return false;
    if (!range(IDC_CUSTOM_EDIT_SPACE_AFTER, L"options.custom.space_after", 0.0, 100.0, c.spaceAfterPt)) return false;
    c.align = readAlignCombo(dlg);
    c.pageNumber = readPageNumberCombo(dlg);
    c.hideFirstPage = isChecked(dlg, IDC_CUSTOM_CHK_HIDE_FIRST);
    out = c;
    return true;
}

void updateStandardInfo(HWND dlg, OptionsState* state)
{
    HWND chkLayout = GetDlgItem(dlg, IDC_CHK_LAYOUT);
    StandardId manual = manualStandardFromCombo(dlg);
    if ((int)manual < 0)
    {
        // Nếu vừa chuyển từ Quy định chung (ô thể thức bị vô hiệu và bỏ chọn) sang Tự động,
        // bật lại ô thể thức để APA/NĐ 30 được áp dụng như mặc định.
        bool wasDisabled = !IsWindowEnabled(chkLayout);
        EnableWindow(chkLayout, TRUE);
        if (wasDisabled) SendMessageW(chkLayout, BM_SETCHECK, BST_CHECKED, 0);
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
    if (manual == StandardId::Custom)
    {
        text += loc::f(L"options.info.custom_note", { customLayoutSummaryText(readCustomLenient(dlg)) });
        text += L"\r\n\r\n";
    }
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

bool promptPresetName(HINSTANCE hInst, HWND owner, const std::wstring& initial, std::wstring& out);

// So khớp tên dành riêng cho giao diện (Mặc định / Tùy chỉnh / Default / Custom).
bool isReservedPresetName(const std::wstring& raw)
{
    std::wstring s = toLower(trim(raw));
    auto trimEdge = [](wchar_t c) {
        return c == L' ' || c == 0x00A0 || c == L'-' || c == 0x2013 || c == 0x2014 || c == L'(' || c == L')';
    };
    size_t a = 0, b = s.size();
    while (a < b && trimEdge(s[a])) a++;
    while (b > a && trimEdge(s[b - 1])) b--;
    std::wstring key = s.substr(a, b - a);
    return key == L"mặc định" || key == L"default" || key == L"tùy chỉnh" || key == L"custom" ||
           key == toLower(trim(loc::t(L"options.preset.default"))) ||
           key == toLower(trim(loc::t(L"options.preset.custom")));
}

std::wstring suggestPresetName(int standardChoice)
{
    switch (standardChoice)
    {
    case 1: return loc::t(L"options.preset.suggest.general");
    case 2: return loc::t(L"options.preset.suggest.admin");
    case 3: return loc::t(L"options.preset.suggest.apa");
    case 4: return loc::t(L"options.preset.suggest.custom");
    default: return loc::t(L"options.preset.suggest.auto");
    }
}

RuleOptions readRulesFromControls(HWND dlg)
{
    RuleOptions r;
    r.v06Spaces = isChecked(dlg, IDC_CHK_V06);
    r.v07Ellipsis = isChecked(dlg, IDC_CHK_V07);
    r.v08Bullets = isChecked(dlg, IDC_CHK_V08);
    r.v10Dates = isChecked(dlg, IDC_CHK_V10);
    int sel = (int)SendMessageW(GetDlgItem(dlg, IDC_CBO_V09), CB_GETCURSEL, 0, 0);
    r.v09Tone = sel == 1 ? ToneStyle::Old : (sel == 2 ? ToneStyle::New : ToneStyle::Keep);
    return r;
}

void loadRulesIntoControls(HWND dlg, const RuleOptions& rules)
{
    SendMessageW(GetDlgItem(dlg, IDC_CHK_V06), BM_SETCHECK, rules.v06Spaces ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_V07), BM_SETCHECK, rules.v07Ellipsis ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_V08), BM_SETCHECK, rules.v08Bullets ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_V10), BM_SETCHECK, rules.v10Dates ? BST_CHECKED : BST_UNCHECKED, 0);
    int sel = rules.v09Tone == ToneStyle::Old ? 1 : (rules.v09Tone == ToneStyle::New ? 2 : 0);
    SendMessageW(GetDlgItem(dlg, IDC_CBO_V09), CB_SETCURSEL, sel, 0);
}

Profile readProfileFromControls(HWND dlg)
{
    Profile p;
    int sel = (int)SendMessageW(GetDlgItem(dlg, IDC_CBO_STD), CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel > 4) sel = 0;
    p.standard = (StandardChoice)sel;
    p.useSelection = isChecked(dlg, IDC_RAD_SEL);
    p.fixText = isChecked(dlg, IDC_CHK_TEXT);
    // Với Quy định chung, thể thức không được áp dụng nên bỏ qua trạng thái ô (đang bị vô hiệu).
    p.applyLayout = (p.standard == StandardChoice::General) ? true : isChecked(dlg, IDC_CHK_LAYOUT);
    p.skipYellow = isChecked(dlg, IDC_CHK_SKIP_YELLOW);
    p.skipBookmark = isChecked(dlg, IDC_CHK_SKIP_BOOKMARK);
    p.fixHeadersFooters = isChecked(dlg, IDC_CHK_HEADERS_FOOTERS);
    p.addPageNumberWhenHeaderNotEmpty = isChecked(dlg, IDC_CHK_ADD_PAGE_NUMBER);
    p.rules = readRulesFromControls(dlg);
    p.custom = readCustomLenient(dlg);
    return p;
}

void loadProfileIntoControls(HWND dlg, OptionsState* state, const Profile& profile)
{
    bool prev = state->updatingPreset;
    state->updatingPreset = true;
    int sel = (int)profile.standard;
    if (sel < 0 || sel > 4) sel = 0;
    SendMessageW(GetDlgItem(dlg, IDC_CBO_STD), CB_SETCURSEL, sel, 0);
    SendMessageW(GetDlgItem(dlg, IDC_RAD_DOC), BM_SETCHECK, profile.useSelection ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_RAD_SEL), BM_SETCHECK, profile.useSelection ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_TEXT), BM_SETCHECK, profile.fixText ? BST_CHECKED : BST_UNCHECKED, 0);
    bool layoutChecked = profile.standard != StandardChoice::General && profile.applyLayout;
    SendMessageW(GetDlgItem(dlg, IDC_CHK_LAYOUT), BM_SETCHECK, layoutChecked ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_SKIP_YELLOW), BM_SETCHECK, profile.skipYellow ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_SKIP_BOOKMARK), BM_SETCHECK, profile.skipBookmark ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_HEADERS_FOOTERS), BM_SETCHECK, profile.fixHeadersFooters ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(dlg, IDC_CHK_ADD_PAGE_NUMBER), BM_SETCHECK, profile.addPageNumberWhenHeaderNotEmpty ? BST_CHECKED : BST_UNCHECKED, 0);
    loadRulesIntoControls(dlg, profile.rules);
    loadCustomIntoControls(dlg, state, profile.custom);
    // Cập nhật bảng thông tin sau khi đã nạp cả controls Thể thức riêng (để tóm tắt đúng preset vừa chọn).
    updateStandardInfo(dlg, state);
    state->updatingPreset = prev;
}

void syncPresetCombo(HWND dlg, OptionsState* state)
{
    if (state->updatingPreset || !state->data) return;
    Profile current = readProfileFromControls(dlg);
    int index = 0; // Tùy chỉnh
    if (current == state->data->presetStore.defaultProfile)
    {
        index = 1;
    }
    else
    {
        const auto& list = state->data->presetStore.presets;
        for (size_t i = 0; i < list.size(); i++)
        {
            if (list[i].profile == current) { index = 2 + (int)i; break; }
        }
    }
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, index, 0);
}

void onCustomEdited(HWND dlg, OptionsState* state)
{
    if (!state || state->loadingCustom) return;
    // Sửa bất kỳ mục nào trong Thể thức riêng → chuyển chuẩn sang Thể thức riêng (index 4).
    SendMessageW(GetDlgItem(dlg, IDC_CBO_STD), CB_SETCURSEL, 4, 0);
    updateStandardInfo(dlg, state);
    invalidatePreview(dlg, state);
    syncPresetCombo(dlg, state);
}

void syncPagePresetFromEdits(HWND dlg, OptionsState* state)
{
    if (!state || state->loadingCustom) return;
    double w = 0.0, h = 0.0;
    int idx = 4;
    if (parseCustomNum(ui::getText(dlg, IDC_CUSTOM_EDIT_WIDTH), w) &&
        parseCustomNum(ui::getText(dlg, IDC_CUSTOM_EDIT_HEIGHT), h))
        idx = pagePresetIndex((float)w, (float)h);
    state->loadingCustom = true;
    SendMessageW(GetDlgItem(dlg, IDC_CUSTOM_CBO_PAGE), CB_SETCURSEL, idx, 0);
    state->loadingCustom = false;
}

void fillPresetCombo(HWND dlg, OptionsState* state)
{
    state->updatingPreset = true;
    HWND combo = GetDlgItem(dlg, IDC_CBO_PRESET);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    auto add = [combo](const std::wstring& text) {
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text.c_str());
    };
    add(loc::t(L"options.preset.custom"));
    add(loc::t(L"options.preset.default"));
    for (const Preset& preset : state->data->presetStore.presets) add(preset.name);
    state->updatingPreset = false;
    syncPresetCombo(dlg, state);
}

void onPresetComboChanged(HWND dlg, OptionsState* state)
{
    if (state->updatingPreset || !state->data) return;
    int index = (int)SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_GETCURSEL, 0, 0);
    const Profile* profile = nullptr;
    if (index == 1) profile = &state->data->presetStore.defaultProfile;
    else if (index >= 2 && (size_t)(index - 2) < state->data->presetStore.presets.size())
        profile = &state->data->presetStore.presets[(size_t)(index - 2)].profile;
    if (!profile) return;
    loadProfileIntoControls(dlg, state, *profile);
    invalidatePreview(dlg, state);
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, index, 0);
}

void onSavePresetClicked(HWND dlg, OptionsState* state)
{
    OptionsDialogData* data = state->data;
    {
        CustomLayout checked;
        std::wstring customErr;
        int badControl = 0;
        if (!validateCustomControls(dlg, checked, customErr, badControl))
        {
            showCustomFieldError(dlg, customErr, badControl);
            return;
        }
    }
    std::wstring initial;
    int presetIndex = (int)SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_GETCURSEL, 0, 0);
    if (presetIndex >= 2 && (size_t)(presetIndex - 2) < data->presetStore.presets.size())
        initial = data->presetStore.presets[(size_t)(presetIndex - 2)].name;
    else
        initial = suggestPresetName((int)SendMessageW(GetDlgItem(dlg, IDC_CBO_STD), CB_GETCURSEL, 0, 0));

    std::wstring name;
    if (!promptPresetName(state->hInst, dlg, initial, name)) return;
    name = trim(name);
    if (name.empty()) { showInfo(dlg, loc::t(L"options.preset.name_empty")); return; }
    if (isReservedPresetName(name)) { showInfo(dlg, loc::t(L"options.preset.name_reserved")); return; }
    if (name.size() > kMaxPresetNameLength) name.resize(kMaxPresetNameLength);
    name = trimRight(name);

    Profile profile = readProfileFromControls(dlg);
    int existing = -1;
    std::wstring lower = toLower(name);
    for (size_t i = 0; i < data->presetStore.presets.size(); i++)
    {
        if (toLower(data->presetStore.presets[i].name) == lower) { existing = (int)i; break; }
    }
    if (existing >= 0)
    {
        std::wstring question = loc::f(L"options.preset.overwrite_confirm", { data->presetStore.presets[(size_t)existing].name });
        if (MessageBoxW(dlg, question.c_str(), L"Gọt Chữ", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        data->presetStore.presets[(size_t)existing].name = name;
        data->presetStore.presets[(size_t)existing].profile = profile;
    }
    else
    {
        if (data->presetStore.presets.size() >= kMaxPresets)
        {
            showInfo(dlg, loc::t(L"options.preset.max"));
            return;
        }
        Preset preset;
        preset.name = name;
        preset.profile = profile;
        data->presetStore.presets.push_back(preset);
        existing = (int)data->presetStore.presets.size() - 1;
    }
    data->presetStoreDirty = true;
    fillPresetCombo(dlg, state);
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, 2 + existing, 0);
    showInfo(dlg, loc::f(L"options.preset.saved", { name }));
}

void onDeletePresetClicked(HWND dlg, OptionsState* state)
{
    OptionsDialogData* data = state->data;
    int index = (int)SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_GETCURSEL, 0, 0);
    if (index < 2 || (size_t)(index - 2) >= data->presetStore.presets.size())
    {
        showInfo(dlg, loc::t(L"options.preset.not_deletable"));
        return;
    }
    size_t presetIndex = (size_t)(index - 2);
    std::wstring name = data->presetStore.presets[presetIndex].name;
    std::wstring question = loc::f(L"options.preset.delete_confirm", { name });
    if (MessageBoxW(dlg, question.c_str(), L"Gọt Chữ", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    data->presetStore.presets.erase(data->presetStore.presets.begin() + (std::ptrdiff_t)presetIndex);
    data->presetStoreDirty = true;
    fillPresetCombo(dlg, state);
    showInfo(dlg, loc::f(L"options.preset.deleted", { name }));
}

void onSaveDefaultClicked(HWND dlg, OptionsState* state)
{
    OptionsDialogData* data = state->data;
    {
        CustomLayout checked;
        std::wstring customErr;
        int badControl = 0;
        if (!validateCustomControls(dlg, checked, customErr, badControl))
        {
            showCustomFieldError(dlg, customErr, badControl);
            return;
        }
    }
    data->presetStore.defaultProfile = readProfileFromControls(dlg);
    data->presetStoreDirty = true;
    data->defaultChanged = true;
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, 1, 0);
    showInfo(dlg, loc::t(L"options.preset.saved_default"));
}

void onRestoreDefaultClicked(HWND dlg, OptionsState* state)
{
    OptionsDialogData* data = state->data;
    if (MessageBoxW(dlg, loc::t(L"options.preset.restore_confirm"), L"Gọt Chữ", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    data->presetStore.defaultProfile = factoryProfile();
    data->presetStoreDirty = true;
    data->defaultChanged = true;
    state->updatingPreset = true;
    loadProfileIntoControls(dlg, state, data->presetStore.defaultProfile);
    state->updatingPreset = false;
    invalidatePreview(dlg, state);
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, 1, 0);
    showInfo(dlg, loc::t(L"options.preset.restored"));
}

std::wstring buildSettingsFilter()
{
    std::wstring filter;
    auto add = [&filter](const std::wstring& label, const std::wstring& pattern) {
        filter += label;
        filter.push_back(L'\0');
        filter += pattern;
        filter.push_back(L'\0');
    };
    add(loc::t(L"options.settings.filter_gotchu"), L"*.gotchu");
    add(loc::t(L"options.settings.filter_text"), L"*.txt");
    add(loc::t(L"options.settings.filter_all"), L"*.*");
    filter.push_back(L'\0');
    return filter;
}

void onExportSettings(HWND dlg, OptionsState* state)
{
    if (!state || !state->data) return;
    wchar_t path[32768] = { 0 };
    wcscpy_s(path, L"Gotchu-settings.gotchu");
    std::wstring filter = buildSettingsFilter();
    std::wstring title = loc::t(L"options.settings.export_title");
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = dlg;
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = path;
    ofn.nMaxFile = (DWORD)_countof(path);
    ofn.lpstrTitle = title.c_str();
    ofn.lpstrDefExt = L"gotchu";
    ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn)) return;

    std::wstring text = serializePresetStore(state->data->presetStore);
    std::string utf8 = "\xEF\xBB\xBF";
    utf8 += util::wideToUtf8(text);
    if (!util::writeFileBytes(path, utf8.data(), utf8.size()))
    {
        showError(dlg, loc::f(L"options.settings.export_failed", { util::win32ErrorText(GetLastError()) + L"\r\n" + std::wstring(path) }));
        return;
    }
    showInfo(dlg, loc::f(L"options.settings.export_done", { std::to_wstring(state->data->presetStore.presets.size()), std::wstring(path) }));
}

void onImportSettings(HWND dlg, OptionsState* state)
{
    if (!state || !state->data) return;
    OptionsDialogData* data = state->data;
    wchar_t path[32768] = { 0 };
    std::wstring filter = buildSettingsFilter();
    std::wstring title = loc::t(L"options.settings.import_title");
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

    std::vector<unsigned char> bytes;
    if (!util::readFileBytes(path, bytes))
    {
        showError(dlg, loc::f(L"options.settings.import_read_failed", { util::win32ErrorText(GetLastError()) + L"\r\n" + std::wstring(path) }));
        return;
    }
    if (bytes.size() > 512 * 1024)
    {
        showInfo(dlg, loc::t(L"options.settings.import_too_large"));
        return;
    }
    size_t start = 0;
    if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) start = 3;
    std::string utf8((const char*)bytes.data() + start, bytes.size() - start);
    std::wstring text = util::utf8ToWide(utf8);
    std::wstring lower = toLower(text);
    PresetStore imported = parsePresetStore(text);
    bool hasDefault = lower.find(L"[default]") != std::wstring::npos;
    bool hasPreset = lower.find(L"[preset]") != std::wstring::npos;
    if ((!hasDefault && !hasPreset) || (!hasDefault && imported.presets.empty()))
    {
        showInfo(dlg, loc::t(L"options.settings.import_invalid"));
        return;
    }

    std::wstring name = util::fileName(path);
    std::wstring question = loc::f(L"options.settings.import_confirm", { name });
    if (MessageBoxW(dlg, question.c_str(), L"Gọt Chữ", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;

    data->presetStore = imported;
    data->presetStoreDirty = true;
    data->defaultChanged = true;
    fillPresetCombo(dlg, state);
    state->updatingPreset = true;
    loadProfileIntoControls(dlg, state, data->presetStore.defaultProfile);
    state->updatingPreset = false;
    SendMessageW(GetDlgItem(dlg, IDC_CBO_PRESET), CB_SETCURSEL, 1, 0);
    invalidatePreview(dlg, state);
    showInfo(dlg, loc::f(L"options.settings.import_done", { std::to_wstring(data->presetStore.presets.size()) }));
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
        RuleOptions rules = readRulesFromControls(dlg);
        bool fixHeaders = isChecked(dlg, IDC_CHK_HEADERS_FOOTERS);

        wd::WordSnapshot snapshot = wd::readSnapshot(state->data->app, selection, true, skip, fixHeaders);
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
        CustomLayout customForPreview;
        if (resolved == StandardId::Custom)
        {
            std::wstring customErr;
            int badControl = 0;
            if (!validateCustomControls(dlg, customForPreview, customErr, badControl))
            {
                showCustomFieldError(dlg, customErr, badControl);
                return;
            }
        }
        bool wantsLayout = layoutOn && standardHasLayout(resolved);
        if (!textOn && !wantsLayout)
        {
            showInfo(dlg, loc::t(L"err.no_action"));
            return;
        }

        const size_t previewLimit = 30000;
        const int kMaxDetails = 500;
        state->preview = PreviewResult();
        PreviewResult& out = state->preview;

        NormalizeResult normalized; // chỉ dùng counts cho phần tóm tắt
        std::wstring finalText;     // văn bản sau Gọt ('\n' giữa các đoạn)
        std::wstring richText;      // văn bản xem trước có thay đổi inline ('\r' xuống dòng)
        std::vector<StyledRange> ranges;
        std::wstring textDetails;
        std::vector<std::wstring> paraNorm(snapshot.paragraphs.size());
        int detailIndex = 0;
        int totalChanges = 0;

        auto appendStyled = [&richText, &ranges](const std::wstring& raw, int kind) {
            std::wstring s = stripHiddenMarkers(raw);
            if (s.empty()) return;
            if (kind != 0)
            {
                StyledRange range;
                range.start = (int)richText.size();
                range.len = (int)s.size();
                range.kind = kind;
                ranges.push_back(range);
            }
            richText += s;
        };

        // Xem trước từng đoạn (bài chính + vùng mở rộng): đoạn bị bỏ qua / khi tắt sửa ký tự giữ nguyên;
        // đoạn khác áp dụng từ điển bảo vệ, tô đỏ phần bỏ (gạch ngang) và xanh phần thêm.
        bool firstParagraph = true;
        auto processOne = [&](const wd::ParagraphSnapshot& p, const std::wstring& headingLabel, bool storeParaNorm, size_t bodyIndex)
        {
            if (!firstParagraph)
            {
                richText.push_back(L'\r');
                finalText.push_back(L'\n');
            }
            firstParagraph = false;

            std::wstring normText;
            if (!textOn || p.skipped)
            {
                normText = p.text;
                appendStyled(p.text, 0);
                finalText += stripHiddenMarkers(p.text);
            }
            else
            {
                NormalizeResult nr = normalizeText(p.text, resolved, terms, rules);
                normText = nr.text;
                finalText += stripHiddenMarkers(nr.text);
                std::vector<Hunk> hunks = hunkDiff(p.text, nr.text);
                if (hunks.empty())
                {
                    appendStyled(p.text, 0);
                }
                else
                {
                    normalized.counts.add(nr.counts);

                    // RichEdit preview: tô màu theo hunk ký tự (đỏ gạch ngang phần bỏ, xanh phần thêm).
                    size_t pos = 0;
                    for (const Hunk& h : hunks)
                    {
                        if (h.start > (int)pos)
                            appendStyled(p.text.substr(pos, (size_t)(h.start - (int)pos)), 0);
                        std::wstring oldSeg = h.end > h.start
                            ? p.text.substr((size_t)h.start, (size_t)(h.end - h.start)) : L"";
                        if (!oldSeg.empty()) appendStyled(oldSeg, 2); // đỏ + gạch ngang
                        if (!h.text.empty()) appendStyled(h.text, 1); // xanh
                        pos = (size_t)h.end;
                    }
                    if (pos < p.text.size()) appendStyled(p.text.substr(pos), 0);

                    // Chi tiết: diff theo token trên văn bản hiển thị (bỏ ký hiệu ẩn) để dòng "Trước → Sau" dễ đọc.
                    std::wstring visibleOld = stripHiddenMarkers(p.text);
                    std::wstring visibleNew = stripHiddenMarkers(nr.text);
                    std::wstring groupLines;
                    int groupCount = 0;
                    std::vector<DetailChange> changes = detailHunks(visibleOld, visibleNew);
                    for (const DetailChange& ch : changes)
                    {
                        totalChanges++;
                        if (detailIndex < kMaxDetails)
                        {
                            std::wstring rule = classifyHunkRules(ch.before, ch.after, resolved);
                            std::wstring before = ch.before.empty() ? loc::t(L"options.details_empty_cell") : visualizeWhitespace(ch.before);
                            std::wstring after = ch.after.empty() ? loc::t(L"options.details_empty_cell") : visualizeWhitespace(ch.after);
                            groupLines += loc::f(L"options.details_line", { rule, before, after });
                            groupLines += L"\r\n";
                            groupCount++;
                        }
                        detailIndex++;
                    }
                    if (groupCount > 0)
                    {
                        textDetails += loc::f(p.origin == wd::ParagraphOrigin::Body ? L"options.details_para" : L"options.details_extra",
                                              { headingLabel, std::to_wstring(groupCount) });
                        textDetails += L"\r\n";
                        textDetails += groupLines;
                        textDetails += L"\r\n";
                    }
                }
            }
            if (storeParaNorm && bodyIndex < paraNorm.size()) paraNorm[bodyIndex] = stripHiddenMarkers(normText);
        };

        for (size_t pi = 0; pi < snapshot.paragraphs.size(); pi++)
            processOne(snapshot.paragraphs[pi], std::to_wstring(pi + 1), true, pi);
        if (textOn)
        {
            for (size_t ei = 0; ei < snapshot.extraParagraphs.size(); ei++)
                processOne(snapshot.extraParagraphs[ei], originLabel(snapshot.extraParagraphs[ei]), false, 0);
        }

        LayoutPlan plan;
        bool hasPlan = false;
        if (wantsLayout)
        {
            std::vector<ParagraphInfo> infos;
            infos.reserve(snapshot.paragraphs.size());
            for (size_t pi = 0; pi < snapshot.paragraphs.size(); pi++)
            {
                const wd::ParagraphSnapshot& p = snapshot.paragraphs[pi];
                infos.push_back(ParagraphInfo(paraNorm[pi], p.inTable, p.isCentered, p.isBold, p.skipped));
            }
            if (resolved == StandardId::Apa) plan = planApa(infos);
            else if (resolved == StandardId::Admin) plan = planAdmin(infos);
            else plan = planCustom(infos, customForPreview);
            hasPlan = true;
        }

        // Gộp danh sách chi tiết: thay đổi ký tự/dấu câu (theo đoạn) + thể thức dự kiến (theo đoạn).
        std::wstring details;
        if (totalChanges == 0 && !hasPlan)
        {
            details = loc::t(L"options.details_none");
        }
        else
        {
            if (!textDetails.empty()) details += textDetails;
            if (totalChanges > kMaxDetails)
            {
                details += loc::f(L"options.details_more", { std::to_wstring(totalChanges - kMaxDetails) });
                details += L"\r\n";
            }
            if (hasPlan)
            {
                std::wstring layoutLines;
                int layoutShown = 0;
                int layoutTotal = 0;
                for (size_t pi = 0; pi < plan.styles.size() && pi < snapshot.paragraphs.size(); pi++)
                {
                    const ParagraphStylePtr& style = plan.styles[pi];
                    if (!style || style->kind.empty()) continue;
                    layoutTotal++;
                    if (layoutShown < kMaxDetails)
                    {
                        layoutLines += loc::f(L"options.details_layout_line", { std::to_wstring(pi + 1), loc::styleKind(style->kind) });
                        layoutLines += L"\r\n";
                        layoutShown++;
                    }
                }
                if (layoutTotal > 0)
                {
                    details += loc::f(L"preview.layout_heading", { loc::shortStandard(resolved) });
                    details += L"\r\n";
                    details += layoutLines;
                    if (layoutTotal > kMaxDetails)
                    {
                        details += loc::f(L"options.details_more", { std::to_wstring(layoutTotal - kMaxDetails) });
                        details += L"\r\n";
                    }
                    details += L"\r\n";
                }
            }
            if (details.empty()) details = loc::t(L"options.details_none");
        }

        std::wstring summary;
        auto line = [&summary](const std::wstring& s) { summary += s; summary += L"\r\n"; };

        line(loc::f(autoDetected ? L"preview.standard_auto" : L"preview.standard_manual", { loc::standard(resolved) }));
        line(loc::f(L"preview.scope", { loc::t(selection ? L"scope.selection" : L"scope.document"), std::to_wstring(snapshot.paragraphs.size()) }));
        if (snapshot.skippedParagraphs > 0) line(loc::f(L"preview.skipped", { std::to_wstring(snapshot.skippedParagraphs) }));
        if (textOn && !snapshot.extraParagraphs.empty())
        {
            int ef = 0, ee = 0, et = 0, eh = 0;
            for (const wd::ParagraphSnapshot& p : snapshot.extraParagraphs)
            {
                if (p.skipped) continue;
                switch (p.origin)
                {
                case wd::ParagraphOrigin::Footnote: ef++; break;
                case wd::ParagraphOrigin::Endnote: ee++; break;
                case wd::ParagraphOrigin::TextBox: et++; break;
                case wd::ParagraphOrigin::Header:
                case wd::ParagraphOrigin::Footer: eh++; break;
                default: break;
                }
            }
            std::wstring extraParts;
            auto addExtraPart = [&extraParts](const std::wstring& s) {
                if (!extraParts.empty()) extraParts += L", ";
                extraParts += s;
            };
            if (ef > 0) addExtraPart(loc::f(L"extras.part.footnote", { std::to_wstring(ef) }));
            if (ee > 0) addExtraPart(loc::f(L"extras.part.endnote", { std::to_wstring(ee) }));
            if (et > 0) addExtraPart(loc::f(L"extras.part.textbox", { std::to_wstring(et) }));
            if (eh > 0) addExtraPart(loc::f(L"extras.part.headerfooter", { std::to_wstring(eh) }));
            if (snapshot.extraSkippedParagraphs > 0)
                addExtraPart(loc::f(L"extras.part.skipped", { std::to_wstring(snapshot.extraSkippedParagraphs) }));
            if (!extraParts.empty()) line(loc::f(L"preview.extras_line", { extraParts }));
        }
        if (!terms.empty()) line(loc::f(L"preview.protected", { std::to_wstring(terms.size()) }));
        if (rules.any())
        {
            std::wstring list;
            auto addRuleItem = [&list](const std::wstring& s) {
                if (!list.empty()) list += L", ";
                list += s;
            };
            if (rules.v06Spaces) addRuleItem(L"V06");
            if (rules.v07Ellipsis) addRuleItem(L"V07");
            if (rules.v08Bullets) addRuleItem(L"V08");
            if (rules.v09Tone == ToneStyle::Old) addRuleItem(loc::t(L"preview.extra.tone_old"));
            else if (rules.v09Tone == ToneStyle::New) addRuleItem(loc::t(L"preview.extra.tone_new"));
            if (rules.v10Dates) addRuleItem(L"V10");
            line(loc::f(L"preview.extra_rules", { list }));
        }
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
                addPart(normalized.counts.spaces, L"spaces");
                addPart(normalized.counts.ellipsis, L"ellipsis");
                addPart(normalized.counts.bullet, L"bullet");
                addPart(normalized.counts.tone, L"tone");
                addPart(normalized.counts.date, L"date");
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
            if (resolved == StandardId::Custom)
                line(loc::f(L"preview.custom_layout", { customLayoutSummaryText(customForPreview) }));
            line(loc::t(L"preview.layout_note"));
        }
        setEditText(dlg, IDC_SUMMARY_EDIT, summary);

        std::wstring shownRich = richText;
        std::vector<StyledRange> shownRanges = ranges;
        if (richText.size() > previewLimit)
        {
            size_t remaining = richText.size() - previewLimit;
            shownRich = richText.substr(0, previewLimit);
            shownRanges.clear();
            for (const StyledRange& range : ranges)
            {
                if (range.start >= (int)previewLimit) break;
                StyledRange clipped = range;
                if (clipped.start + clipped.len > (int)previewLimit) clipped.len = (int)previewLimit - clipped.start;
                if (clipped.len > 0) shownRanges.push_back(clipped);
            }
            shownRich += L"\r";
            shownRich += loc::f(L"preview.truncated", { std::to_wstring(remaining) });
        }

        std::wstring shownFinal = finalText;
        if (finalText.size() > previewLimit)
        {
            size_t remaining = finalText.size() - previewLimit;
            shownFinal = finalText.substr(0, previewLimit);
            shownFinal += L"\n";
            shownFinal += loc::f(L"preview.truncated", { std::to_wstring(remaining) });
        }

        // Báo cáo văn bản thuần để sao chép / lưu.
        std::wstring report;
        report += loc::t(L"copy.report_title");
        report += L"\r\n\r\n";
        report += summary;
        report += L"\r\n";
        report += loc::t(L"copy.section_details");
        report += L"\r\n";
        report += details;
        report += L"\r\n";
        report += loc::t(L"copy.section_final");
        report += L"\r\n";
        for (wchar_t c : shownFinal)
        {
            if (c == L'\r') continue;
            if (c == L'\n') report += L"\r\n";
            else report.push_back(c);
        }

        out.summary = summary;
        out.richText = shownRich;
        out.ranges = shownRanges;
        out.finalText = shownFinal;
        out.detailsText = details;
        out.reportText = report;

        setPreviewContent(GetDlgItem(dlg, IDC_PREVIEW_EDIT), state->richPreview, shownRich, shownRanges, shownFinal);
        setEditText(dlg, IDC_DETAILS_EDIT, details);
        state->hasPreview = true;
        EnableWindow(GetDlgItem(dlg, IDC_BTN_COPY_REPORT), TRUE);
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
        Profile profile = readProfileFromControls(dlg);
        if (profile.standard == StandardChoice::Custom)
        {
            CustomLayout checkedCustom;
            std::wstring customErr;
            int badControl = 0;
            if (!validateCustomControls(dlg, checkedCustom, customErr, badControl))
            {
                showCustomFieldError(dlg, customErr, badControl);
                return;
            }
            profile.custom = checkedCustom;
        }
        bool selection = profile.useSelection;
        bool textOn = profile.fixText;
        bool trackOn = isChecked(dlg, IDC_CHK_TRACK);
        wd::SkipOptions skip;
        skip.yellowHighlight = profile.skipYellow;
        skip.bookmark = profile.skipBookmark;

        // Luôn đọc thử phạm vi để báo lỗi (chưa chọn vùng, tài liệu trống…) trước khi đóng hộp thoại.
        wd::WordSnapshot snapshot = wd::readSnapshot(state->data->app, selection, false, skip, profile.fixHeadersFooters);
        if (snapshot.skippedParagraphs == (int)snapshot.paragraphs.size())
        {
            showError(dlg, loc::t(L"err.all_skipped"));
            return;
        }

        StandardId resolved = StandardId::General;
        bool autoDetected = false;
        DetectionResult detection;
        resolveStandard(dlg, snapshot.processableText, resolved, autoDetected, detection);

        bool wantsLayout = profile.applyLayout && standardHasLayout(resolved);
        if (!textOn && !wantsLayout)
        {
            showInfo(dlg, loc::t(L"err.no_action"));
            return;
        }

        OptionsDialogData* data = state->data;
        data->customLayout = profile.custom;
        data->resolvedStandard = resolved;
        data->autoDetected = autoDetected;
        data->hasDetection = autoDetected;
        data->detection = detection;
        data->useSelection = selection;
        data->applyTextRules = textOn;
        data->applyLayoutRules = wantsLayout;
        data->standardChoice = (int)profile.standard;
        data->rawApplyLayout = profile.applyLayout;
        data->rules = profile.rules;
        data->fixHeadersFooters = profile.fixHeadersFooters;
        data->addPageNumberWhenHeaderNotEmpty = profile.addPageNumberWhenHeaderNotEmpty;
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

        // Thanh preset phía trên hai panel.
        ui::label(hwnd, IDC_PRESET_LABEL, loc::t(L"options.preset_label"), 18, 92, 48, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                    0, IDC_CBO_PRESET, 68, 86, 230, 240, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.btn_save")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_PRESET_SAVE, 304, 86, 120, 28, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.btn_delete")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_PRESET_DELETE, 430, 86, 86, 28, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.btn_save_default")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_SAVE_DEFAULT, 522, 86, 128, 28, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.btn_restore")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_RESTORE_DEFAULT, 656, 86, 140, 28, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.settings.export")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_SETTINGS_EXPORT, 802, 86, 78, 28, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.settings.import")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_SETTINGS_IMPORT, 886, 86, 78, 28, g.btn);

        // Hai panel trắng (WS_CLIPSIBLINGS để không đè lên các control/tab nằm trên trong z-order khi panel vẽ lại).
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SS_WHITERECT, 0, IDC_PANEL_LEFT, 18, 132, 300, 590, nullptr);
        ui::control(hwnd, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SS_WHITERECT, 0, IDC_PANEL_RIGHT, 330, 132, 632, 590, nullptr);

        // Cột trái.
        ui::label(hwnd, IDC_STD_LABEL, loc::t(L"options.standard_label"), 30, 140, 276, 18, g.smallBold, SS_NOPREFIX);
        HWND combo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                 0, IDC_CBO_STD, 30, 158, 276, 220, g.body);
        const wchar_t* standardItems[] = {
            L"options.standard.auto", L"options.standard.general", L"options.standard.admin", L"options.standard.apa", L"options.standard.custom"
        };
        for (const wchar_t* key : standardItems)
        {
            std::wstring item = loc::t(key);
            SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);

        ui::label(hwnd, IDC_SCOPE_LABEL, loc::t(L"options.scope_label"), 30, 190, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.scope.document")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP, 0, IDC_RAD_DOC,
                    30, 208, 270, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.scope.selection")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON, 0, IDC_RAD_SEL,
                    30, 230, 276, 22, g.body);

        ui::label(hwnd, IDC_WHAT_LABEL, loc::t(L"options.what_label"), 30, 256, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_text")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_TEXT,
                    30, 274, 276, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_layout")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_LAYOUT,
                    30, 296, 276, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_track")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_TRACK,
                    30, 318, 276, 22, g.body);
        ui::label(hwnd, IDC_TRACK_HINT, loc::t(L"options.track_hint"), 30, 340, 276, 46, g.smallFont, SS_NOPREFIX);

        ui::label(hwnd, IDC_SKIP_LABEL, loc::t(L"options.skip_label"), 30, 390, 276, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_skip_yellow")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_SKIP_YELLOW,
                    30, 408, 282, 22, g.body);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_skip_bookmark")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_SKIP_BOOKMARK,
                    30, 430, 282, 22, g.body);

        // Tùy chọn sửa ký tự trong header/footer đã có nội dung (chỉ sửa chữ, không đổi bố cục).
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_headers_footers")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_HEADERS_FOOTERS,
                    30, 452, 286, 22, g.body);
        // Tùy chọn chèn thêm số trang khi đầu/chân trang đã có nội dung (giữ nguyên nội dung cũ).
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.check_add_page_number")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_ADD_PAGE_NUMBER,
                    30, 474, 286, 22, g.body);

        ui::label(hwnd, IDC_INFO_LABEL, loc::t(L"options.info_label"), 30, 502, 276, 18, g.smallBold, SS_NOPREFIX);
        createEdit(hwnd, IDC_INFO_EDIT, 0, 30, 520, 276, 132, g.smallFont);

        // Chọn ngôn ngữ giao diện add-in (lưu registry Language, áp dụng sau khi mở lại Word).
        ui::label(hwnd, IDC_OPT_LANG_LABEL, loc::t(L"options.language_label"), 30, 660, 280, 18, g.smallBold, SS_NOPREFIX);
        HWND langCombo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                     0, IDC_OPT_LANG_COMBO, 30, 678, 190, 120, g.body);
        SendMessageW(langCombo, CB_ADDSTRING, 0, (LPARAM)loc::t(L"options.language.vi"));
        SendMessageW(langCombo, CB_ADDSTRING, 0, (LPARAM)loc::t(L"options.language.en"));
        SendMessageW(langCombo, CB_SETCURSEL, d.initialLanguage == L"en" ? 1 : 0, 0);

        // Cột phải.
        ui::label(hwnd, IDC_PREVIEW_LABEL, loc::t(L"options.preview_label"), 342, 142, 608, 18, g.smallBold, SS_NOPREFIX);
        createEdit(hwnd, IDC_SUMMARY_EDIT, 0, 342, 162, 608, 132, g.body);

        // Tab control: Xem trước (tô màu) / Chi tiết thay đổi / Từ điển bảo vệ / Quy tắc thêm (V06–V10).
        // Chỉ dùng tab control làm dải tab (cao 30 px); vùng nội dung bên dưới do dialog tự vẽ nền Cream.
        // Nhờ vậy tab không vẽ đè lên control/viền và không để lại vệt chữ khi chuyển tab.
        HWND tabs = ui::control(hwnd, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP, 0,
                                IDC_TAB_PAGES, 342, 300, 608, 30, g.smallFont);
        const wchar_t* tabKeys[] = { L"options.tab.preview", L"options.tab.details", L"options.tab.protected", L"options.tab.rules", L"options.tab.custom" };
        for (int ti = 0; ti < 5; ti++)
        {
            std::wstring text = loc::t(tabKeys[ti]);
            TCITEMW item;
            ZeroMemory(&item, sizeof(item));
            item.mask = TCIF_TEXT;
            item.pszText = &text[0];
            TabCtrl_InsertItem(tabs, ti, &item);
        }
        TabCtrl_SetCurSel(tabs, 0);

        state->richPreview = false;
        createPreviewControl(hwnd, IDC_PREVIEW_EDIT, 350, 351, 592, 347, g.mono, state->richPreview);
        ui::label(hwnd, IDC_PREVIEW_LEGEND,
                  loc::t(state->richPreview ? L"options.preview_legend" : L"options.preview_legend_plain"),
                  350, 333, 592, 18, g.smallFont, SS_NOPREFIX);
        createEdit(hwnd, IDC_DETAILS_EDIT, ES_AUTOHSCROLL | WS_HSCROLL | ES_NOHIDESEL, 350, 333, 592, 365, g.mono);
        ShowWindow(GetDlgItem(hwnd, IDC_DETAILS_EDIT), SW_HIDE);
        ui::label(hwnd, IDC_PROTECTED_LABEL, loc::t(L"options.protected_label"), 350, 333, 592, 34, g.smallFont, SS_NOPREFIX);
        createMemo(hwnd, IDC_PROTECTED_EDIT, 350, 368, 592, 330, g.body);
        ShowWindow(GetDlgItem(hwnd, IDC_PROTECTED_LABEL), SW_HIDE);
        ShowWindow(GetDlgItem(hwnd, IDC_PROTECTED_EDIT), SW_HIDE);

        // Trang "Quy tắc thêm": V06–V10 (mặc định tắt).
        ui::label(hwnd, IDC_RULES_HEADING, loc::t(L"options.rules.heading"), 356, 333, 588, 18, g.smallBold, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.rules.v06")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_V06, 358, 356, 576, 22, g.body);
        ui::label(hwnd, IDC_V06_DESC, loc::t(L"options.rules.v06.desc"), 376, 378, 558, 18, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.rules.v07")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_V07, 358, 404, 576, 22, g.body);
        ui::label(hwnd, IDC_V07_DESC, loc::t(L"options.rules.v07.desc"), 376, 426, 558, 18, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.rules.v08")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_V08, 358, 452, 576, 22, g.body);
        ui::label(hwnd, IDC_V08_DESC, loc::t(L"options.rules.v08.desc"), 376, 474, 558, 18, g.smallFont, SS_NOPREFIX);
        ui::label(hwnd, IDC_RULES_V09_LABEL, loc::t(L"options.rules.v09"), 358, 502, 576, 22, g.body, SS_NOPREFIX);
        ui::label(hwnd, IDC_V09_DESC, loc::t(L"options.rules.v09.desc"), 376, 524, 558, 18, g.smallFont, SS_NOPREFIX);
        HWND toneCombo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                     0, IDC_CBO_V09, 376, 545, 340, 200, g.body);
        const wchar_t* toneItems[] = { L"options.rules.v09.keep", L"options.rules.v09.old", L"options.rules.v09.new" };
        for (const wchar_t* key : toneItems)
        {
            std::wstring item = loc::t(key);
            SendMessageW(toneCombo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        SendMessageW(toneCombo, CB_SETCURSEL, 0, 0);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.rules.v10")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CHK_V10, 358, 582, 576, 22, g.body);
        ui::label(hwnd, IDC_V10_DESC, loc::t(L"options.rules.v10.desc"), 376, 604, 558, 18, g.smallFont, SS_NOPREFIX);
        ui::label(hwnd, IDC_RULES_NOTE, loc::t(L"options.rules.note"), 358, 634, 576, 46, g.smallFont, SS_NOPREFIX);

        // Trang "Thể thức riêng": khổ giấy, lề, phông, giãn dòng, thụt dòng, canh lề, khoảng cách đoạn, số trang.
        ui::label(hwnd, IDC_CUSTOM_HEADING, loc::t(L"options.custom.heading"), 356, 333, 588, 18, g.smallBold, SS_NOPREFIX);
        auto cLabel = [&](int id, const wchar_t* key, int x, int y, int w) {
            ui::label(hwnd, id, loc::t(key), x, y, w, 18, g.smallFont, SS_NOPREFIX);
        };
        auto cEdit = [&](int id, int x, int y, int w) {
            HWND edit = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                    id, x, y, w, 22, g.body);
            // Tắt visual style cho ô nhập để viền WS_EX_CLIENTEDGE hiện rõ trên mọi theme/DPI
            // (theme Windows 11 vẽ viền quá nhạt, gần như mất khung khi đặt cạnh nhãn).
            if (edit) SetWindowTheme(edit, L"", L"");
        };
        auto cCombo = [&](int id, int x, int y, int w, bool editable) {
            DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | (editable ? (CBS_DROPDOWN | CBS_AUTOHSCROLL) : CBS_DROPDOWNLIST);
            return ui::control(hwnd, L"COMBOBOX", L"", style, 0, id, x, y, w, 200, g.body);
        };
        auto fillCombo = [](HWND combo, const wchar_t* const* keys, int count, bool localized) {
            for (int i = 0; i < count; i++)
            {
                std::wstring item = localized ? loc::t(keys[i]) : keys[i];
                SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
            }
        };

        cLabel(IDC_CUSTOM_PAGE_LABEL, L"options.custom.page", 358, 358, 110);
        HWND pageCombo = cCombo(IDC_CUSTOM_CBO_PAGE, 470, 354, 170, false);
        const wchar_t* pageItems[] = { L"options.custom.page.a4", L"options.custom.page.a5", L"options.custom.page.letter",
                                       L"options.custom.page.legal", L"options.custom.page.custom" };
        fillCombo(pageCombo, pageItems, 5, true);
        cLabel(IDC_CUSTOM_WIDTH_LABEL, L"options.custom.width", 358, 388, 70);
        cEdit(IDC_CUSTOM_EDIT_WIDTH, 428, 384, 60);
        cLabel(IDC_CUSTOM_HEIGHT_LABEL, L"options.custom.height", 504, 388, 64);
        cEdit(IDC_CUSTOM_EDIT_HEIGHT, 568, 384, 74);

        struct FieldRow { int labelId; const wchar_t* key; int editId; int labelY; int editY; };
        FieldRow leftRows[] = {
            { IDC_CUSTOM_MARGIN_TOP_LABEL, L"options.custom.margin_top", IDC_CUSTOM_EDIT_MARGIN_TOP, 416, 412 },
            { IDC_CUSTOM_MARGIN_BOTTOM_LABEL, L"options.custom.margin_bottom", IDC_CUSTOM_EDIT_MARGIN_BOTTOM, 444, 440 },
            { IDC_CUSTOM_MARGIN_LEFT_LABEL, L"options.custom.margin_left", IDC_CUSTOM_EDIT_MARGIN_LEFT, 472, 468 },
            { IDC_CUSTOM_MARGIN_RIGHT_LABEL, L"options.custom.margin_right", IDC_CUSTOM_EDIT_MARGIN_RIGHT, 500, 496 },
            { IDC_CUSTOM_HEADER_DIST_LABEL, L"options.custom.header_distance", IDC_CUSTOM_EDIT_HEADER_DIST, 528, 524 },
            { IDC_CUSTOM_FOOTER_DIST_LABEL, L"options.custom.footer_distance", IDC_CUSTOM_EDIT_FOOTER_DIST, 556, 552 },
            { IDC_CUSTOM_LINE_SPACING_LABEL, L"options.custom.line_spacing", IDC_CUSTOM_EDIT_LINE_SPACING, 584, 580 },
            { IDC_CUSTOM_FONT_SIZE_LABEL, L"options.custom.font_size", IDC_CUSTOM_EDIT_FONT_SIZE, 612, 608 }
        };
        for (const FieldRow& row : leftRows)
        {
            cLabel(row.labelId, row.key, 358, row.labelY, 112);
            cEdit(row.editId, 472, row.editY, 64);
        }

        cLabel(IDC_CUSTOM_FONT_LABEL, L"options.custom.font", 656, 358, 90);
        HWND fontCombo = cCombo(IDC_CUSTOM_CBO_FONT, 750, 354, 196, true);
        static const wchar_t* const fontItems[] = {
            L"Times New Roman", L"Arial", L"Calibri", L"Cambria", L"Georgia", L"Verdana", L"Tahoma", L"Courier New"
        };
        fillCombo(fontCombo, fontItems, 8, false);
        cLabel(IDC_CUSTOM_ALIGN_LABEL, L"options.custom.align", 656, 388, 90);
        HWND alignCombo = cCombo(IDC_CUSTOM_CBO_ALIGN, 750, 384, 196, false);
        const wchar_t* alignItems[] = { L"options.custom.align.left", L"options.custom.align.center",
                                        L"options.custom.align.right", L"options.custom.align.justify" };
        fillCombo(alignCombo, alignItems, 4, true);
        FieldRow rightRows[] = {
            { IDC_CUSTOM_INDENT_LABEL, L"options.custom.indent", IDC_CUSTOM_EDIT_INDENT, 418, 414 },
            { IDC_CUSTOM_SPACE_BEFORE_LABEL, L"options.custom.space_before", IDC_CUSTOM_EDIT_SPACE_BEFORE, 446, 442 },
            { IDC_CUSTOM_SPACE_AFTER_LABEL, L"options.custom.space_after", IDC_CUSTOM_EDIT_SPACE_AFTER, 474, 470 }
        };
        for (const FieldRow& row : rightRows)
        {
            cLabel(row.labelId, row.key, 656, row.labelY, 198);
            cEdit(row.editId, 862, row.editY, 84);
        }
        cLabel(IDC_CUSTOM_PAGE_NUMBER_LABEL, L"options.custom.page_number", 656, 504, 136);
        HWND pnCombo = cCombo(IDC_CUSTOM_CBO_PAGE_NUMBER, 800, 500, 146, false);
        const wchar_t* pnItems[] = {
            L"options.custom.pagenum.none", L"options.custom.pagenum.header_left", L"options.custom.pagenum.header_center",
            L"options.custom.pagenum.header_right", L"options.custom.pagenum.footer_left", L"options.custom.pagenum.footer_center",
            L"options.custom.pagenum.footer_right"
        };
        fillCombo(pnCombo, pnItems, 7, true);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.custom.hide_first")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_CUSTOM_CHK_HIDE_FIRST,
                    656, 534, 292, 22, g.body);
        ui::label(hwnd, IDC_CUSTOM_NOTE, loc::t(L"options.custom.note"), 358, 650, 588, 40, g.smallFont, SS_NOPREFIX);
        showTabPage(hwnd, 0);

        // Footer.
        ui::label(hwnd, IDC_FOOTER_HINT, loc::t(L"options.caution"), 18, state->footerTop + 12, 420, 72, g.smallFont, SS_NOPREFIX);
        HWND btnCopy = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_copy")).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_COPY_REPORT,
                                   448, footerBtnY(state->footerTop), 150, 36, g.btn);
        EnableWindow(btnCopy, FALSE);
        HWND btnApply = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_apply")).c_str(),
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_BTN_APPLY,
                                    604, footerBtnY(state->footerTop), 130, 36, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_preview")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_BTN_PREVIEW,
                    740, footerBtnY(state->footerTop), 126, 36, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDCANCEL,
                    872, footerBtnY(state->footerTop), 90, 36, g.btn);

        // Giá trị ban đầu (lấy từ thiết lập hiện tại / preset đang dùng).
        int initialStd = d.initialStandardChoice;
        if (initialStd < 0 || initialStd > 4) initialStd = 0;
        SendMessageW(GetDlgItem(hwnd, IDC_CBO_STD), CB_SETCURSEL, initialStd, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_RAD_DOC), BM_SETCHECK, d.initialSelection ? BST_UNCHECKED : BST_CHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_RAD_SEL), BM_SETCHECK, d.initialSelection ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_TEXT), BM_SETCHECK, d.initialFixText ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_TRACK), BM_SETCHECK, d.initialTrackChanges ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_SKIP_YELLOW), BM_SETCHECK, d.initialSkipYellow ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_SKIP_BOOKMARK), BM_SETCHECK, d.initialSkipBookmark ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_HEADERS_FOOTERS), BM_SETCHECK, d.initialFixHeadersFooters ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_ADD_PAGE_NUMBER), BM_SETCHECK, d.initialAddPageNumber ? BST_CHECKED : BST_UNCHECKED, 0);
        loadCustomIntoControls(hwnd, state, d.initialCustomLayout);
        updateStandardInfo(hwnd, state);
        bool layoutChecked = initialStd != 1 && d.initialApplyLayout;
        SendMessageW(GetDlgItem(hwnd, IDC_CHK_LAYOUT), BM_SETCHECK, layoutChecked ? BST_CHECKED : BST_UNCHECKED, 0);
        setEditText(hwnd, IDC_SUMMARY_EDIT, loc::t(L"options.preview_placeholder"));
        setPreviewContent(GetDlgItem(hwnd, IDC_PREVIEW_EDIT), state->richPreview, L"", std::vector<StyledRange>(), L"");
        setEditText(hwnd, IDC_DETAILS_EDIT, loc::t(L"options.details_empty"));
        setEditText(hwnd, IDC_PROTECTED_EDIT, d.initialProtectedText);
        loadRulesIntoControls(hwnd, d.initialRules);
        fillPresetCombo(hwnd, state);

        // Z-order: tab control nằm TRÊN hai panel trắng (để không bị panel che dải tab) nhưng nằm DƯỚI
        // các control của từng trang (để tab không vẽ đè lên viền control). Với cửa sổ con, cửa sổ tạo
        // sau nằm thấp hơn trong z-order, nên đưa tab xuống đáy trước rồi đưa hai panel xuống dưới tab.
        SetWindowPos(tabs, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        if (HWND panelLeft = GetDlgItem(hwnd, IDC_PANEL_LEFT))
            SetWindowPos(panelLeft, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        if (HWND panelRight = GetDlgItem(hwnd, IDC_PANEL_RIGHT))
            SetWindowPos(panelRight, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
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
        case IDC_PRESET_LABEL:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        case IDC_FOOTER_HINT:
            SetTextColor(hdc, ui::Amber); SetBkColor(hdc, ui::FooterBg); return (LRESULT)g.brFooter;
        case IDC_STD_LABEL:
        case IDC_SCOPE_LABEL:
        case IDC_WHAT_LABEL:
        case IDC_TRACK_HINT:
        case IDC_SKIP_LABEL:
        case IDC_INFO_LABEL:
        case IDC_OPT_LANG_LABEL:
        case IDC_PREVIEW_LABEL:
        case IDC_PREVIEW_TEXT_LABEL:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_PREVIEW_LEGEND:
        case IDC_PROTECTED_LABEL:
        case IDC_RULES_HEADING:
        case IDC_V06_DESC:
        case IDC_V07_DESC:
        case IDC_V08_DESC:
        case IDC_V09_DESC:
        case IDC_V10_DESC:
        case IDC_RULES_NOTE:
        case IDC_CUSTOM_HEADING:
        case IDC_CUSTOM_NOTE:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        case IDC_RULES_V09_LABEL:
        case IDC_CUSTOM_PAGE_LABEL:
        case IDC_CUSTOM_WIDTH_LABEL:
        case IDC_CUSTOM_HEIGHT_LABEL:
        case IDC_CUSTOM_MARGIN_TOP_LABEL:
        case IDC_CUSTOM_MARGIN_BOTTOM_LABEL:
        case IDC_CUSTOM_MARGIN_LEFT_LABEL:
        case IDC_CUSTOM_MARGIN_RIGHT_LABEL:
        case IDC_CUSTOM_HEADER_DIST_LABEL:
        case IDC_CUSTOM_FOOTER_DIST_LABEL:
        case IDC_CUSTOM_LINE_SPACING_LABEL:
        case IDC_CUSTOM_FONT_SIZE_LABEL:
        case IDC_CUSTOM_FONT_LABEL:
        case IDC_CUSTOM_ALIGN_LABEL:
        case IDC_CUSTOM_INDENT_LABEL:
        case IDC_CUSTOM_SPACE_BEFORE_LABEL:
        case IDC_CUSTOM_SPACE_AFTER_LABEL:
        case IDC_CUSTOM_PAGE_NUMBER_LABEL:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        case IDC_RAD_DOC:
        case IDC_RAD_SEL:
        case IDC_CHK_TEXT:
        case IDC_CHK_LAYOUT:
        case IDC_CHK_TRACK:
        case IDC_CHK_SKIP_YELLOW:
        case IDC_CHK_SKIP_BOOKMARK:
        case IDC_CHK_HEADERS_FOOTERS:
        case IDC_CHK_ADD_PAGE_NUMBER:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_PANEL_LEFT:
        case IDC_PANEL_RIGHT:
            SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        case IDC_INFO_EDIT:
        case IDC_SUMMARY_EDIT:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::PanelBg); return (LRESULT)g.brPanel;
        case IDC_PREVIEW_EDIT:
        case IDC_DETAILS_EDIT:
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
        int id = GetDlgCtrlID((HWND)lParam);
        bool topBar = id == IDC_BTN_PRESET_SAVE || id == IDC_BTN_PRESET_DELETE ||
                      id == IDC_BTN_SAVE_DEFAULT || id == IDC_BTN_RESTORE_DEFAULT ||
                      id == IDC_BTN_SETTINGS_EXPORT || id == IDC_BTN_SETTINGS_IMPORT;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, topBar ? ui::Cream : ui::FooterBg);
        return (LRESULT)(topBar ? state->gfx.brCream : state->gfx.brFooter);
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
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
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
            invalidatePreview(hwnd, state);
            updateStandardInfo(hwnd, state);
            syncPresetCombo(hwnd, state);
            return TRUE;
        }
        if (id == IDC_CUSTOM_CBO_PAGE && code == CBN_SELCHANGE)
        {
            if (state->loadingCustom) return TRUE;
            int sel = (int)SendMessageW(GetDlgItem(hwnd, IDC_CUSTOM_CBO_PAGE), CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < 4)
            {
                state->loadingCustom = true;
                setCtlText(hwnd, IDC_CUSTOM_EDIT_WIDTH, formatEditNum(kPagePresetW[sel]));
                setCtlText(hwnd, IDC_CUSTOM_EDIT_HEIGHT, formatEditNum(kPagePresetH[sel]));
                state->loadingCustom = false;
            }
            onCustomEdited(hwnd, state);
            return TRUE;
        }
        if ((id == IDC_CUSTOM_EDIT_WIDTH || id == IDC_CUSTOM_EDIT_HEIGHT) && code == EN_CHANGE)
        {
            if (!state->loadingCustom)
            {
                syncPagePresetFromEdits(hwnd, state);
                onCustomEdited(hwnd, state);
            }
            return TRUE;
        }
        if ((id == IDC_CUSTOM_EDIT_MARGIN_TOP || id == IDC_CUSTOM_EDIT_MARGIN_BOTTOM ||
             id == IDC_CUSTOM_EDIT_MARGIN_LEFT || id == IDC_CUSTOM_EDIT_MARGIN_RIGHT ||
             id == IDC_CUSTOM_EDIT_HEADER_DIST || id == IDC_CUSTOM_EDIT_FOOTER_DIST ||
             id == IDC_CUSTOM_EDIT_FONT_SIZE || id == IDC_CUSTOM_EDIT_LINE_SPACING ||
             id == IDC_CUSTOM_EDIT_INDENT || id == IDC_CUSTOM_EDIT_SPACE_BEFORE || id == IDC_CUSTOM_EDIT_SPACE_AFTER) && code == EN_CHANGE)
        {
            onCustomEdited(hwnd, state);
            return TRUE;
        }
        if (((id == IDC_CUSTOM_CBO_FONT && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) ||
             ((id == IDC_CUSTOM_CBO_ALIGN || id == IDC_CUSTOM_CBO_PAGE_NUMBER) && code == CBN_SELCHANGE) ||
             (id == IDC_CUSTOM_CHK_HIDE_FIRST && code == BN_CLICKED)))
        {
            onCustomEdited(hwnd, state);
            return TRUE;
        }
        if (id == IDC_CBO_PRESET && code == CBN_SELCHANGE)
        {
            onPresetComboChanged(hwnd, state);
            return TRUE;
        }
        if (id == IDC_CBO_V09 && code == CBN_SELCHANGE)
        {
            invalidatePreview(hwnd, state);
            syncPresetCombo(hwnd, state);
            return TRUE;
        }
        if (id == IDC_OPT_LANG_COMBO && code == CBN_SELCHANGE)
        {
            if (state->data)
                state->data->selectedLanguage = (int)SendMessageW(GetDlgItem(hwnd, IDC_OPT_LANG_COMBO), CB_GETCURSEL, 0, 0) == 1 ? L"en" : L"vi";
            return TRUE;
        }
        if ((id == IDC_RAD_DOC || id == IDC_RAD_SEL || id == IDC_CHK_TEXT || id == IDC_CHK_LAYOUT || id == IDC_CHK_TRACK ||
             id == IDC_CHK_SKIP_YELLOW || id == IDC_CHK_SKIP_BOOKMARK || id == IDC_CHK_HEADERS_FOOTERS || id == IDC_CHK_ADD_PAGE_NUMBER ||
             id == IDC_CHK_V06 || id == IDC_CHK_V07 ||
             id == IDC_CHK_V08 || id == IDC_CHK_V10) && code == BN_CLICKED)
        {
            invalidatePreview(hwnd, state);
            syncPresetCombo(hwnd, state);
            return TRUE;
        }
        if (id == IDC_BTN_PRESET_SAVE && code == BN_CLICKED) { onSavePresetClicked(hwnd, state); return TRUE; }
        if (id == IDC_BTN_PRESET_DELETE && code == BN_CLICKED) { onDeletePresetClicked(hwnd, state); return TRUE; }
        if (id == IDC_BTN_SAVE_DEFAULT && code == BN_CLICKED) { onSaveDefaultClicked(hwnd, state); return TRUE; }
        if (id == IDC_BTN_RESTORE_DEFAULT && code == BN_CLICKED) { onRestoreDefaultClicked(hwnd, state); return TRUE; }
        if (id == IDC_BTN_SETTINGS_EXPORT && code == BN_CLICKED) { onExportSettings(hwnd, state); return TRUE; }
        if (id == IDC_BTN_SETTINGS_IMPORT && code == BN_CLICKED) { onImportSettings(hwnd, state); return TRUE; }
        if (id == IDC_PROTECTED_EDIT && code == EN_CHANGE)
        {
            invalidatePreview(hwnd, state);
            return TRUE;
        }
        if (id == IDC_BTN_COPY_REPORT && code == BN_CLICKED) { copyReport(hwnd, state); return TRUE; }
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
    case WM_NOTIFY:
    {
        NMHDR* hdr = (NMHDR*)lParam;
        if (state && hdr && hdr->idFrom == IDC_TAB_PAGES && hdr->code == TCN_SELCHANGE)
        {
            showTabPage(hwnd, TabCtrl_GetCurSel(hdr->hwndFrom));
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

// ======================================================================
// Preset name dialog
// ======================================================================

struct PresetNameState
{
    HINSTANCE hInst = nullptr;
    std::wstring* value = nullptr;
    DialogGfx gfx;
};

INT_PTR CALLBACK PresetNameDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PresetNameState* state = (PresetNameState*)GetWindowLongPtrW(hwnd, DWLP_USER);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        state = (PresetNameState*)lParam;
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)state);
        HINSTANCE hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        ui::setDialogIcon(hwnd, hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 480, 206);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"options.preset.name_title"));
        state->gfx.init(hInst, 15.0, 38);
        DialogGfx& g = state->gfx;

        ui::label(hwnd, IDC_PRESETNAME_HEADING, loc::t(L"options.preset.name_heading"), 62, 14, 400, 30, g.title, SS_NOPREFIX);
        ui::label(hwnd, IDC_PRESETNAME_LABEL, loc::t(L"options.preset.name_label"), 20, 84, 440, 20, g.body, SS_NOPREFIX);
        HWND edit = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                WS_EX_CLIENTEDGE, IDC_PRESETNAME_EDIT, 20, 108, 440, 26, g.body);
        SendMessageW(edit, EM_SETLIMITTEXT, (WPARAM)kMaxPresetNameLength, 0);
        SetWindowTextW(edit, (state->value ? state->value->c_str() : L""));
        SendMessageW(edit, EM_SETSEL, 0, -1);
        ui::label(hwnd, IDC_PRESETNAME_HINT, loc::t(L"options.preset.name_hint"), 20, 142, 440, 20, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.dialog_cancel")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDCANCEL, 280, 168, 84, 30, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.preset.dialog_save")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDOK, 372, 168, 88, 30, g.btn);
        SetFocus(edit);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_PRESETNAME_HEADING)
        {
            SetTextColor(hdc, ui::HeaderText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)state->gfx.brHeader;
        }
        if (id == IDC_PRESETNAME_HINT)
        {
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)state->gfx.brCream;
        }
        SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream); return (LRESULT)state->gfx.brCream;
    }
    case WM_CTLCOLOREDIT:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White);
        return (LRESULT)state->gfx.brWhite;
    }
    case WM_CTLCOLORBTN:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream);
        return (LRESULT)state->gfx.brCream;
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
        RECT header = { 0, 0, rc.right, ui::sy(64) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        if (state->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(13), state->gfx.logo, ui::sx(38), ui::sy(38), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDOK && code == BN_CLICKED)
        {
            if (!state || !state->value) return TRUE;
            HWND edit = GetDlgItem(hwnd, IDC_PRESETNAME_EDIT);
            std::wstring name = trim(ui::getText(hwnd, IDC_PRESETNAME_EDIT));
            if (name.empty())
            {
                MessageBoxW(hwnd, loc::t(L"options.preset.name_empty"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
                SetFocus(edit);
                return TRUE;
            }
            if (isReservedPresetName(name))
            {
                MessageBoxW(hwnd, loc::t(L"options.preset.name_reserved"), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
                SetFocus(edit);
                SendMessageW(edit, EM_SETSEL, 0, -1);
                return TRUE;
            }
            *state->value = name;
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL)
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

bool promptPresetName(HINSTANCE hInst, HWND owner, const std::wstring& initial, std::wstring& out)
{
    std::wstring value = initial;
    PresetNameState state;
    state.hInst = hInst;
    state.value = &value;
    INT_PTR result = DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_PRESETNAME), owner, PresetNameDlgProc, (LPARAM)&state);
    state.gfx.destroy();
    if (result == IDOK)
    {
        out = value;
        return true;
    }
    return false;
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
    data.selectedLanguage = data.initialLanguage;
    OptionsInit init;
    init.state = &state;
    init.data = &data;
    INT_PTR result = DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_OPTIONS), owner, OptionsDlgProc, (LPARAM)&init);
    state.gfx.destroy();
    return result == IDOK && data.applyRequested;
}
