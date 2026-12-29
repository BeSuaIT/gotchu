#include "apa_assistant.h"
#include "resource.h"
#include "localization.h"
#include "app_error.h"
#include "dispatch.h"
#include "log.h"
#include "word_adapter.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/gotchu_core.h"
#include "../core/apa.h"
#include "../core/text_util.h"
#include <commctrl.h>
#include <algorithm>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")

using namespace gotchu;

namespace {

// ======================================================================
// Helpers
// ======================================================================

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

IDispatch* requireObj(const disp::Var& holder)
{
    IDispatch* o = disp::asDispatch(holder.v);
    if (!o) throw AppError(loc::t(L"err.no_document"));
    return o;
}

void putFloat(IDispatch* obj, const wchar_t* name, float value)
{
    disp::putProp(obj, name, disp::Var::fromDouble((double)value));
}

bool isBlankText(const std::wstring& raw)
{
    for (wchar_t c : raw)
    {
        if (c == L'\r' || c == L'\n' || c == L'\f' || c == 0x07 || c == 0x0B || isWhiteSpace(c)) continue;
        return false;
    }
    return true;
}

bool hasVisibleContent(const std::wstring& raw)
{
    for (wchar_t c : raw)
    {
        if (isLetterOrDigit(c)) return true;
    }
    return false;
}

std::wstring defaultDateText()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    if (loc::isEn())
    {
        static const wchar_t* const months[] = {
            L"January", L"February", L"March", L"April", L"May", L"June",
            L"July", L"August", L"September", L"October", L"November", L"December"
        };
        int m = (st.wMonth >= 1 && st.wMonth <= 12) ? (int)st.wMonth : 1;
        return std::wstring(months[m - 1]) + L" " + std::to_wstring(st.wDay) + L", " + std::to_wstring(st.wYear);
    }
    return L"Ngày " + std::to_wstring(st.wDay) + L" tháng " + std::to_wstring(st.wMonth) + L" năm " + std::to_wstring(st.wYear);
}

bool copyTextToClipboard(HWND owner, const std::wstring& text)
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

void showError(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
}

void showInfo(HWND owner, const std::wstring& message)
{
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONINFORMATION);
}

void setEditText(HWND dlg, int id, const std::wstring& text)
{
    HWND edit = GetDlgItem(dlg, id);
    if (!edit) return;
    SendMessageW(edit, WM_SETREDRAW, FALSE, 0);
    SetWindowTextW(edit, text.c_str());
    SendMessageW(edit, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(edit, nullptr, TRUE);
}

// ======================================================================
// Word actions
// ======================================================================

struct ApaTitleData
{
    std::wstring title;
    std::wstring author;
    std::wstring affiliation;
    std::wstring course;
    std::wstring instructor;
    std::wstring date;
};

struct ApaHeadingAssignment
{
    int paragraphIndex = 0;
    int level = 1;
};

// Chèn trang bìa APA 7 (sinh viên) vào đầu tài liệu. Trả về true nếu đã thêm số trang góc trên phải.
bool insertApaTitlePage(IDispatch* app, const ApaTitleData& data, bool& pageNumberAdded)
{
    pageNumberAdded = false;
    disp::Var docVar = disp::getProp(app, L"ActiveDocument");
    IDispatch* doc = disp::asDispatch(docVar.v);
    if (!doc) throw AppError(loc::t(L"err.no_document"));

    bool oldScreen = true;
    bool screenChanged = false;
    try
    {
        oldScreen = disp::toBool(disp::getProp(app, L"ScreenUpdating"));
        disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(false));
        screenChanged = true;
    }
    catch (...) { screenChanged = false; }

    disp::Var undoVar;
    IDispatch* undo = nullptr;
    bool undoStarted = false;
    try
    {
        undoVar = disp::getProp(app, L"UndoRecord");
        undo = disp::asDispatch(undoVar.v);
        if (undo)
        {
            disp::call(undo, L"StartCustomRecord", { disp::Var::fromBstr(L"Gọt Chữ — Trang bìa APA 7") });
            undoStarted = true;
        }
    }
    catch (...)
    {
        undo = nullptr;
        undoStarted = false;
    }

    bool modified = false;
    try
    {
        std::wstring originalText;
        {
            disp::Var cv = disp::getProp(doc, L"Content");
            IDispatch* content = requireObj(cv);
            originalText = disp::toString(disp::getProp(content, L"Text"));
        }
        bool hasContent = hasVisibleContent(originalText);

        std::wstring title = trim(data.title);
        std::wstring author = trim(data.author);
        std::wstring affiliation = trim(data.affiliation);
        std::wstring course = trim(data.course);
        std::wstring instructor = trim(data.instructor);
        std::wstring date = trim(data.date);

        std::vector<std::wstring> lines;
        lines.push_back(L"");
        lines.push_back(L"");
        lines.push_back(L"");
        lines.push_back(title);
        bool anyDetails = !author.empty() || !affiliation.empty() || !course.empty() || !instructor.empty() || !date.empty();
        if (anyDetails) lines.push_back(L"");
        if (!author.empty()) lines.push_back(author);
        if (!affiliation.empty()) lines.push_back(affiliation);
        if (!course.empty()) lines.push_back(course);
        if (!instructor.empty()) lines.push_back(instructor);
        if (!date.empty()) lines.push_back(date);

        std::wstring insertText;
        for (size_t i = 0; i < lines.size(); i++)
        {
            if (i > 0) insertText.push_back(L'\r');
            insertText += lines[i];
        }
        insertText.push_back(L'\r');

        disp::Var r0Var = disp::call(doc, L"Range", { disp::Var::fromLong(0), disp::Var::fromLong(0) });
        IDispatch* r0 = requireObj(r0Var);
        disp::call(r0, L"InsertBefore", { disp::Var::fromBstr(insertText) });
        modified = true;

        // Khổ giấy & lề APA 7 cho mọi section.
        PageLayoutSpec page = PageLayoutSpec::forStandard(StandardId::Apa);
        disp::Var secsVar = disp::getProp(doc, L"Sections");
        IDispatch* secs = requireObj(secsVar);
        long secCount = disp::toLong(disp::getProp(secs, L"Count"));
        for (long i = 1; i <= secCount; i++)
        {
            disp::Var sv = disp::call(secs, L"Item", { disp::Var::fromLong(i) });
            IDispatch* sec = requireObj(sv);
            disp::Var setupV = disp::getProp(sec, L"PageSetup");
            IDispatch* setup = requireObj(setupV);
            disp::putProp(setup, L"Orientation", disp::Var::fromLong(0));
            putFloat(setup, L"PageWidth", page.pageWidth);
            putFloat(setup, L"PageHeight", page.pageHeight);
            putFloat(setup, L"TopMargin", page.topMargin);
            putFloat(setup, L"BottomMargin", page.bottomMargin);
            putFloat(setup, L"LeftMargin", page.leftMargin);
            putFloat(setup, L"RightMargin", page.rightMargin);
            putFloat(setup, L"HeaderDistance", page.headerDistance);
            putFloat(setup, L"FooterDistance", page.footerDistance);
        }

        disp::Var stylesVar = disp::getProp(doc, L"Styles");
        IDispatch* styles = requireObj(stylesVar);
        disp::Var normalVar = disp::call(styles, L"Item", { disp::Var::fromLong(-1) });
        IDispatch* normal = requireObj(normalVar);

        disp::Var parasVar = disp::getProp(doc, L"Paragraphs");
        IDispatch* paras = requireObj(parasVar);
        long titleParagraph = 4; // 3 dòng trống trên + dòng tiêu đề
        for (long i = 1; i <= (long)lines.size(); i++)
        {
            disp::Var pv = disp::call(paras, L"Item", { disp::Var::fromLong(i) });
            IDispatch* p = requireObj(pv);
            disp::putProp(p, L"Style", disp::Var::fromDispatch(normal));
            disp::Var prv = disp::getProp(p, L"Range");
            IDispatch* pr = requireObj(prv);
            disp::Var fv = disp::getProp(pr, L"Font");
            IDispatch* font = requireObj(fv);
            disp::putProp(font, L"Name", disp::Var::fromBstr(L"Times New Roman"));
            putFloat(font, L"Size", 12.0f);
            disp::putProp(font, L"Color", disp::Var::fromLong(0));
            disp::putProp(font, L"Bold", disp::Var::fromLong(i == titleParagraph ? -1 : 0));
            disp::putProp(font, L"Italic", disp::Var::fromLong(0));
            disp::putProp(font, L"AllCaps", disp::Var::fromLong(0));
            disp::putProp(font, L"SmallCaps", disp::Var::fromLong(0));
            disp::putProp(font, L"Underline", disp::Var::fromLong(0));
            disp::Var pfv = disp::getProp(p, L"Format");
            IDispatch* pf = requireObj(pfv);
            disp::putProp(pf, L"Alignment", disp::Var::fromLong(1));
            putFloat(pf, L"FirstLineIndent", 0.0f);
            putFloat(pf, L"LeftIndent", 0.0f);
            putFloat(pf, L"RightIndent", 0.0f);
            disp::putProp(pf, L"LineSpacingRule", disp::Var::fromLong(2));
            putFloat(pf, L"SpaceBefore", 0.0f);
            putFloat(pf, L"SpaceAfter", 0.0f);
            disp::putProp(pf, L"PageBreakBefore", disp::Var::fromLong(0));
            disp::putProp(pf, L"KeepWithNext", disp::Var::fromLong(0));
            disp::putProp(pf, L"OutlineLevel", disp::Var::fromLong(10));
        }
        if (hasContent)
        {
            long bodyIdx = (long)lines.size() + 1;
            disp::Var pv = disp::call(paras, L"Item", { disp::Var::fromLong(bodyIdx) });
            IDispatch* p = requireObj(pv);
            disp::Var pfv = disp::getProp(p, L"Format");
            IDispatch* pf = requireObj(pfv);
            disp::putProp(pf, L"PageBreakBefore", disp::Var::fromLong(-1));
        }

        // Số trang góc trên phải nếu tài liệu một section và header chính còn trống.
        if (secCount == 1)
        {
            disp::Var sv = disp::call(secs, L"Item", { disp::Var::fromLong(1) });
            IDispatch* sec = requireObj(sv);
            disp::Var hdrsV = disp::getProp(sec, L"Headers");
            IDispatch* hdrs = requireObj(hdrsV);
            disp::Var h1V = disp::call(hdrs, L"Item", { disp::Var::fromLong(1) });
            IDispatch* h1 = requireObj(h1V);
            disp::Var hrV = disp::getProp(h1, L"Range");
            IDispatch* hr = requireObj(hrV);
            std::wstring htext = disp::toString(disp::getProp(hr, L"Text"));
            if (isBlankText(htext))
            {
                disp::Var setupV = disp::getProp(sec, L"PageSetup");
                IDispatch* setup = requireObj(setupV);
                disp::putProp(setup, L"DifferentFirstPageHeaderFooter", disp::Var::fromLong(0));

                disp::Var rangeAV = disp::getProp(h1, L"Range");
                IDispatch* rangeA = requireObj(rangeAV);
                disp::call(rangeA, L"Collapse", { disp::Var::fromLong(1) });
                disp::Var rangeBV = disp::getProp(h1, L"Range");
                IDispatch* rangeB = requireObj(rangeBV);
                disp::Var fieldsV = disp::getProp(rangeB, L"Fields");
                IDispatch* fields = requireObj(fieldsV);
                disp::call(fields, L"Add", { disp::Var::fromDispatch(rangeA), disp::Var::fromLong(33), disp::Var::fromBstr(L""), disp::Var::fromBool(false) });

                disp::Var ppsV = disp::getProp(rangeB, L"Paragraphs");
                IDispatch* pps = requireObj(ppsV);
                disp::Var hpV = disp::call(pps, L"Item", { disp::Var::fromLong(1) });
                IDispatch* hp = requireObj(hpV);
                disp::Var hpfV = disp::getProp(hp, L"Format");
                IDispatch* hpf = requireObj(hpfV);
                disp::putProp(hpf, L"Alignment", disp::Var::fromLong(2));
                putFloat(hpf, L"FirstLineIndent", 0.0f);
                putFloat(hpf, L"LeftIndent", 0.0f);
                putFloat(hpf, L"RightIndent", 0.0f);
                putFloat(hpf, L"SpaceBefore", 0.0f);
                putFloat(hpf, L"SpaceAfter", 0.0f);
                disp::putProp(hpf, L"LineSpacingRule", disp::Var::fromLong(0));

                disp::Var hprV = disp::getProp(hp, L"Range");
                IDispatch* hpr = requireObj(hprV);
                disp::Var hfontV = disp::getProp(hpr, L"Font");
                IDispatch* hfont = requireObj(hfontV);
                disp::putProp(hfont, L"Name", disp::Var::fromBstr(L"Times New Roman"));
                putFloat(hfont, L"Size", 12.0f);
                disp::putProp(hfont, L"Color", disp::Var::fromLong(0));
                disp::putProp(hfont, L"Bold", disp::Var::fromLong(0));
                disp::putProp(hfont, L"Italic", disp::Var::fromLong(0));
                pageNumberAdded = true;
            }
        }

        if (undoStarted)
        {
            try { disp::call(undo, L"EndCustomRecord"); } catch (...) {}
            undoStarted = false;
        }
        if (screenChanged)
        {
            try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(oldScreen)); } catch (...) {}
        }
        return true;
    }
    catch (...)
    {
        if (undoStarted)
        {
            try { disp::call(undo, L"EndCustomRecord"); } catch (...) {}
            if (modified)
            {
                try { disp::call(app, L"Undo", { disp::Var::fromLong(1) }); } catch (...) {}
            }
        }
        if (screenChanged)
        {
            try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(oldScreen)); } catch (...) {}
        }
        throw;
    }
}

long applyApaHeadingAssignments(IDispatch* app, const std::vector<ApaHeadingAssignment>& assignments)
{
    disp::Var docVar = disp::getProp(app, L"ActiveDocument");
    IDispatch* doc = disp::asDispatch(docVar.v);
    if (!doc) throw AppError(loc::t(L"err.no_document"));

    bool oldScreen = true;
    bool screenChanged = false;
    try
    {
        oldScreen = disp::toBool(disp::getProp(app, L"ScreenUpdating"));
        disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(false));
        screenChanged = true;
    }
    catch (...) { screenChanged = false; }

    disp::Var undoVar;
    IDispatch* undo = nullptr;
    bool undoStarted = false;
    try
    {
        undoVar = disp::getProp(app, L"UndoRecord");
        undo = disp::asDispatch(undoVar.v);
        if (undo)
        {
            disp::call(undo, L"StartCustomRecord", { disp::Var::fromBstr(L"Gọt Chữ — Heading APA 7") });
            undoStarted = true;
        }
    }
    catch (...)
    {
        undo = nullptr;
        undoStarted = false;
    }

    bool modified = false;
    long applied = 0;
    try
    {
        disp::Var stylesVar = disp::getProp(doc, L"Styles");
        IDispatch* styles = requireObj(stylesVar);
        disp::Var parasVar = disp::getProp(doc, L"Paragraphs");
        IDispatch* paras = requireObj(parasVar);
        std::vector<ApaHeadingAssignment> items = assignments;
        std::sort(items.begin(), items.end(), [](const ApaHeadingAssignment& a, const ApaHeadingAssignment& b) {
            return a.paragraphIndex > b.paragraphIndex;
        });
        const float cm = PageLayoutSpec::cm;
        for (const ApaHeadingAssignment& it : items)
        {
            if (it.paragraphIndex < 0) continue;
            int level = it.level;
            if (level < 1) level = 1;
            if (level > 5) level = 5;
            disp::Var pv = disp::call(paras, L"Item", { disp::Var::fromLong((long)it.paragraphIndex + 1) });
            IDispatch* p = requireObj(pv);
            disp::Var styleV = disp::call(styles, L"Item", { disp::Var::fromLong(-1 - level) });
            IDispatch* style = requireObj(styleV);
            disp::putProp(p, L"Style", disp::Var::fromDispatch(style));
            modified = true;

            disp::Var prV = disp::getProp(p, L"Range");
            IDispatch* pr = requireObj(prV);
            disp::Var fV = disp::getProp(pr, L"Font");
            IDispatch* font = requireObj(fV);
            disp::putProp(font, L"Name", disp::Var::fromBstr(L"Times New Roman"));
            putFloat(font, L"Size", 12.0f);
            disp::putProp(font, L"Color", disp::Var::fromLong(0));
            disp::putProp(font, L"Bold", disp::Var::fromLong(-1));
            disp::putProp(font, L"Italic", disp::Var::fromLong((level == 3 || level == 5) ? -1 : 0));
            disp::putProp(font, L"AllCaps", disp::Var::fromLong(0));
            disp::putProp(font, L"SmallCaps", disp::Var::fromLong(0));
            disp::putProp(font, L"Underline", disp::Var::fromLong(0));

            disp::Var pfV = disp::getProp(p, L"Format");
            IDispatch* pf = requireObj(pfV);
            disp::putProp(pf, L"Alignment", disp::Var::fromLong(level == 1 ? 1 : 0));
            putFloat(pf, L"FirstLineIndent", level >= 4 ? 1.27f * cm : 0.0f);
            putFloat(pf, L"LeftIndent", 0.0f);
            putFloat(pf, L"RightIndent", 0.0f);
            disp::putProp(pf, L"LineSpacingRule", disp::Var::fromLong(2));
            putFloat(pf, L"SpaceBefore", 0.0f);
            putFloat(pf, L"SpaceAfter", 0.0f);
            disp::putProp(pf, L"OutlineLevel", disp::Var::fromLong(level));
            disp::putProp(pf, L"KeepWithNext", disp::Var::fromLong(-1));

            if (level >= 4)
            {
                std::wstring txt = disp::toString(disp::getProp(pr, L"Text"));
                size_t n = txt.size();
                while (n > 0 && (txt[n - 1] == L'\r' || txt[n - 1] == L'\n' || txt[n - 1] == 0x07 || isWhiteSpace(txt[n - 1]))) n--;
                wchar_t last = n > 0 ? txt[n - 1] : 0;
                if (last != L'.' && last != L'!' && last != L'?')
                {
                    long endPos = disp::toLong(disp::getProp(pr, L"End"));
                    disp::Var r2Var = disp::call(doc, L"Range", { disp::Var::fromLong(endPos - 1), disp::Var::fromLong(endPos - 1) });
                    IDispatch* r2 = requireObj(r2Var);
                    disp::call(r2, L"InsertAfter", { disp::Var::fromBstr(L".") });
                }
            }
            applied++;
        }

        if (undoStarted)
        {
            try { disp::call(undo, L"EndCustomRecord"); } catch (...) {}
            undoStarted = false;
        }
        if (screenChanged)
        {
            try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(oldScreen)); } catch (...) {}
        }
        return applied;
    }
    catch (...)
    {
        if (undoStarted)
        {
            try { disp::call(undo, L"EndCustomRecord"); } catch (...) {}
            if (modified)
            {
                try { disp::call(app, L"Undo", { disp::Var::fromLong(1) }); } catch (...) {}
            }
        }
        if (screenChanged)
        {
            try { disp::putProp(app, L"ScreenUpdating", disp::Var::fromBool(oldScreen)); } catch (...) {}
        }
        throw;
    }
}

// ======================================================================
// Reference report
// ======================================================================

std::wstring buildReferenceReport(const ApaReferenceCheck& check)
{
    std::wstring out;
    auto line = [&out](const std::wstring& s) { out += s; out += L"\r\n"; };

    line(loc::t(L"apa.report.title"));
    line(L"");
    if (check.headingIndex >= 0)
        line(loc::f(L"apa.report.heading", { std::to_wstring(check.headingIndex + 1), check.headingText }));
    else
        line(loc::t(L"apa.report.no_heading"));
    line(loc::f(L"apa.report.entry_count", { std::to_wstring(check.entries.size()) }));
    line(L"");

    // A. Thứ tự ABC
    line(loc::t(L"apa.report.section_sort"));
    if (check.entries.empty())
    {
        line(loc::t(L"apa.report.sort_empty"));
    }
    else if (check.sorted)
    {
        line(loc::t(L"apa.report.sort_ok"));
    }
    else
    {
        line(loc::t(L"apa.report.sort_bad"));
        const size_t limit = 80;
        size_t shown = 0;
        for (size_t k = 0; k < check.sortedOrder.size() && shown < limit; k++, shown++)
        {
            int idx = check.sortedOrder[k];
            if (idx < 0 || (size_t)idx >= check.entries.size()) continue;
            line(loc::f(L"apa.report.sort_item", { std::to_wstring(k + 1), check.entries[(size_t)idx].text }));
        }
        if (check.sortedOrder.size() > limit)
            line(loc::f(L"apa.report.more", { std::to_wstring(check.sortedOrder.size() - limit) }));
    }
    for (size_t i = 0; i < check.entries.size(); i++)
    {
        if (check.entries[i].year <= 0)
            line(loc::f(L"apa.report.entry_invalid", { std::to_wstring(i + 1), check.entries[i].text }));
    }
    line(L"");

    // B. Trích dẫn ↔ danh mục
    line(loc::t(L"apa.report.section_citations"));
    if (check.citations.empty())
        line(loc::t(L"apa.report.no_citations"));
    else
        line(loc::f(L"apa.report.citations_found", { std::to_wstring(check.citations.size()) }));

    for (int idx : check.missingCitations)
    {
        if (idx < 0 || (size_t)idx >= check.citations.size()) continue;
        const ApaCitation& c = check.citations[(size_t)idx];
        line(loc::f(L"apa.report.warn_missing", { c.raw, std::to_wstring(c.paragraphIndex + 1) }));
    }
    for (int idx : check.yearMismatchCitations)
    {
        if (idx < 0 || (size_t)idx >= check.citations.size()) continue;
        const ApaCitation& c = check.citations[(size_t)idx];
        std::wstring expected;
        for (const ApaReferenceEntry& e : check.entries)
        {
            if (e.authorKey != c.authorKey) continue;
            if (!expected.empty()) expected += L", ";
            expected += e.author;
            expected += L" (";
            expected += e.year > 0 ? std::to_wstring(e.year) : std::wstring(loc::t(L"apa.report.entry_no_year"));
            expected += L")";
        }
        if (expected.empty()) expected = c.author;
        line(loc::f(L"apa.report.warn_year", { c.raw, expected }));
    }
    for (int idx : check.uncitedEntries)
    {
        if (idx < 0 || (size_t)idx >= check.entries.size()) continue;
        const ApaReferenceEntry& e = check.entries[(size_t)idx];
        std::wstring author = e.author.empty() ? e.text : e.author;
        std::wstring year = e.year > 0 ? std::to_wstring(e.year) : std::wstring(loc::t(L"apa.report.entry_no_year"));
        line(loc::f(L"apa.report.warn_uncited", { author, year }));
    }
    if (!check.citations.empty() && check.missingCitations.empty() && check.yearMismatchCitations.empty() &&
        check.uncitedEntries.empty())
        line(loc::t(L"apa.report.all_match"));
    line(L"");

    // C. Ghi chú
    line(loc::t(L"apa.report.section_notes"));
    line(loc::t(L"apa.report.note_heuristic"));
    line(loc::t(L"apa.report.note_report_only"));
    line(loc::t(L"apa.report.note_apa"));
    return out;
}

// ======================================================================
// Dialog
// ======================================================================

struct ApaGfx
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

struct ApaState
{
    HINSTANCE hInst = nullptr;
    IDispatch* app = nullptr;
    HWND dlg = nullptr;
    int footerTop = 0;
    ApaGfx gfx;
    bool updatingList = false;
    std::vector<ApaHeadingCandidate> candidates;
    std::vector<int> levels; // 0 = bỏ qua, 1..5 = cấp
    std::wstring refReport;
    bool hasReport = false;
    int currentTab = 0;
};

void setStatus(HWND hwnd, const std::wstring& text)
{
    HWND status = GetDlgItem(hwnd, IDC_APA_STATUS);
    if (!status) return;
    SetWindowTextW(status, text.c_str());
    InvalidateRect(status, nullptr, TRUE);
}

std::wstring headingListItem(const ApaState* state, size_t idx)
{
    if (idx >= state->candidates.size() || idx >= state->levels.size()) return L"";
    int level = state->levels[idx];
    if (level <= 0) return loc::f(L"apa.hd.item_skip", { state->candidates[idx].text });
    return loc::f(L"apa.hd.item_level", { std::to_wstring(level), state->candidates[idx].text });
}

void showApaTab(HWND hwnd, ApaState* state, int tab)
{
    state->currentTab = tab;
    static const int kTitleIds[] = {
        IDC_APA_TP_HEADING, IDC_APA_TP_NOTE,
        IDC_APA_TP_TITLE_LABEL, IDC_APA_TP_TITLE_EDIT, IDC_APA_TP_AUTHOR_LABEL, IDC_APA_TP_AUTHOR_EDIT,
        IDC_APA_TP_AFFIL_LABEL, IDC_APA_TP_AFFIL_EDIT, IDC_APA_TP_COURSE_LABEL, IDC_APA_TP_COURSE_EDIT,
        IDC_APA_TP_INSTR_LABEL, IDC_APA_TP_INSTR_EDIT, IDC_APA_TP_DATE_LABEL, IDC_APA_TP_DATE_EDIT,
        IDC_APA_TP_BTN_CREATE
    };
    static const int kHeadingIds[] = {
        IDC_APA_HD_HEADING, IDC_APA_HD_NOTE, IDC_APA_HD_LIST, IDC_APA_HD_SELECTED_LABEL,
        IDC_APA_HD_CBO_LEVEL, IDC_APA_HD_HINT, IDC_APA_HD_BTN_RESCAN, IDC_APA_HD_BTN_APPLY, IDC_APA_HD_FORMAT_NOTE
    };
    static const int kRefIds[] = {
        IDC_APA_REF_HEADING, IDC_APA_REF_NOTE, IDC_APA_REF_BTN_CHECK, IDC_APA_REF_BTN_COPY, IDC_APA_REF_REPORT
    };
    for (int id : kTitleIds) ShowWindow(GetDlgItem(hwnd, id), tab == 0 ? SW_SHOW : SW_HIDE);
    for (int id : kHeadingIds) ShowWindow(GetDlgItem(hwnd, id), tab == 1 ? SW_SHOW : SW_HIDE);
    for (int id : kRefIds) ShowWindow(GetDlgItem(hwnd, id), tab == 2 ? SW_SHOW : SW_HIDE);
}

void scanHeadings(HWND hwnd, ApaState* state, bool showErrors)
{
    HWND list = GetDlgItem(hwnd, IDC_APA_HD_LIST);
    HWND combo = GetDlgItem(hwnd, IDC_APA_HD_CBO_LEVEL);
    state->updatingList = true;
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    state->candidates.clear();
    state->levels.clear();
    state->updatingList = false;
    try
    {
        wd::SkipOptions skip;
        wd::WordSnapshot snapshot = wd::readSnapshot(state->app, false, true, skip, false, true);
        std::vector<ParagraphInfo> infos;
        infos.reserve(snapshot.paragraphs.size());
        for (const wd::ParagraphSnapshot& p : snapshot.paragraphs)
            infos.push_back(ParagraphInfo(p.text, p.inTable, p.isCentered, p.isBold, p.skipped, p.isItalic));
        state->candidates = suggestApaHeadings(infos);
        state->updatingList = true;
        for (size_t i = 0; i < state->candidates.size(); i++)
        {
            state->levels.push_back(state->candidates[i].suggestedLevel);
            std::wstring item = headingListItem(state, i);
            SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        if (!state->candidates.empty())
        {
            SendMessageW(list, LB_SETCURSEL, 0, 0);
            SendMessageW(combo, CB_SETCURSEL, state->levels[0], 0);
        }
        else
        {
            SendMessageW(combo, CB_SETCURSEL, (WPARAM)-1, 0);
        }
        state->updatingList = false;
        EnableWindow(combo, !state->candidates.empty());
        EnableWindow(GetDlgItem(hwnd, IDC_APA_HD_BTN_APPLY), !state->candidates.empty());
        if (state->candidates.empty()) setStatus(hwnd, loc::t(L"apa.hd.empty"));
        else setStatus(hwnd, loc::f(L"apa.hd.scanned", { std::to_wstring(state->candidates.size()) }));
    }
    catch (const AppError& ex)
    {
        state->updatingList = false;
        if (showErrors) showError(hwnd, loc::f(L"apa.hd.scan_error", { ex.wideMessage }));
        else setStatus(hwnd, loc::f(L"apa.hd.scan_error", { ex.wideMessage }));
        EnableWindow(combo, FALSE);
        EnableWindow(GetDlgItem(hwnd, IDC_APA_HD_BTN_APPLY), FALSE);
    }
    catch (const std::exception& ex)
    {
        state->updatingList = false;
        std::wstring msg = loc::f(L"apa.hd.scan_error", { util::utf8ToWide(ex.what()) });
        if (showErrors) showError(hwnd, msg);
        else setStatus(hwnd, msg);
        EnableWindow(combo, FALSE);
        EnableWindow(GetDlgItem(hwnd, IDC_APA_HD_BTN_APPLY), FALSE);
    }
    catch (...)
    {
        state->updatingList = false;
        if (showErrors) showError(hwnd, loc::t(L"err.apply_generic"));
        EnableWindow(combo, FALSE);
        EnableWindow(GetDlgItem(hwnd, IDC_APA_HD_BTN_APPLY), FALSE);
    }
}

void onHeadingSelectionChanged(HWND hwnd, ApaState* state)
{
    if (state->updatingList) return;
    HWND list = GetDlgItem(hwnd, IDC_APA_HD_LIST);
    HWND combo = GetDlgItem(hwnd, IDC_APA_HD_CBO_LEVEL);
    int idx = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
    state->updatingList = true;
    if (idx >= 0 && (size_t)idx < state->levels.size())
        SendMessageW(combo, CB_SETCURSEL, state->levels[(size_t)idx], 0);
    else
        SendMessageW(combo, CB_SETCURSEL, (WPARAM)-1, 0);
    state->updatingList = false;
}

void onHeadingLevelChanged(HWND hwnd, ApaState* state)
{
    if (state->updatingList) return;
    HWND list = GetDlgItem(hwnd, IDC_APA_HD_LIST);
    HWND combo = GetDlgItem(hwnd, IDC_APA_HD_CBO_LEVEL);
    int idx = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
    int level = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (idx < 0 || (size_t)idx >= state->levels.size() || level < 0 || level > 5) return;
    state->levels[(size_t)idx] = level;
    state->updatingList = true;
    std::wstring item = headingListItem(state, (size_t)idx);
    SendMessageW(list, LB_DELETESTRING, (WPARAM)idx, 0);
    SendMessageW(list, LB_INSERTSTRING, (WPARAM)idx, (LPARAM)item.c_str());
    SendMessageW(list, LB_SETCURSEL, (WPARAM)idx, 0);
    SendMessageW(combo, CB_SETCURSEL, (WPARAM)level, 0);
    state->updatingList = false;
}

void doCreateTitlePage(HWND hwnd, ApaState* state)
{
    ApaTitleData data;
    data.title = trim(ui::getText(hwnd, IDC_APA_TP_TITLE_EDIT));
    data.author = trim(ui::getText(hwnd, IDC_APA_TP_AUTHOR_EDIT));
    data.affiliation = trim(ui::getText(hwnd, IDC_APA_TP_AFFIL_EDIT));
    data.course = trim(ui::getText(hwnd, IDC_APA_TP_COURSE_EDIT));
    data.instructor = trim(ui::getText(hwnd, IDC_APA_TP_INSTR_EDIT));
    data.date = trim(ui::getText(hwnd, IDC_APA_TP_DATE_EDIT));
    if (data.title.empty())
    {
        showError(hwnd, loc::t(L"apa.tp.err_title"));
        SetFocus(GetDlgItem(hwnd, IDC_APA_TP_TITLE_EDIT));
        return;
    }
    if (data.author.empty())
    {
        showError(hwnd, loc::t(L"apa.tp.err_author"));
        SetFocus(GetDlgItem(hwnd, IDC_APA_TP_AUTHOR_EDIT));
        return;
    }
    try
    {
        bool pageNumberAdded = false;
        insertApaTitlePage(state->app, data, pageNumberAdded);
        std::wstring msg = loc::t(L"apa.tp.done");
        msg += pageNumberAdded ? loc::t(L"apa.tp.done_pagenum_note") : loc::t(L"apa.tp.done_no_pagenum");
        setStatus(hwnd, msg);
    }
    catch (const AppError& ex)
    {
        showError(hwnd, loc::f(L"apa.tp.err", { ex.wideMessage }));
    }
    catch (const std::exception& ex)
    {
        showError(hwnd, loc::f(L"apa.tp.err", { util::utf8ToWide(ex.what()) }));
    }
    catch (...)
    {
        showError(hwnd, loc::f(L"apa.tp.err", { loc::t(L"err.apply_generic") }));
    }
}

void doApplyHeadings(HWND hwnd, ApaState* state)
{
    std::vector<ApaHeadingAssignment> items;
    for (size_t i = 0; i < state->candidates.size() && i < state->levels.size(); i++)
    {
        if (state->levels[i] <= 0) continue;
        ApaHeadingAssignment a;
        a.paragraphIndex = state->candidates[i].paragraphIndex;
        a.level = state->levels[i];
        items.push_back(a);
    }
    if (items.empty())
    {
        showInfo(hwnd, loc::t(L"apa.hd.err_none"));
        return;
    }
    try
    {
        long count = applyApaHeadingAssignments(state->app, items);
        setStatus(hwnd, loc::f(L"apa.hd.applied", { std::to_wstring(count) }));
    }
    catch (const AppError& ex)
    {
        showError(hwnd, loc::f(L"apa.hd.err_apply", { ex.wideMessage }));
    }
    catch (const std::exception& ex)
    {
        showError(hwnd, loc::f(L"apa.hd.err_apply", { util::utf8ToWide(ex.what()) }));
    }
    catch (...)
    {
        showError(hwnd, loc::f(L"apa.hd.err_apply", { loc::t(L"err.apply_generic") }));
    }
}

void doReferenceCheck(HWND hwnd, ApaState* state)
{
    try
    {
        wd::SkipOptions skip;
        wd::WordSnapshot snapshot = wd::readSnapshot(state->app, false, false, skip, false, true);
        std::vector<std::wstring> texts;
        texts.reserve(snapshot.paragraphs.size());
        for (const wd::ParagraphSnapshot& p : snapshot.paragraphs) texts.push_back(p.text);
        ApaReferenceCheck check = checkApaReferences(texts);
        std::wstring report = buildReferenceReport(check);
        state->refReport = report;
        state->hasReport = true;
        setEditText(hwnd, IDC_APA_REF_REPORT, report);
        SendMessageW(GetDlgItem(hwnd, IDC_APA_REF_REPORT), EM_SETSEL, 0, 0);
        SendMessageW(GetDlgItem(hwnd, IDC_APA_REF_REPORT), EM_SCROLLCARET, 0, 0);
        EnableWindow(GetDlgItem(hwnd, IDC_APA_REF_BTN_COPY), TRUE);
        setStatus(hwnd, loc::t(L"apa.ref.checked"));
    }
    catch (const AppError& ex)
    {
        showError(hwnd, loc::f(L"apa.ref.read_error", { ex.wideMessage }));
    }
    catch (const std::exception& ex)
    {
        showError(hwnd, loc::f(L"apa.ref.read_error", { util::utf8ToWide(ex.what()) }));
    }
    catch (...)
    {
        showError(hwnd, loc::f(L"apa.ref.read_error", { loc::t(L"err.apply_generic") }));
    }
}

void doCopyReport(HWND hwnd, ApaState* state)
{
    if (!state->hasReport)
    {
        showInfo(hwnd, loc::t(L"apa.ref.copy_empty"));
        return;
    }
    if (copyTextToClipboard(hwnd, state->refReport))
    {
        setStatus(hwnd, loc::t(L"apa.ref.copied"));
        showInfo(hwnd, loc::t(L"apa.ref.copied"));
    }
    else
    {
        showError(hwnd, loc::t(L"apa.ref.copy_failed"));
    }
}

INT_PTR CALLBACK ApaDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    ApaState* state = (ApaState*)GetWindowLongPtrW(hwnd, DWLP_USER);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        state = (ApaState*)lParam;
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)state);
        state->dlg = hwnd;
        state->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        ui::setDialogIcon(hwnd, state->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 720, 640);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"apa.window_title"));
        state->footerTop = 640 - 52;
        state->gfx.init(state->hInst);
        ApaGfx& g = state->gfx;

        ui::label(hwnd, IDC_APA_TITLE, loc::t(L"apa.title"), 72, 10, 620, 30, g.title, SS_NOPREFIX);
        ui::label(hwnd, IDC_APA_SUBTITLE, loc::t(L"apa.subtitle"), 74, 42, 630, 22, g.subtitle, SS_NOPREFIX);

        HWND tabs = ui::control(hwnd, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP, 0,
                                IDC_APA_TAB, 18, 84, 684, 496, g.body);
        const wchar_t* tabKeys[] = { L"apa.tab.titlepage", L"apa.tab.headings", L"apa.tab.references" };
        for (int ti = 0; ti < 3; ti++)
        {
            std::wstring text = loc::t(tabKeys[ti]);
            TCITEMW item;
            ZeroMemory(&item, sizeof(item));
            item.mask = TCIF_TEXT;
            item.pszText = &text[0];
            TabCtrl_InsertItem(tabs, ti, &item);
        }
        TabCtrl_SetCurSel(tabs, 0);

        // ---- Tab 0: Trang bìa ----
        ui::label(hwnd, IDC_APA_TP_HEADING, loc::t(L"apa.tp.heading"), 30, 118, 654, 18, g.smallBold, SS_NOPREFIX);
        ui::label(hwnd, IDC_APA_TP_NOTE, loc::t(L"apa.tp.note"), 30, 140, 654, 40, g.smallFont, SS_NOPREFIX);
        auto fieldRow = [&](int labelId, const wchar_t* labelKey, int editId, int y) {
            ui::label(hwnd, labelId, loc::t(labelKey), 30, y + 2, 156, 20, g.body, SS_NOPREFIX);
            ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                        editId, 190, y, 480, 24, g.body);
        };
        fieldRow(IDC_APA_TP_TITLE_LABEL, L"apa.tp.title", IDC_APA_TP_TITLE_EDIT, 188);
        fieldRow(IDC_APA_TP_AUTHOR_LABEL, L"apa.tp.author", IDC_APA_TP_AUTHOR_EDIT, 222);
        fieldRow(IDC_APA_TP_AFFIL_LABEL, L"apa.tp.affiliation", IDC_APA_TP_AFFIL_EDIT, 256);
        fieldRow(IDC_APA_TP_COURSE_LABEL, L"apa.tp.course", IDC_APA_TP_COURSE_EDIT, 290);
        fieldRow(IDC_APA_TP_INSTR_LABEL, L"apa.tp.instructor", IDC_APA_TP_INSTR_EDIT, 324);
        fieldRow(IDC_APA_TP_DATE_LABEL, L"apa.tp.date", IDC_APA_TP_DATE_EDIT, 358);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.tp.btn_create")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_APA_TP_BTN_CREATE,
                    190, 408, 230, 36, g.btn);
        ui::setText(hwnd, IDC_APA_TP_DATE_EDIT, defaultDateText());

        // ---- Tab 1: Gán Heading 1-5 ----
        ui::label(hwnd, IDC_APA_HD_HEADING, loc::t(L"apa.hd.heading"), 30, 118, 654, 18, g.smallBold, SS_NOPREFIX);
        ui::label(hwnd, IDC_APA_HD_NOTE, loc::t(L"apa.hd.note"), 30, 140, 654, 40, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                    WS_EX_CLIENTEDGE, IDC_APA_HD_LIST, 30, 190, 398, 282, g.body);
        ui::label(hwnd, IDC_APA_HD_SELECTED_LABEL, loc::t(L"apa.hd.selected_label"), 444, 190, 240, 18, g.smallFont, SS_NOPREFIX);
        HWND levelCombo = ui::control(hwnd, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                      0, IDC_APA_HD_CBO_LEVEL, 444, 212, 240, 200, g.body);
        SendMessageW(levelCombo, CB_ADDSTRING, 0, (LPARAM)loc::t(L"apa.hd.skip"));
        for (int lv = 1; lv <= 5; lv++)
        {
            std::wstring item = loc::f(L"apa.hd.level", { std::to_wstring(lv) });
            SendMessageW(levelCombo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
        }
        ui::label(hwnd, IDC_APA_HD_HINT, loc::t(L"apa.hd.hint"), 444, 250, 240, 100, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.hd.btn_rescan")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_APA_HD_BTN_RESCAN,
                    444, 360, 240, 32, g.btn);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.hd.btn_apply")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_APA_HD_BTN_APPLY,
                    444, 402, 240, 36, g.btn);
        ui::label(hwnd, IDC_APA_HD_FORMAT_NOTE, loc::t(L"apa.hd.format_note"), 30, 486, 654, 80, g.smallFont, SS_NOPREFIX);

        // ---- Tab 2: Danh mục tham khảo ----
        ui::label(hwnd, IDC_APA_REF_HEADING, loc::t(L"apa.ref.heading"), 30, 118, 654, 18, g.smallBold, SS_NOPREFIX);
        ui::label(hwnd, IDC_APA_REF_NOTE, loc::t(L"apa.ref.note"), 30, 140, 654, 44, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.ref.btn_check")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_APA_REF_BTN_CHECK,
                    30, 194, 230, 34, g.btn);
        HWND copyBtn = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.ref.btn_copy")).c_str(),
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_APA_REF_BTN_COPY,
                                   270, 194, 180, 34, g.btn);
        EnableWindow(copyBtn, FALSE);
        ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                                  WS_VSCROLL | ES_NOHIDESEL, WS_EX_CLIENTEDGE, IDC_APA_REF_REPORT,
                    30, 240, 654, 320, g.body);

        ui::label(hwnd, IDC_APA_STATUS, loc::t(L"apa.tp.done"), 18, state->footerTop + 16, 570, 24, g.smallFont, SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"apa.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDCANCEL,
                    610, state->footerTop + 10, 92, 32, g.btn);

        setEditText(hwnd, IDC_APA_REF_REPORT, loc::t(L"apa.ref.placeholder"));
        showApaTab(hwnd, state, 0);
        SetWindowPos(tabs, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SetFocus(GetDlgItem(hwnd, IDC_APA_TP_TITLE_EDIT));
        scanHeadings(hwnd, state, false);
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!state) break;
        HDC hdc = (HDC)wParam;
        HWND control = (HWND)lParam;
        int id = GetDlgCtrlID(control);
        ApaGfx& g = state->gfx;
        switch (id)
        {
        case IDC_APA_TITLE:
            SetTextColor(hdc, ui::HeaderText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)g.brHeader;
        case IDC_APA_SUBTITLE:
            SetTextColor(hdc, ui::HeaderSubText); SetBkColor(hdc, ui::DarkGreen); return (LRESULT)g.brHeader;
        case IDC_APA_STATUS:
            SetTextColor(hdc, ui::Amber); SetBkColor(hdc, ui::FooterBg); return (LRESULT)g.brFooter;
        case IDC_APA_TP_HEADING:
        case IDC_APA_TP_NOTE:
        case IDC_APA_HD_HEADING:
        case IDC_APA_HD_NOTE:
        case IDC_APA_HD_SELECTED_LABEL:
        case IDC_APA_HD_HINT:
        case IDC_APA_HD_FORMAT_NOTE:
        case IDC_APA_REF_HEADING:
        case IDC_APA_REF_NOTE:
            SetTextColor(hdc, ui::Muted); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        case IDC_APA_REF_REPORT:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::White); return (LRESULT)g.brWhite;
        default:
            SetTextColor(hdc, ui::Ink); SetBkColor(hdc, ui::Cream); return (LRESULT)g.brCream;
        }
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
        RECT header = { 0, 0, rc.right, ui::sy(76) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        RECT footer = { 0, ui::sy(state->footerTop), rc.right, rc.bottom };
        ui::fillRectColor(hdc, footer, ui::FooterBg);
        RECT line = { 0, ui::sy(state->footerTop), rc.right, ui::sy(state->footerTop) + 1 };
        ui::fillRectColor(hdc, line, ui::BorderColor);
        if (state->gfx.logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(16), state->gfx.logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!state) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if ((id == IDC_APA_TP_BTN_CREATE || id == IDOK) && code == BN_CLICKED)
        {
            if (state->currentTab == 0) doCreateTitlePage(hwnd, state);
            return TRUE;
        }
        if (id == IDC_APA_HD_BTN_RESCAN && code == BN_CLICKED)
        {
            scanHeadings(hwnd, state, true);
            return TRUE;
        }
        if (id == IDC_APA_HD_BTN_APPLY && code == BN_CLICKED)
        {
            doApplyHeadings(hwnd, state);
            return TRUE;
        }
        if (id == IDC_APA_HD_LIST && (code == LBN_SELCHANGE || code == LBN_DBLCLK))
        {
            onHeadingSelectionChanged(hwnd, state);
            return TRUE;
        }
        if (id == IDC_APA_HD_CBO_LEVEL && code == CBN_SELCHANGE)
        {
            onHeadingLevelChanged(hwnd, state);
            return TRUE;
        }
        if (id == IDC_APA_REF_BTN_CHECK && code == BN_CLICKED)
        {
            doReferenceCheck(hwnd, state);
            return TRUE;
        }
        if (id == IDC_APA_REF_BTN_COPY && code == BN_CLICKED)
        {
            doCopyReport(hwnd, state);
            return TRUE;
        }
        if (id == IDCANCEL)
        {
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
        break;
    }
    case WM_NOTIFY:
    {
        NMHDR* hdr = (NMHDR*)lParam;
        if (state && hdr && hdr->idFrom == IDC_APA_TAB && hdr->code == TCN_SELCHANGE)
        {
            int tab = TabCtrl_GetCurSel(hdr->hwndFrom);
            showApaTab(hwnd, state, tab);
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

void showApaAssistantDialog(HINSTANCE hInst, HWND owner, IDispatch* app)
{
    ApaState state;
    state.hInst = hInst;
    state.app = app;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_APA), owner, ApaDlgProc, (LPARAM)&state);
    state.gfx.destroy();
}
