#include "word_tools.h"
#include "dispatch.h"
#include "app_error.h"
#include "localization.h"
#include "log.h"
#include "../core/text_util.h"

using namespace gotchu;

namespace wt {
namespace {

using disp::Var;

// Giữ VARIANT sống lâu hơn con trỏ IDispatch* (tránh con trỏ treo sau khi Var tạm bị hủy).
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

Obj prop(IDispatch* parent, const wchar_t* name)
{
    return Obj(disp::getProp(parent, name));
}

Obj callObj(IDispatch* parent, const wchar_t* name, const std::vector<Var>& args)
{
    return Obj(disp::call(parent, name, args));
}

Obj activeDocument(IDispatch* app)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    try
    {
        Obj docs = prop(app, L"Documents");
        int count = (int)disp::toLong(disp::getProp(docs.get(), L"Count"));
        if (count == 0) throw AppError(loc::t(L"err.no_document"));
        Obj doc = prop(app, L"ActiveDocument");
        return doc;
    }
    catch (const AppError&)
    {
        throw;
    }
    catch (const std::exception& ex)
    {
        throw AppError(loc::f(L"err.no_document_detail", { util::utf8ToWide(ex.what()) }));
    }
}

// Gói thao tác vào một bước hoàn tác của Word (nếu Word hỗ trợ UndoRecord).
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

int tableCount(IDispatch* doc)
{
    try
    {
        Obj tables = prop(doc, L"Tables");
        return (int)disp::toLong(disp::getProp(tables.get(), L"Count"));
    }
    catch (...) { return 0; }
}

int imageCount(IDispatch* doc)
{
    try
    {
        Obj shapes = prop(doc, L"InlineShapes");
        return (int)disp::toLong(disp::getProp(shapes.get(), L"Count"));
    }
    catch (...) { return 0; }
}

int countOccurrences(const std::wstring& text, const std::wstring& needle)
{
    if (needle.empty()) return 0;
    int count = 0;
    size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::wstring::npos)
    {
        count++;
        pos += needle.size();
    }
    return count;
}

int highlightTokenInBody(IDispatch* doc, const std::wstring& token)
{
    int count = 0;
    long originalEnd = 0;
    try
    {
        Obj content = prop(doc, L"Content");
        originalEnd = disp::toLong(disp::getProp(content.get(), L"End"));
    }
    catch (...)
    {
        return 0;
    }
    long start = 0;
    while (start < originalEnd)
    {
        long foundEnd = 0;
        try
        {
            Obj range = callObj(doc, L"Range", { Var::fromLong(start), Var::fromLong(originalEnd) });
            Obj find = prop(range.get(), L"Find");
            disp::call(find.get(), L"ClearFormatting");
            disp::putProp(find.get(), L"Text", Var::fromBstr(token));
            disp::putProp(find.get(), L"Forward", Var::fromBool(true));
            disp::putProp(find.get(), L"Wrap", Var::fromLong(0)); // wdFindStop
            disp::putProp(find.get(), L"Format", Var::fromBool(false));
            disp::putProp(find.get(), L"MatchCase", Var::fromBool(false));
            disp::putProp(find.get(), L"MatchWildcards", Var::fromBool(false));
            Var found = disp::call(find.get(), L"Execute");
            if (!disp::toBool(found)) break;
            foundEnd = disp::toLong(disp::getProp(range.get(), L"End"));
            disp::putProp(range.get(), L"HighlightColorIndex", Var::fromLong(7)); // wdYellow
            count++;
            if (foundEnd <= start) break;
            start = foundEnd;
        }
        catch (...)
        {
            break;
        }
    }
    return count;
}

} // namespace

std::wstring selectionText(IDispatch* app)
{
    if (!app) return L"";
    try
    {
        Obj sel = prop(app, L"Selection");
        std::wstring text = disp::toString(disp::getProp(sel.get(), L"Text"));
        while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L'\a' || text.back() == 0x0007))
            text.pop_back();
        return trim(text);
    }
    catch (...)
    {
        return L"";
    }
}

bool insertMoneyReading(IDispatch* app, const std::wstring& reading, std::wstring& error)
{
    error.clear();
    if (!app) { error = loc::t(L"err.not_connected"); return false; }
    try
    {
        Obj doc = activeDocument(app);
        (void)doc;
        Obj sel = prop(app, L"Selection");
        disp::call(sel.get(), L"Collapse", { Var::fromLong(0) }); // wdCollapseEnd
        std::wstring text = L" (" + reading + L")";
        disp::call(sel.get(), L"TypeText", { Var::fromBstr(text) });
        return true;
    }
    catch (const AppError& ex)
    {
        error = ex.wideMessage;
    }
    catch (const std::exception& ex)
    {
        error = util::utf8ToWide(ex.what());
    }
    catch (...)
    {
        error = L"Unknown error";
    }
    return false;
}

int countTables(IDispatch* app)
{
    if (!app) return 0;
    try
    {
        Obj doc = activeDocument(app);
        return tableCount(doc.get());
    }
    catch (...)
    {
        return 0;
    }
}

int centerTables(IDispatch* app)
{
    Obj doc = activeDocument(app);
    Obj tables = prop(doc.get(), L"Tables");
    int count = (int)disp::toLong(disp::getProp(tables.get(), L"Count"));
    if (count <= 0) return 0;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Căn giữa bảng");
    int applied = 0;
    for (int i = 1; i <= count; i++)
    {
        try
        {
            Obj table = callObj(tables.get(), L"Item", { Var::fromLong(i) });
            Obj rows = prop(table.get(), L"Rows");
            disp::putProp(rows.get(), L"Alignment", Var::fromLong(1)); // wdAlignRowCenter
            try { disp::putProp(table.get(), L"AllowAutoFit", Var::fromBool(true)); } catch (...) {}
            disp::call(table.get(), L"AutoFitBehavior", { Var::fromLong(1) }); // wdAutoFitWindow
            applied++;
        }
        catch (const std::exception& ex)
        {
            logx::info(L"Bỏ qua bảng không căn giữa được: " + util::utf8ToWide(ex.what()));
        }
    }
    undo.finish();
    return applied;
}

int countInlineImages(IDispatch* app)
{
    if (!app) return 0;
    try
    {
        Obj doc = activeDocument(app);
        return imageCount(doc.get());
    }
    catch (...)
    {
        return 0;
    }
}

int centerImages(IDispatch* app)
{
    Obj doc = activeDocument(app);
    Obj shapes = prop(doc.get(), L"InlineShapes");
    int count = (int)disp::toLong(disp::getProp(shapes.get(), L"Count"));
    if (count <= 0) return 0;

    double usableWidth = 0;
    try
    {
        Obj sections = prop(doc.get(), L"Sections");
        Obj section = callObj(sections.get(), L"Item", { Var::fromLong(1) });
        Obj setup = prop(section.get(), L"PageSetup");
        double pageWidth = disp::toDouble(disp::getProp(setup.get(), L"PageWidth"));
        double left = disp::toDouble(disp::getProp(setup.get(), L"LeftMargin"));
        double right = disp::toDouble(disp::getProp(setup.get(), L"RightMargin"));
        usableWidth = pageWidth - left - right;
        if (usableWidth <= 0) usableWidth = 0;
    }
    catch (...) { usableWidth = 0; }

    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Căn giữa ảnh");
    int applied = 0;
    for (int i = 1; i <= count; i++)
    {
        try
        {
            Obj shape = callObj(shapes.get(), L"Item", { Var::fromLong(i) });
            try { disp::putProp(shape.get(), L"LockAspectRatio", Var::fromLong(-1)); } catch (...) {}
            if (usableWidth > 0)
            {
                double width = disp::toDouble(disp::getProp(shape.get(), L"Width"));
                if (width > usableWidth + 0.5)
                    disp::putProp(shape.get(), L"Width", Var::fromDouble(usableWidth));
            }
            Obj range = prop(shape.get(), L"Range");
            Obj paragraphs = prop(range.get(), L"Paragraphs");
            Obj para = callObj(paragraphs.get(), L"Item", { Var::fromLong(1) });
            Obj fmt = prop(para.get(), L"Format");
            disp::putProp(fmt.get(), L"Alignment", Var::fromLong(1)); // wdAlignParagraphCenter
            applied++;
        }
        catch (const std::exception& ex)
        {
            logx::info(L"Bỏ qua ảnh không căn giữa được: " + util::utf8ToWide(ex.what()));
        }
    }
    undo.finish();
    return applied;
}

int repeatHeaderRows(IDispatch* app)
{
    Obj doc = activeDocument(app);
    Obj tables = prop(doc.get(), L"Tables");
    int count = (int)disp::toLong(disp::getProp(tables.get(), L"Count"));
    if (count <= 0) return 0;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Lặp dòng tiêu đề bảng");
    int applied = 0;
    for (int i = 1; i <= count; i++)
    {
        try
        {
            Obj table = callObj(tables.get(), L"Item", { Var::fromLong(i) });
            Obj rows = prop(table.get(), L"Rows");
            int rowCount = (int)disp::toLong(disp::getProp(rows.get(), L"Count"));
            if (rowCount < 1) continue;
            Obj firstRow = callObj(rows.get(), L"Item", { Var::fromLong(1) });
            disp::putProp(firstRow.get(), L"HeadingFormat", Var::fromLong(-1));
            applied++;
        }
        catch (const std::exception& ex)
        {
            logx::info(L"Bỏ qua bảng không lặp được dòng tiêu đề: " + util::utf8ToWide(ex.what()));
        }
    }
    undo.finish();
    return applied;
}

int alignSelectionTables(IDispatch* app, bool centerBoth)
{
    Obj sel = prop(app, L"Selection");
    int count = 0;
    try
    {
        Obj tables = prop(sel.get(), L"Tables");
        count = (int)disp::toLong(disp::getProp(tables.get(), L"Count"));
        if (count <= 0) return 0;
        ScreenGuard screen(app);
        UndoGuard undo(app, centerBoth ? L"Gọt Chữ — Căn giữa ô" : L"Gọt Chữ — Căn trên ô");
        int applied = 0;
        for (int i = 1; i <= count; i++)
        {
            try
            {
                Obj table = callObj(tables.get(), L"Item", { Var::fromLong(i) });
                Obj range = prop(table.get(), L"Range");
                Obj cells = prop(range.get(), L"Cells");
                int cellCount = (int)disp::toLong(disp::getProp(cells.get(), L"Count"));
                for (int c = 1; c <= cellCount; c++)
                {
                    try
                    {
                        Obj cell = callObj(cells.get(), L"Item", { Var::fromLong(c) });
                        disp::putProp(cell.get(), L"VerticalAlignment", Var::fromLong(centerBoth ? 1 : 0));
                        if (centerBoth)
                        {
                            Obj cr = prop(cell.get(), L"Range");
                            Obj fmt = prop(cr.get(), L"ParagraphFormat");
                            disp::putProp(fmt.get(), L"Alignment", Var::fromLong(1));
                        }
                    }
                    catch (...) {}
                }
                applied++;
            }
            catch (const std::exception& ex)
            {
                logx::info(L"Bỏ qua bảng không căn ô được: " + util::utf8ToWide(ex.what()));
            }
        }
        undo.finish();
        return applied;
    }
    catch (...)
    {
        return 0;
    }
}

int keepWithNext(IDispatch* app)
{
    Obj sel = prop(app, L"Selection");
    Obj paragraphs = prop(sel.get(), L"Paragraphs");
    int count = (int)disp::toLong(disp::getProp(paragraphs.get(), L"Count"));
    if (count <= 0) return 0;
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Giữ cùng đoạn sau");
    int applied = 0;
    for (int i = 1; i <= count; i++)
    {
        try
        {
            Obj para = callObj(paragraphs.get(), L"Item", { Var::fromLong(i) });
            Obj fmt = prop(para.get(), L"Format");
            disp::putProp(fmt.get(), L"KeepWithNext", Var::fromLong(-1));
            applied++;
        }
        catch (...) {}
    }
    undo.finish();
    return applied;
}

int countPlaceholders(IDispatch* app)
{
    if (!app) return 0;
    try
    {
        Obj doc = activeDocument(app);
        Obj content = prop(doc.get(), L"Content");
        std::wstring text = disp::toString(disp::getProp(content.get(), L"Text"));
        return countOccurrences(text, L"...") + countOccurrences(text, L"…");
    }
    catch (...)
    {
        return 0;
    }
}

int highlightPlaceholders(IDispatch* app)
{
    Obj doc = activeDocument(app);
    ScreenGuard screen(app);
    UndoGuard undo(app, L"Gọt Chữ — Tô vàng chỗ chống");
    int count = highlightTokenInBody(doc.get(), L"...");
    count += highlightTokenInBody(doc.get(), L"…");
    undo.finish();
    return count;
}

} // namespace wt
