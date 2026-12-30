#include "word_tools.h"
#include "dispatch.h"
#include "app_error.h"
#include "localization.h"
#include "log.h"
#include "../common/util.h"
#include "../core/gotchu_core.h"
#include "../core/text_util.h"
#include "../../../third_party/qrcodegen/qrcodegen.hpp"

#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#pragma comment(lib, "gdiplus.lib")

using namespace gotchu;

namespace wt {
namespace {

using disp::Var;

struct Obj
{
    Var holder;
    IDispatch* p = nullptr;

    explicit Obj(Var&& v) : holder(std::move(v))
    {
        p = disp::asDispatch(holder.v);
        if (!p) throw std::runtime_error("Expected an object value from Word.");
    }
    Obj(Obj&& other) noexcept : holder(std::move(other.holder)), p(other.p) { other.p = nullptr; }
    Obj& operator=(Obj&& other) noexcept
    {
        if (this != &other) { holder = std::move(other.holder); p = other.p; other.p = nullptr; }
        return *this;
    }
    Obj(const Obj&) = delete;
    Obj& operator=(const Obj&) = delete;
    IDispatch* get() const { return p; }
};

Obj prop(IDispatch* parent, const wchar_t* name) { return Obj(disp::getProp(parent, name)); }
Obj callObj(IDispatch* parent, const wchar_t* name, const std::vector<Var>& args = {})
{
    return Obj(disp::call(parent, name, args));
}
Obj item(IDispatch* coll, int index) { return callObj(coll, L"Item", { Var::fromLong(index) }); }

long longProp(IDispatch* o, const wchar_t* name)
{
    try { return disp::toLong(disp::getProp(o, name)); } catch (...) { return 0; }
}
double doubleProp(IDispatch* o, const wchar_t* name)
{
    try { return disp::toDouble(disp::getProp(o, name)); } catch (...) { return 0.0; }
}
bool boolProp(IDispatch* o, const wchar_t* name)
{
    try { return disp::toBool(disp::getProp(o, name)); } catch (...) { return false; }
}
std::wstring strProp(IDispatch* o, const wchar_t* name)
{
    try { return disp::toString(disp::getProp(o, name)); } catch (...) { return L""; }
}
int countOf(IDispatch* coll)
{
    try { return (int)disp::toLong(disp::getProp(coll, L"Count")); } catch (...) { return 0; }
}

Obj activeDocument(IDispatch* app)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    try
    {
        Obj docs = prop(app, L"Documents");
        if (countOf(docs.get()) == 0) throw AppError(loc::t(L"err.no_document"));
        return prop(app, L"ActiveDocument");
    }
    catch (const AppError&) { throw; }
    catch (const std::exception& ex)
    {
        throw AppError(loc::f(L"err.no_document_detail", { util::utf8ToWide(ex.what()) }));
    }
}

struct UndoGuard
{
    IDispatch* app = nullptr;
    IDispatch* rec = nullptr;
    bool active = false;
    UndoGuard(IDispatch* a, const wchar_t* name) : app(a)
    {
        try
        {
            Var v = disp::getProp(app, L"UndoRecord");
            rec = disp::asDispatch(v.v);
            if (rec)
            {
                rec->AddRef();
                disp::call(rec, L"StartCustomRecord", { Var::fromBstr(name) });
                active = true;
            }
        }
        catch (...)
        {
            if (rec) { rec->Release(); rec = nullptr; }
        }
    }
    void finish()
    {
        if (active && rec)
        {
            active = false;
            try { disp::call(rec, L"EndCustomRecord"); } catch (...) {}
        }
    }
    ~UndoGuard()
    {
        finish();
        if (rec) rec->Release();
    }
};

struct ScreenGuard
{
    IDispatch* app = nullptr;
    bool old = true;
    explicit ScreenGuard(IDispatch* a) : app(a)
    {
        try
        {
            old = disp::toBool(disp::getProp(app, L"ScreenUpdating"));
            disp::putProp(app, L"ScreenUpdating", Var::fromBool(false));
        }
        catch (...) { old = true; }
    }
    ~ScreenGuard()
    {
        try { disp::putProp(app, L"ScreenUpdating", Var::fromBool(old)); } catch (...) {}
    }
};

std::wstring stripEndMarks(std::wstring t)
{
    while (!t.empty() && (t.back() == L'\r' || t.back() == L'\n' || t.back() == L'\a')) t.pop_back();
    return t;
}

std::wstring fold(const std::wstring& s) { return toLower(trim(s)); }

std::wstring joinLines(const std::vector<std::wstring>& lines)
{
    std::wstring out;
    for (size_t i = 0; i < lines.size(); i++)
    {
        if (i) out += L"\r";
        out += lines[i];
    }
    return out;
}

std::vector<std::wstring> splitLines(const std::wstring& text)
{
    std::vector<std::wstring> out;
    std::wstring cur;
    for (wchar_t c : text)
    {
        if (c == L'\r' || c == L'\n' || c == 0x0B)
        {
            out.push_back(trim(cur));
            cur.clear();
        }
        else cur.push_back(c);
    }
    out.push_back(trim(cur));
    return out;
}

std::wstring trimSpaceTab(const std::wstring& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == 0x00A0)) a++;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == 0x00A0)) b--;
    return s.substr(a, b - a);
}

void replaceRangeText(IDispatch* doc, long start, long end, const std::wstring& text)
{
    if (end < start) return;
    Obj r = callObj(doc, L"Range", { Var::fromLong(start), Var::fromLong(end) });
    disp::putProp(r.get(), L"Text", Var::fromBstr(text));
}

Obj addTableAt(IDispatch* doc, long pos, int rows, int cols)
{
    Obj r = callObj(doc, L"Range", { Var::fromLong(pos), Var::fromLong(pos) });
    Obj tables = prop(doc, L"Tables");
    return callObj(tables.get(), L"Add", { Var::fromDispatch(r.get()), Var::fromLong(rows), Var::fromLong(cols) });
}

void setCellText(IDispatch* table, int row, int col, const std::wstring& text)
{
    Obj cell = callObj(table, L"Cell", { Var::fromLong(row), Var::fromLong(col) });
    Obj range = prop(cell.get(), L"Range");
    disp::putProp(range.get(), L"Text", Var::fromBstr(text));
}

Obj cellParagraphs(IDispatch* table, int row, int col)
{
    Obj cell = callObj(table, L"Cell", { Var::fromLong(row), Var::fromLong(col) });
    Obj range = prop(cell.get(), L"Range");
    return prop(range.get(), L"Paragraphs");
}

void formatCellParagraph(IDispatch* para, int align, bool bold, float size, bool italic)
{
    try
    {
        Obj fmt = prop(para, L"Format");
        disp::putProp(fmt.get(), L"Alignment", Var::fromLong(align));
        disp::putProp(fmt.get(), L"FirstLineIndent", Var::fromDouble(0.0));
        disp::putProp(fmt.get(), L"LeftIndent", Var::fromDouble(0.0));
        disp::putProp(fmt.get(), L"RightIndent", Var::fromDouble(0.0));
        disp::putProp(fmt.get(), L"LineSpacingRule", Var::fromLong(0));
        disp::putProp(fmt.get(), L"SpaceBefore", Var::fromDouble(0.0));
        disp::putProp(fmt.get(), L"SpaceAfter", Var::fromDouble(0.0));
        Obj r = prop(para, L"Range");
        Obj f = prop(r.get(), L"Font");
        disp::putProp(f.get(), L"Name", Var::fromBstr(L"Times New Roman"));
        disp::putProp(f.get(), L"Size", Var::fromDouble(size));
        disp::putProp(f.get(), L"Bold", Var::fromLong(bold ? -1 : 0));
        disp::putProp(f.get(), L"Italic", Var::fromLong(italic ? -1 : 0));
        disp::putProp(f.get(), L"Color", Var::fromLong(0));
    }
    catch (...) {}
}

void hideTableBorders(IDispatch* table)
{
    try
    {
        Obj borders = prop(table, L"Borders");
        try { disp::putProp(borders.get(), L"Enable", Var::fromBool(false)); } catch (...) {}
        for (int i = 1; i <= 6; i++)
        {
            try
            {
                Obj b = callObj(borders.get(), L"Item", { Var::fromLong(-i) });
                disp::putProp(b.get(), L"LineStyle", Var::fromLong(0));
            }
            catch (...) {}
        }
    }
    catch (...) {}
}

void centerTableRow(IDispatch* table)
{
    try
    {
        Obj rows = prop(table, L"Rows");
        disp::putProp(rows.get(), L"Alignment", Var::fromLong(1));
    }
    catch (...) {}
}

void removePageFieldsIn(IDispatch* hf, int& removed)
{
    try
    {
        Obj range = prop(hf, L"Range");
        Obj fields = prop(range.get(), L"Fields");
        int n = countOf(fields.get());
        for (int j = n; j >= 1; --j)
        {
            try
            {
                Obj f = item(fields.get(), j);
                if (longProp(f.get(), L"Type") == 33) // wdFieldPage
                {
                    disp::call(f.get(), L"Delete");
                    removed++;
                }
            }
            catch (...) {}
        }
    }
    catch (...) {}
}

void addHeaderFooterField(IDispatch* hf, int fieldType, float fontSize, int& added)
{
    try
    {
        Obj range = prop(hf, L"Range");
        std::wstring existing = stripEndMarks(strProp(range.get(), L"Text"));
        if (trim(existing).empty())
        {
            disp::putProp(range.get(), L"Text", Var::fromBstr(L""));
            range = prop(hf, L"Range");
        }
        Obj fields = prop(range.get(), L"Fields");
        Obj f = callObj(fields.get(), L"Add", { Var::fromDispatch(range.get()), Var::fromLong(fieldType), Var::fromBstr(L""), Var::fromBool(false) });
        try { disp::call(f.get(), L"Update"); } catch (...) {}
        Obj fmt = prop(range.get(), L"ParagraphFormat");
        disp::putProp(fmt.get(), L"Alignment", Var::fromLong(1)); // center
        disp::putProp(fmt.get(), L"FirstLineIndent", Var::fromDouble(0.0));
        disp::putProp(fmt.get(), L"LeftIndent", Var::fromDouble(0.0));
        Obj font = prop(range.get(), L"Font");
        disp::putProp(font.get(), L"Name", Var::fromBstr(L"Times New Roman"));
        disp::putProp(font.get(), L"Size", Var::fromDouble(fontSize));
        disp::putProp(font.get(), L"Color", Var::fromLong(0));
        added++;
    }
    catch (...) {}
}

bool isOursCheckComment(IDispatch* comment)
{
    try
    {
        Obj r = prop(comment, L"Range");
        std::wstring t = trim(strProp(r.get(), L"Text"));
        return t.rfind(L"Gọt Chữ:", 0) == 0 || t.rfind(L"Gotchu:", 0) == 0;
    }
    catch (...) { return false; }
}

// Thêm chú thích vào ký tự đầu tiên của đoạn; trả về true nếu đã thêm.
bool addCommentOnParagraph(IDispatch* doc, IDispatch* para, const std::wstring& text)
{
    try
    {
        Obj r = prop(para, L"Range");
        long s = longProp(r.get(), L"Start");
        long e = longProp(r.get(), L"End");
        long anchorEnd = (s + 1 < e) ? s + 1 : s + 1;
        Obj cr = callObj(doc, L"Range", { Var::fromLong(s), Var::fromLong(anchorEnd) });
        Obj comments = prop(doc, L"Comments");
        std::wstring full = L"Gọt Chữ: " + text;
        callObj(comments.get(), L"Add", { Var::fromDispatch(cr.get()), Var::fromBstr(full) });
        return true;
    }
    catch (...) { return false; }
}

struct ParaRef
{
    int index = 0;
    long start = 0;
    long end = 0;
    std::wstring text;   // đã bỏ dấu xuống đoạn cuối
    std::wstring folded;
    bool inTable = false;
};

std::vector<ParaRef> readBodyParagraphs(IDispatch* doc, int maxCount = 0, bool fromEnd = false)
{
    std::vector<ParaRef> out;
    Obj paras = prop(doc, L"Paragraphs");
    int n = countOf(paras.get());
    if (maxCount > 0 && n > maxCount) { if (!fromEnd) n = maxCount; }
    int first = (fromEnd && maxCount > 0 && n > maxCount) ? 1 : 1;
    (void)first;
    int total = countOf(paras.get());
    int begin = fromEnd && maxCount > 0 ? std::max(1, total - maxCount + 1) : 1;
    int endI = fromEnd ? total : (maxCount > 0 ? std::min(total, maxCount) : total);
    for (int i = begin; i <= endI; i++)
    {
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            ParaRef ref;
            ref.index = i;
            ref.start = longProp(r.get(), L"Start");
            ref.end = longProp(r.get(), L"End");
            ref.text = stripEndMarks(strProp(r.get(), L"Text"));
            ref.folded = toLower(trim(ref.text));
            try { ref.inTable = disp::toBool(disp::call(r.get(), L"Information", { Var::fromLong(12) })); } catch (...) { ref.inTable = false; }
            out.push_back(std::move(ref));
        }
        catch (...) {}
    }
    return out;
}

bool isDecorativeLine(const std::wstring& folded)
{
    if (folded.empty()) return false;
    for (wchar_t c : folded)
    {
        if (c != L'-' && c != L'_' && c != L'=' && c != L'.' && c != L' ' && c != 0x2013 && c != 0x2014 && c != L'*') return false;
    }
    return true;
}

bool isAllCapsLine(const std::wstring& text)
{
    bool hasLetter = false;
    for (wchar_t c : text)
    {
        if (!isLetter(c)) continue;
        hasLetter = true;
        if (c >= L'a' && c <= L'z') return false;
        // chữ thường có dấu tiếng Việt cũng bị bắt qua so sánh với toUpper
    }
    return hasLetter && toUpper(text) == text;
}

} // namespace

// ======================================================================
// Kiểm tra thể thức (chú thích) + xóa chú thích kiểm tra
// ======================================================================

int removeCheckComments(IDispatch* app)
{
    Obj doc = activeDocument(app);
    Obj comments = prop(doc.get(), L"Comments");
    int n = countOf(comments.get());
    int removed = 0;
    for (int i = n; i >= 1; --i)
    {
        try
        {
            Obj c = item(comments.get(), i);
            if (isOursCheckComment(c.get()))
            {
                disp::call(c.get(), L"Delete");
                removed++;
            }
        }
        catch (...) {}
    }
    return removed;
}

CheckResult checkFormatting(IDispatch* app)
{
    Obj doc = activeDocument(app);
    CheckResult res;
    try { removeCheckComments(app); } catch (...) {}

    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Kiểm tra thể thức");

    std::vector<std::wstring> headerMsgs;
    const double cm = 72.0 / 2.54;

    // 1) Khổ giấy + lề (mọi section)
    try
    {
        Obj sections = prop(doc.get(), L"Sections");
        int nSections = countOf(sections.get());
        bool sizeBad = false, marginBad = false;
        for (int i = 1; i <= nSections; i++)
        {
            try
            {
                Obj sect = item(sections.get(), i);
                Obj ps = prop(sect.get(), L"PageSetup");
                double w = doubleProp(ps.get(), L"PageWidth");
                double h = doubleProp(ps.get(), L"PageHeight");
                bool landscape = w > h;
                double expectedW = (landscape ? 29.7 : 21.0) * cm;
                double expectedH = (landscape ? 21.0 : 29.7) * cm;
                if (std::fabs(w - expectedW) > 0.2 * cm || std::fabs(h - expectedH) > 0.2 * cm) sizeBad = true;
                double top = doubleProp(ps.get(), L"TopMargin") / cm;
                double bottom = doubleProp(ps.get(), L"BottomMargin") / cm;
                double left = doubleProp(ps.get(), L"LeftMargin") / cm;
                double right = doubleProp(ps.get(), L"RightMargin") / cm;
                if (top < 1.9 || top > 2.6 || bottom < 1.9 || bottom > 2.6 || left < 2.9 || left > 3.6 || right < 1.4 || right > 2.1)
                    marginBad = true;
            }
            catch (...) {}
        }
        if (sizeBad) { res.pageIssues++; headerMsgs.push_back(loc::t(L"check.comment.pagesize")); }
        if (marginBad) { res.pageIssues++; headerMsgs.push_back(loc::t(L"check.comment.margins")); }
    }
    catch (...) {}

    // 2) Cấu trúc phần đầu (Quốc hiệu + Tiêu ngữ)
    try
    {
        Obj content = prop(doc.get(), L"Content");
        std::wstring text = strProp(content.get(), L"Text");
        if (text.size() > 6000) text.resize(6000);
        std::wstring f = foldVietnamese(text);
        bool hasQh = f.find(L"cong hoa xa hoi chu nghia viet nam") != std::wstring::npos;
        bool hasTd = f.find(L"doc lap") != std::wstring::npos && f.find(L"tu do") != std::wstring::npos && f.find(L"hanh phuc") != std::wstring::npos;
        if (!hasQh) { res.structureIssues++; headerMsgs.push_back(loc::t(L"check.comment.qh")); }
        if (!hasTd) { res.structureIssues++; headerMsgs.push_back(loc::t(L"check.comment.td")); }
    }
    catch (...) {}

    // 3) Từng đoạn thân bài: phông, cỡ, giãn dòng, thụt đầu dòng
    int commentsLeft = 70;
    const float kIndentPt = 1.0f * (float)cm;
    try
    {
        Obj paras = prop(doc.get(), L"Paragraphs");
        int n = countOf(paras.get());
        bool hasBodyPara = false;
        for (int i = 1; i <= n; i++)
        {
            try
            {
                Obj p = item(paras.get(), i);
                Obj r = prop(p.get(), L"Range");
                bool inTable = disp::toBool(disp::call(r.get(), L"Information", { Var::fromLong(12) }));
                if (inTable) continue;
                std::wstring text = trim(stripEndMarks(strProp(r.get(), L"Text")));
                if (text.empty()) continue;
                hasBodyPara = true;
                res.paragraphs++;

                int outline = (int)longProp(p.get(), L"OutlineLevel");
                if (outline < 1 || outline > 9) outline = 10;
                if (outline != 10) continue; // bỏ qua tiêu đề có style Heading

                Obj fmt = prop(p.get(), L"Format");
                int align = (int)longProp(fmt.get(), L"Alignment");
                if (align == 1 || align == 2) continue; // dòng canh giữa/phải (tiêu đề, ngày, chữ ký…)

                // Chỉ kiểm tra đoạn thân bài đủ dài để tránh báo nhầm dòng ngắn.
                if (text.size() < 28) continue;

                std::vector<int> kinds; // 0 phông, 1 cỡ, 2 giãn dòng, 3 thụt dòng
                std::vector<std::wstring> notes;

                Obj font = prop(r.get(), L"Font");
                std::wstring fontName = strProp(font.get(), L"Name");
                if (!fontName.empty() && toLower(fontName).rfind(L"times new roman", 0) != 0)
                {
                    res.fontIssues++;
                    kinds.push_back(0);
                    notes.push_back(loc::t(L"check.comment.font"));
                }
                double size = doubleProp(font.get(), L"Size");
                if (size > 0 && size < 1000 && (size < 12.5 || size > 14.5))
                {
                    res.sizeIssues++;
                    kinds.push_back(1);
                    wchar_t buf[32];
                    swprintf(buf, 32, L"%.1f", size);
                    notes.push_back(loc::f(L"check.comment.size", { buf }));
                }
                int rule = (int)longProp(fmt.get(), L"LineSpacingRule");
                double spacing = doubleProp(fmt.get(), L"LineSpacing");
                bool spacingOk = (rule == 1) || (rule == 5 && spacing >= 16.8 && spacing <= 19.2) ||
                                 (rule == 0 && spacing >= 11.5 && spacing <= 13.5);
                if (!spacingOk)
                {
                    res.spacingIssues++;
                    kinds.push_back(2);
                    notes.push_back(loc::t(L"check.comment.spacing"));
                }
                double indent = doubleProp(p.get(), L"FirstLineIndent");
                if (indent > -1000 && indent < 1000 && std::fabs(indent - kIndentPt) > 3.5)
                {
                    res.indentIssues++;
                    kinds.push_back(3);
                    notes.push_back(loc::t(L"check.comment.indent"));
                }
                if (!notes.empty() && commentsLeft > 0)
                {
                    std::wstring msg = joinLines(notes);
                    if (addCommentOnParagraph(doc.get(), p.get(), msg))
                    {
                        res.comments++;
                        commentsLeft--;
                    }
                }
            }
            catch (...) {}
        }

        // Chú thích chung cho khổ giấy/lề + Quốc hiệu/Tiêu ngữ: gắn vào đoạn đầu tiên.
        if (!headerMsgs.empty() && hasBodyPara)
        {
            bool added = false;
            for (int i = 1; i <= n && !added; i++)
            {
                try
                {
                    Obj p = item(paras.get(), i);
                    Obj r = prop(p.get(), L"Range");
                    std::wstring t = trim(stripEndMarks(strProp(r.get(), L"Text")));
                    if (!t.empty())
                    {
                        if (addCommentOnParagraph(doc.get(), p.get(), joinLines(headerMsgs)))
                        {
                            res.comments++;
                            added = true;
                        }
                        break;
                    }
                }
                catch (...) {}
            }
        }
    }
    catch (...) {}

    undo.finish();
    return res;
}

// ======================================================================
// Định dạng trang giấy
// ======================================================================

int applyPageSetup(IDispatch* app)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Định dạng trang giấy");
    const double cm = 72.0 / 2.54;
    Obj sections = prop(doc.get(), L"Sections");
    int n = countOf(sections.get());
    int applied = 0;
    for (int i = 1; i <= n; i++)
    {
        try
        {
            Obj sect = item(sections.get(), i);
            Obj ps = prop(sect.get(), L"PageSetup");
            double w = doubleProp(ps.get(), L"PageWidth");
            double h = doubleProp(ps.get(), L"PageHeight");
            bool landscape = w > h;
            disp::putProp(ps.get(), L"Orientation", Var::fromLong(landscape ? 1 : 0)); // wdOrientLandscape=1, Portrait=0
            disp::putProp(ps.get(), L"PageWidth", Var::fromDouble((landscape ? 29.7 : 21.0) * cm));
            disp::putProp(ps.get(), L"PageHeight", Var::fromDouble((landscape ? 21.0 : 29.7) * cm));
            disp::putProp(ps.get(), L"TopMargin", Var::fromDouble(2.0 * cm));
            disp::putProp(ps.get(), L"BottomMargin", Var::fromDouble(2.0 * cm));
            disp::putProp(ps.get(), L"LeftMargin", Var::fromDouble(3.0 * cm));
            disp::putProp(ps.get(), L"RightMargin", Var::fromDouble(1.6 * cm));
            disp::putProp(ps.get(), L"HeaderDistance", Var::fromDouble(1.0 * cm));
            disp::putProp(ps.get(), L"FooterDistance", Var::fromDouble(1.0 * cm));
            applied++;
        }
        catch (...) {}
    }
    undo.finish();
    return applied;
}

// ======================================================================
// Chèn số trang (chân trang, giữa, ẩn trang đầu; phụ lục đánh số lại từ 1)
// ======================================================================

int insertPageNumbers(IDispatch* app)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Chèn số trang");
    Obj sections = prop(doc.get(), L"Sections");
    int n = countOf(sections.get());
    int removed = 0;
    for (int i = 1; i <= n; i++)
    {
        try
        {
            Obj sect = item(sections.get(), i);
            for (int kind = 1; kind <= 3; kind++)
            {
                try { Obj hfs = prop(sect.get(), L"Footers"); removePageFieldsIn(item(hfs.get(), kind).get(), removed); } catch (...) {}
                try { Obj hhs = prop(sect.get(), L"Headers"); removePageFieldsIn(item(hhs.get(), kind).get(), removed); } catch (...) {}
            }
        }
        catch (...) {}
    }

    int added = 0;
    for (int i = 1; i <= n; i++)
    {
        try
        {
            Obj sect = item(sections.get(), i);
            Obj ps = prop(sect.get(), L"PageSetup");
            bool appendix = false;
            try
            {
                Obj sr = prop(sect.get(), L"Range");
                std::wstring start = strProp(sr.get(), L"Text");
                if (start.size() > 80) start.resize(80);
                std::wstring f = toLower(trim(stripEndMarks(start)));
                appendix = f.rfind(L"phụ lục", 0) == 0 || f.rfind(L"phu luc", 0) == 0;
            }
            catch (...) {}

            if (i == 1 || appendix)
            {
                try { disp::putProp(ps.get(), L"DifferentFirstPageHeaderFooter", Var::fromBool(true)); } catch (...) {}
            }
            Obj footers = prop(sect.get(), L"Footers");
            Obj primary = item(footers.get(), 1);
            if (appendix)
            {
                try
                {
                    Obj pn = prop(primary.get(), L"PageNumbers");
                    disp::putProp(pn.get(), L"RestartNumberingAtSection", Var::fromBool(true));
                    disp::putProp(pn.get(), L"StartingNumber", Var::fromLong(1));
                }
                catch (...) {}
            }
            addHeaderFooterField(primary.get(), 33, 13.0f, added);
        }
        catch (...) {}
    }
    undo.finish();
    return added;
}

// ======================================================================
// Chèn trang ngang / trang dọc tại con trỏ
// ======================================================================

int insertOrientationPage(IDispatch* app, bool landscape)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    Obj sel = prop(app, L"Selection");
    Obj ps = prop(sel.get(), L"PageSetup");
    int orientation0 = (int)longProp(ps.get(), L"Orientation");
    int target = landscape ? 1 : 0; // wdOrientLandscape=1, wdOrientPortrait=0
    if (orientation0 == target) return 0;
    double savedTop = doubleProp(ps.get(), L"TopMargin");
    double savedBottom = doubleProp(ps.get(), L"BottomMargin");
    double savedLeft = doubleProp(ps.get(), L"LeftMargin");
    double savedRight = doubleProp(ps.get(), L"RightMargin");
    UndoGuard undo(app, landscape ? L"Gọt Chữ — Chèn trang ngang" : L"Gọt Chữ — Chèn trang dọc");
    disp::call(sel.get(), L"InsertBreak", { Var::fromLong(2) }); // wdSectionBreakNextPage
    disp::call(sel.get(), L"InsertBreak", { Var::fromLong(2) });
    int idx = 0;
    try { idx = (int)disp::toLong(disp::call(sel.get(), L"Information", { Var::fromLong(2) })); } catch (...) { idx = 0; } // wdActiveEndSectionNumber
    if (idx < 1)
    {
        try
        {
            Obj selSections = prop(sel.get(), L"Sections");
            idx = (int)longProp(item(selSections.get(), 1).get(), L"Index");
        }
        catch (...) { idx = 0; }
    }
    Obj sections = prop(doc.get(), L"Sections");
    if (idx < 2) { undo.finish(); return 0; }
    Obj secMid = item(sections.get(), idx - 1);
    Obj secAfter = item(sections.get(), idx);
    auto setPS = [&](IDispatch* psObj, int orient) {
        try
        {
            disp::putProp(psObj, L"Orientation", Var::fromLong(orient));
            disp::putProp(psObj, L"TopMargin", Var::fromDouble(savedTop));
            disp::putProp(psObj, L"BottomMargin", Var::fromDouble(savedBottom));
            disp::putProp(psObj, L"LeftMargin", Var::fromDouble(savedLeft));
            disp::putProp(psObj, L"RightMargin", Var::fromDouble(savedRight));
        }
        catch (...) {}
    };
    setPS(prop(secMid.get(), L"PageSetup").get(), target);
    setPS(prop(secAfter.get(), L"PageSetup").get(), orientation0);
    try
    {
        Obj mr = prop(secMid.get(), L"Range");
        disp::call(mr.get(), L"Collapse", { Var::fromLong(1) }); // wdCollapseStart
        disp::call(mr.get(), L"Select");
    }
    catch (...) {}
    undo.finish();
    return 1;
}

// ======================================================================
// Xóa trang trống thừa do bảng sát mép dưới trang cuối
// ======================================================================

int removeTrailingBlankPage(IDispatch* app)
{
    Obj doc = activeDocument(app);
    Obj paras = prop(doc.get(), L"Paragraphs");
    int n = countOf(paras.get());
    if (n < 1) return 0;
    Obj last = item(paras.get(), n);
    Obj lastRange = prop(last.get(), L"Range");
    std::wstring text = stripEndMarks(strProp(lastRange.get(), L"Text"));
    if (!trim(text).empty()) return 0;
    if (disp::toBool(disp::call(lastRange.get(), L"Information", { Var::fromLong(12) }))) return 0;
    long start = longProp(lastRange.get(), L"Start");
    if (start <= 0) return 0;
    Obj preceding = callObj(doc.get(), L"Range", { Var::fromLong(start - 1), Var::fromLong(start) });
    if (!disp::toBool(disp::call(preceding.get(), L"Information", { Var::fromLong(12) }))) return 0;

    int pagesBefore = 0;
    try { pagesBefore = (int)disp::toLong(disp::call(doc.get(), L"ComputeStatistics", { Var::fromLong(2) })); } catch (...) { return 0; }
    int lastPage = 0, prevPage = 0;
    try
    {
        lastPage = (int)disp::toLong(disp::call(lastRange.get(), L"Information", { Var::fromLong(3) }));
        prevPage = (int)disp::toLong(disp::call(preceding.get(), L"Information", { Var::fromLong(3) }));
    }
    catch (...) { return 0; }
    if (lastPage != pagesBefore || prevPage >= pagesBefore) return 0;

    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Xóa trang thừa");
    Obj font = prop(lastRange.get(), L"Font");
    double oldSize = doubleProp(font.get(), L"Size");
    double oldBefore = doubleProp(last.get(), L"SpaceBefore");
    double oldAfter = doubleProp(last.get(), L"SpaceAfter");
    int oldRule = (int)longProp(last.get(), L"LineSpacingRule");
    double oldSpacing = doubleProp(last.get(), L"LineSpacing");
    try
    {
        disp::putProp(font.get(), L"Size", Var::fromDouble(1.0));
        disp::putProp(last.get(), L"SpaceBefore", Var::fromDouble(0.0));
        disp::putProp(last.get(), L"SpaceAfter", Var::fromDouble(0.0));
        disp::putProp(last.get(), L"LineSpacingRule", Var::fromLong(4)); // exactly
        disp::putProp(last.get(), L"LineSpacing", Var::fromDouble(1.0));
    }
    catch (...) {}
    int pagesAfter = pagesBefore;
    try { pagesAfter = (int)disp::toLong(disp::call(doc.get(), L"ComputeStatistics", { Var::fromLong(2) })); } catch (...) {}
    if (pagesAfter == pagesBefore - 1)
    {
        undo.finish();
        return 1;
    }
    try
    {
        disp::putProp(font.get(), L"Size", Var::fromDouble(oldSize));
        disp::putProp(last.get(), L"SpaceBefore", Var::fromDouble(oldBefore));
        disp::putProp(last.get(), L"SpaceAfter", Var::fromDouble(oldAfter));
        disp::putProp(last.get(), L"LineSpacingRule", Var::fromLong(oldRule));
        disp::putProp(last.get(), L"LineSpacing", Var::fromDouble(oldSpacing));
    }
    catch (...) {}
    undo.finish();
    return 2;
}

// ======================================================================
// Chèn đường kẻ (viền dưới đoạn)
// ======================================================================

namespace {

bool applyBottomBorder(IDispatch* para)
{
    try
    {
        Obj borders = prop(para, L"Borders");
        Obj b = callObj(borders.get(), L"Item", { Var::fromLong(-3) }); // wdBorderBottom
        disp::putProp(b.get(), L"LineStyle", Var::fromLong(1)); // wdLineStyleSingle
        try { disp::putProp(b.get(), L"LineWidth", Var::fromLong(8)); } catch (...) {} // wdLineWidth100pt
        disp::putProp(b.get(), L"Color", Var::fromLong(0));
        try { disp::putProp(b.get(), L"Space", Var::fromDouble(1.0)); } catch (...) {}
        return true;
    }
    catch (...) { return false; }
}

int findDividerPara(std::vector<ParaRef>& refs, int role)
{
    auto body = [&](const ParaRef& r) { return !r.inTable; };
    if (role == 1) // Tiêu ngữ / Độc lập - Tự do - Hạnh phúc
    {
        for (auto& r : refs)
        {
            if (!body(r)) continue;
            std::wstring f = foldVietnamese(r.folded);
            if (f.find(L"doc lap") != std::wstring::npos && f.find(L"tu do") != std::wstring::npos && f.find(L"hanh phuc") != std::wstring::npos)
                return r.index;
        }
        return 0;
    }
    if (role == 2) // Cơ quan ban hành: đoạn đứng ngay trước "Số:"
    {
        int soPos = -1;
        for (size_t i = 0; i < refs.size() && refs[i].index <= 30; i++)
        {
            if (!body(refs[i])) continue;
            std::wstring f = toLower(trim(refs[i].text));
            if (f.rfind(L"số:", 0) == 0 || f.rfind(L"số :", 0) == 0 || f.rfind(L"so:", 0) == 0)
            {
                if (f.find(L"quyết định") == std::wstring::npos && f.find(L"nghị định") == std::wstring::npos)
                {
                    soPos = (int)i;
                    break;
                }
            }
        }
        if (soPos < 0) return 0;
        for (int j = soPos - 1; j >= 0; j--)
        {
            if (!body(refs[j])) continue;
            if (refs[j].folded.empty()) continue;
            std::wstring fv = foldVietnamese(refs[j].folded);
            if (fv.find(L"cong hoa xa hoi") != std::wstring::npos || fv.find(L"doc lap") != std::wstring::npos) continue;
            if (isDecorativeLine(refs[j].folded)) continue;
            if (refs[j].folded.find(L"ngày") == 0 || refs[j].folded.find(L"ngay") == 0) continue;
            return refs[j].index;
        }
        return 0;
    }
    if (role == 3) // Trích yếu
    {
        for (auto& r : refs)
        {
            if (!body(r)) continue;
            if (r.folded.rfind(L"về việc", 0) == 0 || r.folded.rfind(L"ve viec", 0) == 0 || r.folded.rfind(L"v/v", 0) == 0)
                return r.index;
        }
        // Đoạn kế tiếp sau dòng tiêu đề văn bản (toàn chữ hoa)
        for (size_t i = 0; i + 1 < refs.size(); i++)
        {
            if (!body(refs[i])) continue;
            if (!isAllCapsLine(trim(refs[i].text))) continue;
            std::wstring fu = foldVietnamese(refs[i].folded);
            bool title = fu.rfind(L"quyet dinh", 0) == 0 || fu.rfind(L"cong van", 0) == 0 || fu.rfind(L"bao cao", 0) == 0 ||
                         fu.rfind(L"thong bao", 0) == 0 || fu.rfind(L"ke hoach", 0) == 0 || fu.rfind(L"to trinh", 0) == 0 ||
                         fu.rfind(L"nghi quyet", 0) == 0 || fu.rfind(L"chi thi", 0) == 0 || fu.rfind(L"phuong an", 0) == 0 ||
                         fu.rfind(L"chuong trinh", 0) == 0 || fu.rfind(L"de an", 0) == 0;
            if (!title) continue;
            for (size_t j = i + 1; j < refs.size(); j++)
            {
                if (refs[j].folded.empty() || !body(refs[j])) continue;
                if (isDecorativeLine(refs[j].folded)) continue;
                return refs[j].index;
            }
            break;
        }
        return 0;
    }
    if (role == 4) // Phụ lục
    {
        for (auto& r : refs)
        {
            if (!body(r)) continue;
            std::wstring f = foldVietnamese(r.folded);
            if (f.rfind(L"phu luc", 0) == 0) return r.index;
        }
        return 0;
    }
    return 0;
}

} // namespace

int addDividerLine(IDispatch* app, int role)
{
    Obj doc = activeDocument(app);
    std::vector<ParaRef> refs = readBodyParagraphs(doc.get());
    std::vector<int> roles;
    if (role == 0) roles = { 1, 2, 3, 4 };
    else roles = { role };
    std::vector<int> targets;
    for (int rr : roles)
    {
        int idx = findDividerPara(refs, rr);
        if (idx > 0 && std::find(targets.begin(), targets.end(), idx) == targets.end()) targets.push_back(idx);
    }
    if (targets.empty()) return 0;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Chèn đường kẻ");
    Obj paras = prop(doc.get(), L"Paragraphs");
    int total = countOf(paras.get());
    int applied = 0;
    for (int idx : targets)
    {
        if (idx < 1 || idx > total) continue;
        try
        {
            Obj p = item(paras.get(), idx);
            if (applyBottomBorder(p.get())) applied++;
        }
        catch (...) {}
    }
    undo.finish();
    return applied;
}

// ======================================================================
// Sửa xuống dòng thủ công & khoảng trắng đầu/cuối đoạn
// ======================================================================

namespace {

bool isAppendixHeading(const std::wstring& folded)
{
    std::wstring f = foldVietnamese(folded);
    return f.rfind(L"phu luc", 0) == 0 || f.rfind(L"phuluc", 0) == 0;
}

} // namespace

CleanBreakResult countCleanBreaks(IDispatch* app)
{
    Obj doc = activeDocument(app);
    CleanBreakResult res;
    std::vector<ParaRef> refs = readBodyParagraphs(doc.get());
    Obj paras = prop(doc.get(), L"Paragraphs");
    for (auto& r : refs)
    {
        if (r.inTable) continue;
        const std::wstring& t = r.text;
        if (!trim(t).empty() && trimSpaceTab(t) != t) res.trimmed++;
        for (wchar_t c : t) if (c == 0x0B) res.lineBreaks++;
        if (r.index > 1 && isAppendixHeading(r.folded))
        {
            try
            {
                Obj p = item(paras.get(), r.index);
                if (!boolProp(p.get(), L"PageBreakBefore")) res.appendix++;
            }
            catch (...) {}
        }
    }
    return res;
}

CleanBreakResult applyCleanBreaks(IDispatch* app)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Sửa xuống dòng & khoảng trắng");
    CleanBreakResult res;
    Obj paras = prop(doc.get(), L"Paragraphs");
    int i = countOf(paras.get());
    while (i >= 1)
    {
        bool changed = false;
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            bool inTable = disp::toBool(disp::call(r.get(), L"Information", { Var::fromLong(12) }));
            if (!inTable)
            {
                long s = longProp(r.get(), L"Start");
                long e = longProp(r.get(), L"End");
                std::wstring text = stripEndMarks(strProp(r.get(), L"Text"));
                if (!trim(text).empty())
                {
                    std::wstring trimmed = trimSpaceTab(text);
                    int breaks = 0;
                    std::wstring out;
                    for (wchar_t c : trimmed)
                    {
                        if (c == 0x0B) { out.push_back(L'\r'); breaks++; }
                        else out.push_back(c);
                    }
                    if (trimmed != text) res.trimmed++;
                    if (breaks > 0)
                    {
                        res.lineBreaks += breaks;
                    }
                    if (out != text)
                    {
                        long endBeforeMark = e - 1;
                        if (endBeforeMark > s) replaceRangeText(doc.get(), s, endBeforeMark, out);
                        changed = true;
                    }
                }
            }
        }
        catch (...) {}
        (void)changed;
        i--;
    }
    // Ngắt trang trước mỗi tiêu đề Phụ lục (trừ đoạn đầu tài liệu)
    Obj paras2 = prop(doc.get(), L"Paragraphs");
    int n2 = countOf(paras2.get());
    for (int k = n2; k >= 2; k--)
    {
        try
        {
            Obj p = item(paras2.get(), k);
            Obj r = prop(p.get(), L"Range");
            if (disp::toBool(disp::call(r.get(), L"Information", { Var::fromLong(12) }))) continue;
            std::wstring t = trim(stripEndMarks(strProp(r.get(), L"Text")));
            if (t.empty()) continue;
            if (isAppendixHeading(toLower(t)))
            {
                if (!boolProp(p.get(), L"PageBreakBefore"))
                {
                    disp::putProp(p.get(), L"PageBreakBefore", Var::fromBool(true));
                    res.appendix++;
                }
            }
        }
        catch (...) {}
    }
    undo.finish();
    return res;
}

// ======================================================================
// Chuẩn hóa bố cục: Quốc hiệu – Tiêu ngữ – Cơ quan ban hành / Nơi nhận – Người ký
// ======================================================================

namespace {

Obj replaceSpanWithTwoColTable(IDispatch* doc, long startPos, long endPos, const std::wstring& leftText, const std::wstring& rightText)
{
    long delEnd = (endPos > startPos) ? endPos - 1 : startPos;
    replaceRangeText(doc, startPos, delEnd, L"");
    Obj table = addTableAt(doc, startPos, 1, 2);
    setCellText(table.get(), 1, 1, leftText);
    setCellText(table.get(), 1, 2, rightText);
    hideTableBorders(table.get());
    centerTableRow(table.get());
    return table;
}

void formatCellColumn(IDispatch* table, int col, const std::vector<bool>& bold, int align, float size)
{
    try
    {
        Obj paras = cellParagraphs(table, 1, col);
        int pc = countOf(paras.get());
        for (int j = 1; j <= pc; j++)
        {
            try
            {
                Obj p = item(paras.get(), j);
                bool b = (j - 1 < (int)bold.size()) ? bold[(size_t)(j - 1)] : false;
                formatCellParagraph(p.get(), align, b, size, false);
            }
            catch (...) {}
        }
    }
    catch (...) {}
}

bool convertHeaderBlock(IDispatch* doc, LayoutConvertResult& res)
{
    std::vector<ParaRef> refs = readBodyParagraphs(doc, 40);
    int qh = -1, td = -1, date = -1, so = -1;
    for (int i = 0; i < (int)refs.size(); i++)
    {
        if (refs[i].inTable) continue;
        const std::wstring& t = refs[i].text;
        if (trim(t).empty()) continue;
        std::wstring fv = foldVietnamese(refs[i].folded);
        if (qh < 0 && fv.find(L"cong hoa xa hoi chu nghia viet nam") != std::wstring::npos) qh = i;
        if (td < 0 && fv.find(L"doc lap") != std::wstring::npos && fv.find(L"tu do") != std::wstring::npos && fv.find(L"hanh phuc") != std::wstring::npos) td = i;
        if (so < 0 && fv.rfind(L"so:", 0) == 0) so = i;
        if (date < 0 && i != qh && i != td && fv.find(L"ngay") != std::wstring::npos && fv.find(L"thang") != std::wstring::npos && fv.find(L"nam") != std::wstring::npos) date = i;
    }
    if (qh < 0 || td < 0 || so < 0 || date < 0) return false;
    // "so:" có thể nằm trong dòng ngày tháng? loại các dòng tiêu đề/bài.
    for (int idx : { qh, td, so, date })
        if (idx < 0 || (size_t)idx >= refs.size() || refs[(size_t)idx].inTable) return false;

    std::vector<int> organIdx;
    for (int j = so - 1; j >= 0 && (int)organIdx.size() < 2; j--)
    {
        if (j == qh || j == td || j == date) continue;
        if (refs[(size_t)j].inTable) continue;
        std::wstring t = trim(refs[(size_t)j].text);
        if (t.empty()) continue;
        if (isDecorativeLine(refs[(size_t)j].folded)) continue;
        std::wstring fv = foldVietnamese(refs[(size_t)j].folded);
        if (fv.rfind(L"cong hoa", 0) == 0 || fv.rfind(L"doc lap", 0) == 0) continue;
        if (fv.find(L"ngay") != std::wstring::npos && fv.find(L"thang") != std::wstring::npos) continue;
        if (t.size() > 80) break;
        if (!isAllCapsLine(t) && t.size() > 60) break;
        organIdx.push_back(j);
    }
    std::reverse(organIdx.begin(), organIdx.end());

    int minI = std::min({ qh, td, date, so });
    int maxI = std::max({ qh, td, date, so });
    for (int j : organIdx) { minI = std::min(minI, j); maxI = std::max(maxI, j); }
    if (maxI - minI > 12) return false;
    for (int j = minI; j <= maxI; j++)
        if (refs[(size_t)j].inTable) return false;
    if (refs[(size_t)maxI].end - refs[(size_t)minI].start > 6000) return false;

    std::vector<std::wstring> leftLines, rightLines;
    for (int j : organIdx) leftLines.push_back(trim(refs[(size_t)j].text));
    leftLines.push_back(trim(refs[(size_t)so].text));
    rightLines.push_back(trim(refs[(size_t)qh].text));
    rightLines.push_back(trim(refs[(size_t)td].text));
    rightLines.push_back(trim(refs[(size_t)date].text));
    size_t organCount = organIdx.size();

    long startPos = refs[(size_t)minI].start;
    long endPos = refs[(size_t)maxI].end;
    try
    {
        Obj table = replaceSpanWithTwoColTable(doc, startPos, endPos, joinLines(leftLines), joinLines(rightLines));
        std::vector<bool> leftBold;
        for (size_t k = 0; k < leftLines.size(); k++) leftBold.push_back(k < organCount);
        formatCellColumn(table.get(), 1, leftBold, 1, 13.0f);
        std::vector<bool> rightBold = { true, true, false };
        formatCellColumn(table.get(), 2, rightBold, 1, 13.0f);
        res.headerFound = true;
        res.headerConverted = true;
        return true;
    }
    catch (const std::exception& ex)
    {
        logx::error(L"convertHeaderBlock", util::utf8ToWide(ex.what()));
        res.headerFound = true;
        res.headerConverted = false;
        return false;
    }
}

bool convertSignerBlock(IDispatch* doc, LayoutConvertResult& res)
{
    std::vector<ParaRef> raw = readBodyParagraphs(doc, 35, true);
    std::vector<ParaRef> body;
    for (auto& r : raw) if (!r.inTable) body.push_back(r);
    int label = -1;
    for (int i = 0; i < (int)body.size(); i++)
    {
        if (trim(body[(size_t)i].text).empty()) continue;
        std::wstring fv = foldVietnamese(body[(size_t)i].folded);
        if (fv.rfind(L"noi nhan", 0) == 0 && body[(size_t)i].text.size() <= 40) { label = i; break; }
    }
    if (label < 0) return false;

    auto isRecipientBullet = [](const std::wstring& t) {
        std::wstring s = trim(t);
        if (s.empty()) return false;
        return s[0] == L'-' || s[0] == L'+' || s[0] == 0x2022 || s[0] == L'*' || s[0] == 0x2013 || s[0] == 0x2014;
    };
    int recEnd = label;
    for (int j = label + 1; j < (int)body.size(); j++)
    {
        if (trim(body[(size_t)j].text).empty())
        {
            // cho phép một dòng trống giữa các gạch đầu dòng nếu dòng sau vẫn là gạch đầu dòng
            int k = j + 1;
            while (k < (int)body.size() && trim(body[(size_t)k].text).empty()) k++;
            if (k < (int)body.size() && isRecipientBullet(body[(size_t)k].text)) continue;
            break;
        }
        if (isRecipientBullet(body[(size_t)j].text)) recEnd = j;
        else break;
    }

    auto looksLikeBody = [](const std::wstring& t) {
        std::wstring s = trim(t);
        if (s.size() > 95) return true;
        if (s.size() > 65 && (s.back() == L'.' || s.back() == L'!' || s.back() == L'?')) return true;
        return false;
    };
    auto validSignature = [&](const std::vector<std::wstring>& lines) {
        if (lines.empty() || lines.size() > 8) return false;
        bool marker = false;
        for (auto& l : lines)
        {
            std::wstring fv = foldVietnamese(toLower(trim(l)));
            if (fv.find(L"tm.") == 0 || fv.find(L"kt.") == 0 || fv.find(L"tm ") == 0 || fv.find(L"kt ") == 0 ||
                fv.find(L"thay mat") != std::wstring::npos || fv.find(L"t/m") != std::wstring::npos)
                marker = true;
            if (isAllCapsLine(trim(l))) marker = true;
        }
        if (!marker) return false;
        for (auto& l : lines) if (looksLikeBody(l)) return false;
        return true;
    };

    std::vector<int> sigPos;
    // 1) Khối chữ ký ngay TRƯỚC "Nơi nhận:"
    for (int j = label - 1; j >= 0 && (int)sigPos.size() < 8; j--)
    {
        const ParaRef& r = body[(size_t)j];
        if (trim(r.text).empty()) break;
        if (looksLikeBody(r.text)) break;
        sigPos.push_back(j);
    }
    std::reverse(sigPos.begin(), sigPos.end());
    std::vector<std::wstring> sigLines;
    for (int j : sigPos) sigLines.push_back(trim(body[(size_t)j].text));
    if (!validSignature(sigLines))
    {
        sigPos.clear(); sigLines.clear();
        // 2) Khối chữ ký SAU danh sách nơi nhận
        int j = recEnd + 1;
        while (j < (int)body.size() && trim(body[(size_t)j].text).empty()) j++;
        for (; j < (int)body.size() && (int)sigPos.size() < 8; j++)
        {
            const ParaRef& r = body[(size_t)j];
            if (trim(r.text).empty()) break;
            if (looksLikeBody(r.text)) break;
            sigPos.push_back(j);
            sigLines.push_back(trim(r.text));
        }
        if (!validSignature(sigLines)) return false;
    }

    int sigStart = sigPos.front();
    int sigEnd = sigPos.back();
    int minPos = std::min(label, sigStart);
    int maxPos = std::max(recEnd, sigEnd);
    if (maxPos - minPos > 15) return false;

    std::vector<std::wstring> recLines;
    recLines.push_back(trim(body[(size_t)label].text));
    for (int j = label + 1; j <= recEnd; j++)
    {
        std::wstring t = trim(body[(size_t)j].text);
        if (!t.empty()) recLines.push_back(t);
    }
    long startPos = body[(size_t)minPos].start;
    long endPos = body[(size_t)maxPos].end;
    try
    {
        Obj table = replaceSpanWithTwoColTable(doc, startPos, endPos, joinLines(recLines), joinLines(sigLines));
        std::vector<bool> leftBold(recLines.size(), false);
        formatCellColumn(table.get(), 1, leftBold, 0, 12.0f);
        std::vector<bool> rightBold;
        for (auto& l : sigLines) rightBold.push_back(isAllCapsLine(trim(l)));
        formatCellColumn(table.get(), 2, rightBold, 1, 13.0f);
        res.signerFound = true;
        res.signerConverted = true;
        return true;
    }
    catch (const std::exception& ex)
    {
        logx::error(L"convertSignerBlock", util::utf8ToWide(ex.what()));
        res.signerFound = true;
        res.signerConverted = false;
        return false;
    }
}

} // namespace

LayoutConvertResult convertLayout(IDispatch* app, int mode)
{
    Obj doc = activeDocument(app);
    LayoutConvertResult res;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Chuẩn hóa bố cục");
    if (mode == 0 || mode == 2) convertHeaderBlock(doc.get(), res);
    if (mode == 1 || mode == 2) convertSignerBlock(doc.get(), res);
    undo.finish();
    return res;
}

// ======================================================================
// Cỡ chữ toàn văn bản (bỏ qua tiêu đề Heading)
// ======================================================================

int setBodyFontSize(IDispatch* app, float size)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Cỡ chữ toàn văn bản");
    Obj paras = prop(doc.get(), L"Paragraphs");
    int n = countOf(paras.get());
    int applied = 0;
    for (int i = 1; i <= n; i++)
    {
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            std::wstring text = trim(stripEndMarks(strProp(r.get(), L"Text")));
            if (text.empty()) continue;
            int outline = (int)longProp(p.get(), L"OutlineLevel");
            if (outline >= 1 && outline <= 9) continue;
            Obj font = prop(r.get(), L"Font");
            disp::putProp(font.get(), L"Size", Var::fromDouble(size));
            applied++;
        }
        catch (...) {}
    }
    try
    {
        Obj styles = prop(doc.get(), L"Styles");
        Obj normal = item(styles.get(), -1); // wdStyleNormal
        Obj f = prop(normal.get(), L"Font");
        disp::putProp(f.get(), L"Size", Var::fromDouble(size));
    }
    catch (...) {}
    undo.finish();
    return applied;
}

// ======================================================================
// Biến đổi văn bản theo đoạn bằng diff (giữ định dạng các phần không đổi)
// ======================================================================

namespace {

bool applyTextDiff(IDispatch* doc, long paraStart, const std::wstring& oldText, const std::wstring& newText)
{
    std::vector<Hunk> hunks = hunkDiff(oldText, newText);
    if (hunks.empty()) return false;
    for (int k = (int)hunks.size() - 1; k >= 0; k--)
    {
        const Hunk& h = hunks[(size_t)k];
        replaceRangeText(doc, paraStart + h.start, paraStart + h.end, h.text);
    }
    return true;
}

struct TransformOutcome
{
    int paragraphs = 0;
    int units = 0;
};

TransformOutcome transformBodyParagraphs(IDispatch* app, const std::function<std::wstring(const std::wstring&, int&)>& fn, const wchar_t* undoName)
{
    Obj doc = activeDocument(app);
    TransformOutcome out;
    ScreenGuard screen(app);
    UndoGuard undo(app, undoName);
    Obj paras = prop(doc.get(), L"Paragraphs");
    int n = countOf(paras.get());
    for (int i = n; i >= 1; i--)
    {
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            if (disp::toBool(disp::call(r.get(), L"Information", { Var::fromLong(12) }))) continue;
            long s = longProp(r.get(), L"Start");
            long e = longProp(r.get(), L"End");
            std::wstring text = stripEndMarks(strProp(r.get(), L"Text"));
            if (trim(text).empty()) continue;
            int units = 0;
            std::wstring next = fn(text, units);
            if (units <= 0 || next == text) continue;
            if (e - s - 1 != (long)text.size()) continue; // có ký tự ẩn/đặc biệt: bỏ qua an toàn
            if (applyTextDiff(doc.get(), s, text, next))
            {
                out.paragraphs++;
                out.units += units;
            }
        }
        catch (...) {}
    }
    undo.finish();
    return out;
}

// --- i/y word map ---
struct IyPair
{
    const wchar_t* iForm;
    const wchar_t* yForm;
};

const IyPair* iyPairs()
{
    static const IyPair kPairs[] = {
        { L"hi", L"hy" }, { L"hí", L"hý" }, { L"hỉ", L"hỷ" },
        { L"kí", L"ký" }, { L"kì", L"kỳ" }, { L"kỉ", L"kỷ" }, { L"kĩ", L"kỹ" }, { L"kị", L"kỵ" },
        { L"lí", L"lý" }, { L"lì", L"lỳ" }, { L"lỉ", L"lỷ" }, { L"lĩ", L"lỹ" }, { L"lị", L"lỵ" },
        { L"li", L"ly" },
        { L"mĩ", L"mỹ" },
        { L"tỉ", L"tỷ" }, { L"tí", L"tý" }, { L"tì", L"tỳ" }, { L"tị", L"tỵ" },
        { L"sĩ", L"sỹ" },
    };
    return kPairs;
}

std::wstring convertIy(const std::wstring& text, bool useI, int& count)
{
    count = 0;
    std::wstring out;
    out.reserve(text.size());
    std::wstring word;
    auto flush = [&]() {
        if (word.empty()) return;
        std::wstring lower = toLower(word);
        const IyPair* pairs = iyPairs();
        const size_t pairCount = sizeof(IyPair) == 0 ? 0 : 20;
        std::wstring replacement;
        for (size_t k = 0; k < pairCount; k++)
        {
            std::wstring src = useI ? pairs[k].yForm : pairs[k].iForm;
            std::wstring dst = useI ? pairs[k].iForm : pairs[k].yForm;
            if (lower == src)
            {
                replacement = dst;
                break;
            }
        }
        if (!replacement.empty())
        {
            if (word == toUpper(word)) replacement = toUpper(replacement);
            else if (word.size() >= 2 && isLetter(word[0]) && toUpper(word.substr(0, 1)) == word.substr(0, 1) &&
                     word.substr(1) == lower.substr(1))
            {
                replacement[0] = (wchar_t)towupper(replacement[0]);
            }
            out += replacement;
            count++;
        }
        else out += word;
        word.clear();
    };
    for (wchar_t c : text)
    {
        if (isLetter(c)) word.push_back(c);
        else { flush(); out.push_back(c); }
    }
    flush();
    return out;
}

// --- decimal comma ---
bool isDigitStr(const std::wstring& s, size_t a, size_t b)
{
    if (a >= b) return false;
    for (size_t i = a; i < b; i++) if (!isAsciiDigit(s[i])) return false;
    return true;
}

std::wstring convertDecimals(const std::wstring& text, int& count)
{
    count = 0;
    std::wstring out;
    out.reserve(text.size());
    size_t i = 0, n = text.size();
    while (i < n)
    {
        if (!isAsciiDigit(text[i])) { out.push_back(text[i++]); continue; }
        size_t j = i;
        while (j < n && (isAsciiDigit(text[j]) || text[j] == L',' || text[j] == L'.')) j++;
        std::wstring tok = text.substr(i, j - i);
        // bỏ dấu chấm/phẩy dính cuối câu (vd "1,234." -> token "1,234")
        size_t tail = 0;
        while (!tok.empty() && (tok.back() == L',' || tok.back() == L'.'))
        {
            // nếu là dấu thập phân thật (0.5) thì giữ; chỉ bỏ khi không có chữ số sau? token kết thúc bằng dấu luôn là dấu câu
            tok.pop_back();
            tail++;
        }
        std::wstring converted = tok;
        bool changed = false;
        size_t commas = 0, dots = 0;
        for (wchar_t c : tok) { if (c == L',') commas++; else if (c == L'.') dots++; }

        auto grouped = [&](wchar_t sep, bool decimalDot) {
            // sep = dấu phân nhóm nghìn; nếu decimalDot: phần thập phân sau dấu '.' (chấm)
            std::wstring t = tok;
            if (decimalDot)
            {
                size_t d = t.rfind(L'.');
                if (d == std::wstring::npos) return false;
                if (!isDigitStr(t, d + 1, t.size())) return false;
            }
            size_t pos = 0;
            int groups = 0;
            while (pos < t.size())
            {
                size_t next = t.find(sep, pos);
                size_t end = next == std::wstring::npos ? (decimalDot ? t.rfind(L'.') : t.size()) : next;
                if (end == std::wstring::npos) break;
                size_t len = end - pos;
                if (groups == 0) { if (len < 1 || len > 3) return false; }
                else if (len != 3) return false;
                groups++;
                if (next == std::wstring::npos) break;
                pos = next + 1;
            }
            return groups >= 2;
        };

        if (commas > 0 && dots == 0 && grouped(L',', false))
        {
            converted.clear();
            for (wchar_t c : tok) converted.push_back(c == L',' ? L'.' : c);
            changed = true;
        }
        else if (commas > 0 && dots == 1 && grouped(L',', true))
        {
            converted.clear();
            for (wchar_t c : tok)
            {
                if (c == L',') converted.push_back(L'.');
                else if (c == L'.') converted.push_back(L',');
                else converted.push_back(c);
            }
            changed = true;
        }
        else if (commas == 0 && dots == 1 && tok.find(L'.') > 0)
        {
            size_t d = tok.find(L'.');
            size_t decLen = tok.size() - d - 1;
            if (isDigitStr(tok, 0, d) && decLen >= 1 && decLen <= 2)
            {
                converted = tok;
                converted[d] = L',';
                changed = true;
            }
        }
        if (changed) count++;
        out += converted;
        for (size_t k = 0; k < tail; k++) out.push_back(text[j - tail + k]);
        i = j;
    }
    return out;
}

} // namespace

int applyTonePlacementDoc(IDispatch* app, bool newStyle, int& charsChanged)
{
    ToneStyle style = newStyle ? ToneStyle::New : ToneStyle::Old;
    TransformOutcome out = transformBodyParagraphs(app, [style](const std::wstring& text, int& count) {
        count = 0;
        // Giữ nguyên Quốc hiệu "CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM" (luôn viết HÒA).
        std::wstring f = foldVietnamese(text);
        if (f.find(L"cong hoa xa hoi chu nghia viet nam") != std::wstring::npos) return text;
        return normalizeTonePlacement(text, style, count);
    }, L"Gọt Chữ — Thống nhất vị trí dấu thanh");
    charsChanged = out.units;
    return out.paragraphs;
}

int applyIyDoc(IDispatch* app, bool useI, int& wordsChanged)
{
    TransformOutcome out = transformBodyParagraphs(app, [useI](const std::wstring& text, int& count) {
        return convertIy(text, useI, count);
    }, L"Gọt Chữ — Thống nhất i/y");
    wordsChanged = out.units;
    return out.paragraphs;
}

int applyDecimalCommaDoc(IDispatch* app, int& numbersChanged)
{
    TransformOutcome out = transformBodyParagraphs(app, [](const std::wstring& text, int& count) {
        return convertDecimals(text, count);
    }, L"Gọt Chữ — Dấu phẩy thập phân");
    numbersChanged = out.units;
    return out.paragraphs;
}

// ======================================================================
// Co / giãn chữ theo vùng chọn
// ======================================================================

double getCharSpacingStep(bool expand)
{
    bool found = false;
    std::wstring raw = util::getRegString(HKEY_CURRENT_USER, L"Software\\BeSuaIT\\Gotchu",
                                          expand ? L"CharSpacingStepExpand" : L"CharSpacingStepCondense", 0, &found);
    if (!found) return 0.1;
    wchar_t* end = nullptr;
    double v = wcstod(raw.c_str(), &end);
    if (end == raw.c_str() || !(v >= 0.05 && v <= 2.0)) return 0.1;
    return std::round(v * 100.0) / 100.0;
}

void setCharSpacingStep(bool expand, double value)
{
    if (!(value >= 0.05 && value <= 2.0)) value = 0.1;
    value = std::round(value * 100.0) / 100.0;
    wchar_t buf[32];
    swprintf(buf, 32, L"%.2f", value);
    std::wstring s = buf;
    while (s.size() > 1 && s.back() == L'0') s.pop_back();
    if (!s.empty() && s.back() == L'.') s.pop_back();
    util::setRegString(HKEY_CURRENT_USER, L"Software\\BeSuaIT\\Gotchu",
                       expand ? L"CharSpacingStepExpand" : L"CharSpacingStepCondense", s);
}

bool adjustSelectionSpacing(IDispatch* app, int dir)
{
    Obj doc = activeDocument(app);
    Obj sel = prop(app, L"Selection");
    int type = (int)longProp(sel.get(), L"Type");
    if (type == 1) return false; // wdSelectionIP
    ScreenGuard screen(app);
    UndoGuard undo(app, dir < 0 ? L"Gọt Chữ — Co chữ" : (dir > 0 ? L"Gọt Chữ — Giãn chữ" : L"Gọt Chữ — Giãn chữ về Normal"));
    Obj font = prop(sel.get(), L"Font");
    if (dir == 0)
    {
        disp::putProp(font.get(), L"Spacing", Var::fromDouble(0.0));
        undo.finish();
        return true;
    }
    double cur = doubleProp(font.get(), L"Spacing");
    if (cur > 1000 || cur < -1000) cur = 0; // wdUndefined
    double step = getCharSpacingStep(dir > 0);
    double next = cur + (dir > 0 ? step : -step);
    next = std::round(next * 100.0) / 100.0;
    if (next < -1.5) next = -1.5;
    if (next > 3.0) next = 3.0;
    disp::putProp(font.get(), L"Spacing", Var::fromDouble(next));
    undo.finish();
    return true;
}

// ======================================================================
// Co vừa đoạn (giảm dần khoảng cách ký tự để dòng cuối không còn chữ lẻ)
// ======================================================================

namespace {

double verticalPos(IDispatch* doc, long pos)
{
    try
    {
        Obj r = callObj(doc, L"Range", { Var::fromLong(pos), Var::fromLong(pos) });
        return disp::toDouble(disp::call(r.get(), L"Information", { Var::fromLong(6) })); // wdVerticalPositionRelativeToPage
    }
    catch (...) { return 0.0; }
}

bool paragraphHasOrphanLastLine(IDispatch* doc, IDispatch* para, long pStart, const std::wstring& text)
{
    int n = (int)text.size();
    if (n < 2) return false;
    double yEnd = verticalPos(doc, pStart + n - 1);
    double yStart = verticalPos(doc, pStart);
    if (std::fabs(yStart - yEnd) <= 1.0) return false; // một dòng
    int lowest = std::max(0, n - 80);
    int boundary = -1;
    for (int i = n - 2; i >= lowest; i--)
    {
        if (std::fabs(verticalPos(doc, pStart + i) - yEnd) > 1.0) { boundary = i; break; }
    }
    if (boundary < 0) return false;
    std::wstring lastLine = trim(text.substr((size_t)(boundary + 1)));
    int words = 0;
    bool inWord = false;
    for (wchar_t c : lastLine)
    {
        if (isWhiteSpace(c)) { inWord = false; }
        else if (!inWord) { inWord = true; words++; }
    }
    return words >= 1 && words <= 2;
}

} // namespace

FitResult fitSelectedParagraphs(IDispatch* app)
{
    Obj doc = activeDocument(app);
    FitResult res;
    Obj sel = prop(app, L"Selection");
    if ((int)longProp(sel.get(), L"Type") == 1)
    {
        res.noSelection = true;
        return res;
    }
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Co vừa đoạn");
    Obj paras = prop(sel.get(), L"Paragraphs");
    int n = countOf(paras.get());
    for (int i = 1; i <= n; i++)
    {
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            long s = longProp(r.get(), L"Start");
            long e = longProp(r.get(), L"End");
            std::wstring text = stripEndMarks(strProp(r.get(), L"Text"));
            if (trim(text).empty()) continue;
            if (e - s - 1 != (long)text.size()) { res.skipped++; continue; }
            Obj font = prop(r.get(), L"Font");
            double baseSpacing = doubleProp(font.get(), L"Spacing");
            if (baseSpacing > 1000 || baseSpacing < -1000) { res.skipped++; continue; }
            if (!paragraphHasOrphanLastLine(doc.get(), p.get(), s, text)) { res.noOrphan++; continue; }
            int lines0 = 0;
            try { lines0 = (int)disp::toLong(disp::call(r.get(), L"ComputeStatistics", { Var::fromLong(1) })); } catch (...) { lines0 = 0; }
            if (lines0 < 1) { res.failed++; continue; }
            bool fitted = false;
            for (int k = 1; k <= 15; k++)
            {
                double target = baseSpacing - 0.1 * k;
                if (target < -1.5 - 1e-6) break;
                disp::putProp(font.get(), L"Spacing", Var::fromDouble(target));
                int lines = 0;
                try { lines = (int)disp::toLong(disp::call(r.get(), L"ComputeStatistics", { Var::fromLong(1) })); } catch (...) { lines = lines0; }
                if (lines < lines0) { fitted = true; break; }
            }
            if (fitted) res.fixed++;
            else
            {
                disp::putProp(font.get(), L"Spacing", Var::fromDouble(baseSpacing));
                res.failed++;
            }
        }
        catch (...) { res.failed++; }
    }
    undo.finish();
    return res;
}

// ======================================================================
// Xóa ký tự thừa trong bảng (dán từ Excel)
// ======================================================================

bool cleanExcelTables(IDispatch* app, int& cellsChanged)
{
    Obj doc = activeDocument(app);
    cellsChanged = 0;
    Obj sel = prop(app, L"Selection");
    IDispatch* tablesPtr = nullptr;
    try
    {
        Obj tables = prop(sel.get(), L"Tables");
        tablesPtr = tables.get();
        // giữ đối tượng Tables sống trong suốt hàm bằng cách sao chép giữ chỗ qua holder bên dưới
        Var hold = tables.holder;
        int tableCount = countOf(tablesPtr);
        if (tableCount <= 0) { (void)hold; return false; }
        ScreenGuard screen(app);
        UndoGuard undo(app, L"Gọt Chữ — Xóa ký tự thừa trong bảng");
        int changed = 0;
        for (int ti = 1; ti <= tableCount; ti++)
        {
            try
            {
                Obj table = item(tablesPtr, ti);
                Obj tr = prop(table.get(), L"Range");
                Obj cells = prop(tr.get(), L"Cells");
                int cellCount = countOf(cells.get());
                for (int ci = cellCount; ci >= 1; ci--)
                {
                    try
                    {
                        Obj cell = item(cells.get(), ci);
                        Obj cr = prop(cell.get(), L"Range");
                        long s = longProp(cr.get(), L"Start");
                        long e = longProp(cr.get(), L"End");
                        std::wstring raw = strProp(cr.get(), L"Text");
                        // bỏ ký hiệu kết thúc ô (\r\a)
                        std::wstring content = raw;
                        if (content.size() >= 2 && content.back() == L'\a' && content[content.size() - 2] == L'\r') content.resize(content.size() - 2);
                        else content = stripEndMarks(content);
                        std::wstring cleaned;
                        cleaned.reserve(content.size());
                        bool prevSpace = false;
                        for (wchar_t c : content)
                        {
                            if (c == 0x00A0 || c == L'\t' || c == 0x0B) c = L' ';
                            if (c == 0x200B || c == 0x200C || c == 0x200D || c == 0xFEFF || c == 0x2060 || c == 0x00AD) continue;
                            if (c == L' ')
                            {
                                if (prevSpace) continue;
                                prevSpace = true;
                                continue;
                            }
                            prevSpace = false;
                            cleaned.push_back(c);
                        }
                        cleaned = trim(cleaned);
                        if (cleaned == content) continue;
                        long end = s + (long)content.size();
                        if (end >= e) continue;
                        replaceRangeText(doc.get(), s, end, cleaned);
                        changed++;
                    }
                    catch (...) {}
                }
            }
            catch (...) {}
        }
        undo.finish();
        cellsChanged = changed;
        return true;
    }
    catch (...) { return false; }
}


// ======================================================================
// Chèn mã QR (qrcodegen của Project Nayuki, MIT) — ảnh PNG nội tuyến
// ======================================================================

namespace {

int getPngEncoderClsid(CLSID* clsid)
{
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    std::vector<BYTE> buf(size);
    Gdiplus::ImageCodecInfo* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, info);
    for (UINT j = 0; j < num; j++)
    {
        if (wcscmp(info[j].MimeType, L"image/png") == 0)
        {
            *clsid = info[j].Clsid;
            return (int)j;
        }
    }
    return -1;
}

} // namespace

bool insertQrCode(IDispatch* app, const std::wstring& text, std::wstring& error)
{
    error.clear();
    try
    {
        Obj doc = activeDocument(app);
        std::string utf8 = util::wideToUtf8(trim(text));
        if (utf8.empty()) { error = loc::t(L"qr.empty"); return false; }
        if (utf8.size() > 800) { error = loc::t(L"qr.too_long"); return false; }

        qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(utf8.c_str(), qrcodegen::QrCode::Ecc::MEDIUM);
        int size = qr.getSize();
        const int margin = 4;
        int modules = size + margin * 2;
        int scale = 8;
        while (modules * scale > 520 && scale > 2) scale--;
        int dim = modules * scale;
        std::vector<uint32_t> bits((size_t)dim * dim, 0xFFFFFFFFu);
        for (int y = 0; y < size; y++)
        {
            for (int x = 0; x < size; x++)
            {
                if (!qr.getModule(x, y)) continue;
                for (int dy = 0; dy < scale; dy++)
                {
                    uint32_t* row = &bits[(size_t)((y + margin) * scale + dy) * dim];
                    for (int dx = 0; dx < scale; dx++) row[(x + margin) * scale + dx] = 0xFF000000u;
                }
            }
        }

        std::wstring dir = util::pathJoin(util::getLocalAppData(), L"Gotchu");
        util::ensureDir(dir);
        std::wstring pngPath = util::pathJoin(dir, L"qr-code-" + std::to_wstring(GetCurrentProcessId()) + L".png");

        Gdiplus::GdiplusStartupInput si;
        ULONG_PTR token = 0;
        if (Gdiplus::GdiplusStartup(&token, &si, nullptr) != Gdiplus::Ok)
        {
            error = L"GDI+ startup failed";
            return false;
        }
        bool saved = false;
        {
            Gdiplus::Bitmap bmp(dim, dim, dim * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(bits.data()));
            CLSID clsid;
            if (bmp.GetLastStatus() == Gdiplus::Ok && getPngEncoderClsid(&clsid) >= 0)
                saved = (bmp.Save(pngPath.c_str(), &clsid, nullptr) == Gdiplus::Ok);
        }
        Gdiplus::GdiplusShutdown(token);
        if (!saved)
        {
            error = L"Could not write PNG";
            return false;
        }

        ScreenGuard screen(app);
        UndoGuard undo(app, L"Gọt Chữ — Chèn mã QR");
        Obj sel = prop(app, L"Selection");
        Obj range = prop(sel.get(), L"Range");
        try { disp::call(range.get(), L"Collapse", { Var::fromLong(0) }); } catch (...) {} // wdCollapseEnd
        Obj shapes = prop(doc.get(), L"InlineShapes");
        Obj shape = callObj(shapes.get(), L"AddPicture", { Var::fromBstr(pngPath), Var::fromBool(false), Var::fromBool(true), Var::fromDispatch(range.get()) });
        try { disp::putProp(shape.get(), L"LockAspectRatio", Var::fromLong(-1)); } catch (...) {}
        const double side = 3.5 * 72.0 / 2.54;
        try
        {
            disp::putProp(shape.get(), L"Width", Var::fromDouble(side));
            disp::putProp(shape.get(), L"Height", Var::fromDouble(side));
        }
        catch (...) {}
        undo.finish();
        DeleteFileW(pngPath.c_str());
        return true;
    }
    catch (const std::exception& ex)
    {
        error = util::utf8ToWide(ex.what());
        return false;
    }
    catch (...)
    {
        error = L"Unknown error";
        return false;
    }
}


// ======================================================================
// Chuyển đổi bảng mã cũ (.VnTime / TCVN3, VNI-Times) sang Unicode
// ======================================================================

namespace {

#include "legacy_tables.inc"

bool lookupSingle(const LegacyMap* map, size_t count, wchar_t c, wchar_t& out)
{
    for (size_t i = 0; i < count; i++)
    {
        if (map[i].from[0] == c && map[i].from[1] == 0)
        {
            out = map[i].to[0];
            return true;
        }
    }
    return false;
}

std::wstring mapTcvn3Text(const std::wstring& text, bool capitals, int& count)
{
    count = 0;
    std::wstring out;
    out.reserve(text.size() + 8);
    const size_t n = _countof(kTcvn3Map);
    for (size_t i = 0; i < text.size();)
    {
        if (text[i] == L'%' && i + 2 < text.size() && text[i + 1] == L'%')
        {
            out += text.substr(i, 3);
            i += 3;
            continue;
        }
        wchar_t mapped = 0;
        if (lookupSingle(kTcvn3Map, n, text[i], mapped))
        {
            if (capitals)
            {
                std::wstring one(1, mapped);
                std::wstring up = toUpper(one);
                if (!up.empty()) mapped = up[0];
            }
            out.push_back(mapped);
            count++;
            i++;
            continue;
        }
        out.push_back(text[i++]);
    }
    return out;
}

std::wstring mapVniText(const std::wstring& text, int& count)
{
    count = 0;
    std::wstring out;
    out.reserve(text.size() + 8);
    const size_t n = _countof(kVniMap);
    for (size_t i = 0; i < text.size();)
    {
        bool matched = false;
        for (size_t k = 0; k < n; k++)
        {
            size_t len = wcslen(kVniMap[k].from);
            if (len == 0 || i + len > text.size()) continue;
            bool ok = true;
            for (size_t j = 0; j < len; j++) if (text[i + j] != kVniMap[k].from[j]) { ok = false; break; }
            if (!ok) continue;
            out += kVniMap[k].to;
            count++;
            i += len;
            matched = true;
            break;
        }
        if (!matched) out.push_back(text[i++]);
    }
    return out;
}

} // namespace

int convertLegacyToUnicode(IDispatch* app, int& charsChanged)
{
    Obj doc = activeDocument(app);
    charsChanged = 0;
    int converted = 0;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Chuyển đổi Unicode");
    Obj paras = prop(doc.get(), L"Paragraphs");
    int n = countOf(paras.get());
    for (int i = n; i >= 1; i--)
    {
        try
        {
            Obj p = item(paras.get(), i);
            Obj r = prop(p.get(), L"Range");
            long s = longProp(r.get(), L"Start");
            long e = longProp(r.get(), L"End");
            std::wstring text = stripEndMarks(strProp(r.get(), L"Text"));
            if (trim(text).empty()) continue;
            std::wstring fname = toLower(trim(strProp(prop(r.get(), L"Font").get(), L"Name")));
            if (fname.empty()) continue;
            bool vni = fname.find(L"vni") != std::wstring::npos;
            bool tcvn = !vni && (fname.find(L"vntime") != std::wstring::npos || fname.find(L"vnarial") != std::wstring::npos ||
                                 fname.find(L"vnhelv") != std::wstring::npos || fname.find(L"vncentury") != std::wstring::npos ||
                                 fname.find(L"vntahoma") != std::wstring::npos || fname.find(L"vnverdana") != std::wstring::npos ||
                                 fname.find(L"vncourier") != std::wstring::npos || fname.rfind(L".vn", 0) == 0);
            if (!vni && !tcvn) continue;
            // Font chữ TCVN3 có hậu tố H (VnTimeH, VnArialH…) hiển thị chữ hoa.
            bool capitals = tcvn && !fname.empty() && fname.back() == L'h';
            int cnt = 0;
            std::wstring next = vni ? mapVniText(text, cnt) : mapTcvn3Text(text, capitals, cnt);
            if (cnt <= 0 || next == text) continue;
            if (e - s - 1 != (long)text.size()) continue;
            if (!applyTextDiff(doc.get(), s, text, next)) continue;
            try
            {
                Obj f = prop(r.get(), L"Font");
                disp::putProp(f.get(), L"Name", Var::fromBstr(L"Times New Roman"));
            }
            catch (...) {}
            converted++;
            charsChanged += cnt;
        }
        catch (...) {}
    }
    undo.finish();
    return converted;
}

} // namespace wt
