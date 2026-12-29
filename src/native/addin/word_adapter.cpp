#include "word_adapter.h"
#include "dispatch.h"
#include "app_error.h"
#include "localization.h"
#include "log.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include <algorithm>

namespace wd {

using disp::Var;

static IDispatch* requireObj(const Var& holder)
{
    IDispatch* obj = disp::asDispatch(holder.v);
    if (!obj) throw std::runtime_error("Expected an object value from Word.");
    return obj;
}

static bool isBlank(const std::wstring& text)
{
    return text.empty() || trim(text).empty();
}

// Số revision (Track Changes) trong tài liệu; -1 nếu không đọc được.
static int revisionCount(IDispatch* doc)
{
    try
    {
        Var revsVar = disp::getProp(doc, L"Revisions");
        IDispatch* revs = disp::asDispatch(revsVar.v);
        if (!revs) return 0;
        long n = disp::toLong(disp::getProp(revs, L"Count"));
        return n > 0 ? (int)n : 0;
    }
    catch (...)
    {
        return -1;
    }
}

// Bật Track Changes (và TrackFormatting từ Word 2007+) trong lúc ghi rồi khôi phục
// đúng trạng thái cũ, kể cả khi có lỗi giữa chừng.
struct TrackGuard
{
    IDispatch* doc = nullptr;
    bool active = false;
    bool oldTrack = false;
    bool hasFormatting = false;
    bool oldFormatting = false;

    void enable(IDispatch* d, bool trackBefore)
    {
        doc = d;
        oldTrack = trackBefore;
        active = true;
        try
        {
            oldFormatting = disp::toBool(disp::getProp(doc, L"TrackFormatting"));
            hasFormatting = true;
        }
        catch (...)
        {
            hasFormatting = false;
        }
        disp::putProp(doc, L"TrackRevisions", Var::fromBool(true));
        if (hasFormatting)
        {
            try { disp::putProp(doc, L"TrackFormatting", Var::fromBool(true)); }
            catch (const std::exception& ex) { logx::info(L"Không đặt được TrackFormatting: " + util::utf8ToWide(ex.what())); }
        }
    }

    void restore()
    {
        if (!active) return;
        active = false;
        if (!doc) return;
        if (hasFormatting)
        {
            try { disp::putProp(doc, L"TrackFormatting", Var::fromBool(oldFormatting)); }
            catch (const std::exception& ex) { logx::error(L"Không khôi phục được TrackFormatting", util::utf8ToWide(ex.what())); }
        }
        try { disp::putProp(doc, L"TrackRevisions", Var::fromBool(oldTrack)); }
        catch (const std::exception& ex) { logx::error(L"Không khôi phục được TrackRevisions", util::utf8ToWide(ex.what())); }
    }

    ~TrackGuard() { restore(); }
};

std::wstring cleanParagraphText(const std::wstring& raw)
{
    size_t n = raw.size();
    while (n > 0)
    {
        wchar_t c = raw[n - 1];
        if (c == L'\r' || c == L'\n' || c == L'\a' || c == 0x0007) n--;
        else break;
    }
    return raw.substr(0, n);
}

HWND ownerWindow(IDispatch* app)
{
    if (!app) return nullptr;
    try
    {
        Var windowVar = disp::getProp(app, L"ActiveWindow");
        IDispatch* window = disp::asDispatch(windowVar.v);
        if (!window) return nullptr;
        long hwndValue = disp::toLong(disp::getProp(window, L"Hwnd"));
        return (HWND)(INT_PTR)(DWORD)(ULONG_PTR)hwndValue;
    }
    catch (...)
    {
        return nullptr;
    }
}

static Var activeDocument(IDispatch* app)
{
    try
    {
        Var docsVar = disp::getProp(app, L"Documents");
        IDispatch* docs = requireObj(docsVar);
        int count = (int)disp::toLong(disp::getProp(docs, L"Count"));
        if (count == 0) throw AppError(loc::t(L"err.no_document"));
        Var docVar = disp::getProp(app, L"ActiveDocument");
        if (!disp::asDispatch(docVar.v)) throw AppError(loc::t(L"err.no_document"));
        return docVar;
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

const wchar_t* const kStandardVariableName = L"GotchuStandard";

std::wstring readDocumentStandard(IDispatch* app)
{
    if (!app) return L"";
    try
    {
        Var docVar = activeDocument(app);
        IDispatch* doc = requireObj(docVar);
        Var varsVar = disp::getProp(doc, L"Variables");
        IDispatch* vars = disp::asDispatch(varsVar.v);
        if (!vars) return L"";
        long count = disp::toLong(disp::getProp(vars, L"Count"));
        for (long i = 1; i <= count; i++)
        {
            Var itemVar = disp::call(vars, L"Item", { Var::fromLong(i) });
            IDispatch* item = disp::asDispatch(itemVar.v);
            if (!item) continue;
            std::wstring name = trim(disp::toString(disp::getProp(item, L"Name")));
            if (_wcsicmp(name.c_str(), kStandardVariableName) == 0)
                return toLower(trim(disp::toString(disp::getProp(item, L"Value"))));
        }
    }
    catch (...)
    {
    }
    return L"";
}

void writeDocumentStandard(IDispatch* app, const std::wstring& key)
{
    if (!app) return;
    try
    {
        Var docVar = activeDocument(app);
        IDispatch* doc = requireObj(docVar);
        Var varsVar = disp::getProp(doc, L"Variables");
        IDispatch* vars = disp::asDispatch(varsVar.v);
        if (!vars) return;
        IDispatch* existing = nullptr;
        Var existingVar;
        long count = disp::toLong(disp::getProp(vars, L"Count"));
        for (long i = 1; i <= count; i++)
        {
            Var itemVar = disp::call(vars, L"Item", { Var::fromLong(i) });
            IDispatch* item = disp::asDispatch(itemVar.v);
            if (!item) continue;
            std::wstring name = trim(disp::toString(disp::getProp(item, L"Name")));
            if (_wcsicmp(name.c_str(), kStandardVariableName) == 0)
            {
                existing = item;
                existingVar = itemVar;
                break;
            }
        }
        if (existing)
        {
            if (key.empty())
            {
                // Xóa biến nếu Word cho phép; nếu không, để giá trị rỗng (đọc lên coi như chưa lưu).
                try { disp::call(existing, L"Delete"); }
                catch (...) { try { disp::putProp(existing, L"Value", Var::fromBstr(L"")); } catch (...) {} }
            }
            else
            {
                disp::putProp(existing, L"Value", Var::fromBstr(key));
            }
            return;
        }
        if (key.empty()) return;
        disp::call(vars, L"Add", { Var::fromBstr(kStandardVariableName), Var::fromBstr(key) });
    }
    catch (const std::exception& ex)
    {
        logx::error(L"Không ghi được document variable", util::utf8ToWide(ex.what()));
    }
    catch (...)
    {
    }
}

struct TextSpan { int start; int end; };

// Các vùng bookmark đánh dấu bỏ qua. Word không cho đặt tên bookmark có dấu gạch nối,
// nên tên thực tế trong Word là gotchu_skip; vẫn nhận thêm gotchu-skip nếu tài liệu có.
static std::vector<TextSpan> skipBookmarkSpans(IDispatch* doc)
{
    std::vector<TextSpan> spans;
    try
    {
        Var bmsVar = disp::getProp(doc, L"Bookmarks");
        IDispatch* bms = disp::asDispatch(bmsVar.v);
        if (!bms) return spans;
        int count = (int)disp::toLong(disp::getProp(bms, L"Count"));
        for (int i = 1; i <= count; i++)
        {
            Var bmVar = disp::call(bms, L"Item", { Var::fromLong(i) });
            IDispatch* bm = disp::asDispatch(bmVar.v);
            if (!bm) continue;
            std::wstring name = disp::toString(disp::getProp(bm, L"Name"));
            if (_wcsicmp(name.c_str(), L"gotchu_skip") != 0 && _wcsicmp(name.c_str(), L"gotchu-skip") != 0) continue;
            int start = (int)disp::toLong(disp::getProp(bm, L"Start"));
            int end = (int)disp::toLong(disp::getProp(bm, L"End"));
            if (end > start)
            {
                TextSpan s;
                s.start = start;
                s.end = end;
                spans.push_back(s);
            }
        }
    }
    catch (...)
    {
    }
    return spans;
}

// Đoạn có tô nền vàng (wdYellow = 7) hay có phần được tô vàng (HighlightColorIndex trả về wdUndefined).
static bool hasYellowHighlight(IDispatch* range)
{
    try
    {
        long index = disp::toLong(disp::getProp(range, L"HighlightColorIndex"));
        if (index == 7) return true;
        if (index != 9999999) return false;
        Var wordsVar = disp::getProp(range, L"Words");
        IDispatch* words = disp::asDispatch(wordsVar.v);
        if (!words) return false;
        int count = (int)disp::toLong(disp::getProp(words, L"Count"));
        for (int i = 1; i <= count; i++)
        {
            Var wVar = disp::call(words, L"Item", { Var::fromLong(i) });
            IDispatch* w = disp::asDispatch(wVar.v);
            if (!w) continue;
            if ((int)disp::toLong(disp::getProp(w, L"HighlightColorIndex")) == 7) return true;
        }
    }
    catch (...)
    {
    }
    return false;
}

static const wchar_t kHiddenMarker = 0xFFFC;

static std::wstring stripHiddenMarkers(const std::wstring& s)
{
    if (s.find(kHiddenMarker) == std::wstring::npos) return s;
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) if (c != kHiddenMarker) out.push_back(c);
    return out;
}

// Tìm vị trí tuyệt đối (trong story) của các ký tự ẩn không xuất hiện trong Range.Text
// (footnote/endnote reference mark, neo hình nội tuyến...). visibleLenTo(k) = số ký tự hiển thị
// trong [baseStart, baseStart + k).
template <typename Fn>
static std::vector<int> findHiddenPositions(int baseStart, int span, int hiddenCount, Fn visibleLenTo)
{
    std::vector<int> positions;
    int found = 0;
    int searchFrom = 1;
    while (found < hiddenCount && searchFrom <= span)
    {
        int lo = searchFrom, hi = span, ans = span;
        while (lo <= hi)
        {
            int mid = lo + (hi - lo) / 2;
            int hp = mid - visibleLenTo(mid);
            if (hp > found) { ans = mid; hi = mid - 1; }
            else lo = mid + 1;
        }
        int k = ans;
        int hpK = k - visibleLenTo(k);
        int hpPrev = (k - 1) - visibleLenTo(k - 1);
        int d = hpK - hpPrev;
        if (d < 1) d = 1;
        for (int j = 0; j < d && found < hiddenCount; j++)
        {
            positions.push_back(baseStart + k - d + j);
            found++;
        }
        searchFrom = k + 1;
    }
    return positions;
}

// Dựng lại text của story có chèn kHiddenMarker tại các vị trí ký tự ẩn để toạ độ 1:1 với Word.
template <typename Fn>
static void buildMappedText(const std::wstring& raw, int baseStart, int span, Fn visibleLenTo,
                            std::wstring& mapped, std::vector<int>& posMap)
{
    mapped.clear();
    posMap.clear();
    int hidden = span - (int)raw.size();
    if (hidden <= 0)
    {
        mapped = raw;
        return;
    }
    std::vector<int> hiddenAbs = findHiddenPositions(baseStart, span, hidden, visibleLenTo);
    if (hiddenAbs.empty())
    {
        mapped = raw;
        return;
    }
    mapped.reserve(raw.size() + hiddenAbs.size());
    posMap.reserve(raw.size() + hiddenAbs.size());
    size_t hk = 0, ri = 0;
    for (int pos = baseStart; pos < baseStart + span; pos++)
    {
        if (hk < hiddenAbs.size() && hiddenAbs[hk] == pos)
        {
            mapped.push_back(kHiddenMarker);
            posMap.push_back(pos);
            hk++;
        }
        else if (ri < raw.size())
        {
            mapped.push_back(raw[ri]);
            posMap.push_back(pos);
            ri++;
        }
    }
}

static bool isTrailingParagraphMark(wchar_t c)
{
    return c == L'\r' || c == L'\n' || c == L'\a' || c == 0x0007;
}

// Toạ độ tuyệt đối của ký tự thứ idx trong p.text (hoặc vị trí chèn nếu idx == text.size()).
static int absPosAt(const ParagraphSnapshot& p, int idx)
{
    if (!p.posMap.empty())
    {
        if (idx < (int)p.posMap.size()) return p.posMap[(size_t)idx];
        return p.endPos;
    }
    return p.start + idx;
}

// Đổi hunk (toạ độ trong p.text) sang khoảng tuyệt đối trong story để tạo Range / kiểm tra.
static void hunkAbsRange(const ParagraphSnapshot& p, const Hunk& h, int& absStart, int& absEnd)
{
    absStart = absPosAt(p, h.start);
    absEnd = h.end > h.start ? absPosAt(p, h.end - 1) + 1 : absStart;
}

static disp::Var makeRangeFromBase(IDispatch* base, int start, int end)
{
    if (!base) throw std::runtime_error("Missing story range");
    disp::Var dup = disp::call(base, L"Duplicate", {});
    IDispatch* range = disp::asDispatch(dup.v);
    if (!range) throw std::runtime_error("Range.Duplicate failed");
    disp::call(range, L"SetRange", { disp::Var::fromLong(start), disp::Var::fromLong(end) });
    return dup;
}

// Tạo Range con trong đúng story của đoạn (bài chính dùng doc.Range; story khác dùng base Range + SetRange).
static disp::Var makeParagraphRange(IDispatch* doc, const ParagraphSnapshot& p, int start, int end)
{
    if (p.origin == ParagraphOrigin::Body)
        return disp::call(doc, L"Range", { disp::Var::fromLong(start), disp::Var::fromLong(end) });
    IDispatch* base = disp::asDispatch(p.baseRange.v);
    if (!base) throw AppError(loc::t(L"err.position_mismatch"));
    return makeRangeFromBase(base, start, end);
}

// Tách text của một story thành từng đoạn (theo '\r' và dấu ô bảng '\a'), giữ nguyên '\v'.
// Mỗi đoạn lưu toạ độ tuyệt đối (hoặc posMap khi có ký tự ẩn) + baseRange để kiểm tra/ghi bằng Range con.
static void appendStoryParagraphs(std::vector<ParagraphSnapshot>& out, IDispatch* base, ParagraphOrigin origin,
                                  int originIndex, int originSlot, const SkipOptions& skip, int& skippedExtra)
{
    if (!base) return;
    std::wstring raw = disp::toString(disp::getProp(base, L"Text"));
    if (raw.empty()) return;
    int baseStart = (int)disp::toLong(disp::getProp(base, L"Start"));
    int baseEnd = (int)disp::toLong(disp::getProp(base, L"End"));
    int span = baseEnd - baseStart;
    if (span <= 0) return;
    bool hasHidden = span > (int)raw.size();
    std::wstring mapped = raw;
    std::vector<int> mapAll;
    if (hasHidden)
    {
        auto visibleLenTo = [base, baseStart](int k) -> int
        {
            disp::Var sub = makeRangeFromBase(base, baseStart, baseStart + k);
            return (int)disp::toString(disp::getProp(disp::asDispatch(sub.v), L"Text")).size();
        };
        buildMappedText(raw, baseStart, span, visibleLenTo, mapped, mapAll);
        hasHidden = !mapAll.empty() && mapAll.size() == mapped.size();
    }
    if (mapped.empty()) return;
    auto emit = [&](size_t segStart, size_t segEnd)
    {
        if (segEnd <= segStart) return;
        ParagraphSnapshot p;
        p.text.assign(mapped, segStart, segEnd - segStart);
        if (hasHidden)
        {
            p.posMap.assign(mapAll.begin() + (std::ptrdiff_t)segStart, mapAll.begin() + (std::ptrdiff_t)segEnd);
            p.start = p.posMap.front();
            p.endPos = p.posMap.back() + 1;
        }
        else
        {
            p.start = baseStart + (int)segStart;
            p.endPos = baseStart + (int)segEnd;
        }
        p.rangeEnd = p.endPos;
        p.origin = origin;
        p.originIndex = originIndex;
        p.originSlot = originSlot;
        p.baseRange = disp::Var::fromDispatch(base);
        if (skip.yellowHighlight)
        {
            try
            {
                disp::Var sub = makeRangeFromBase(base, p.start, p.endPos);
                p.skipped = hasYellowHighlight(disp::asDispatch(sub.v));
            }
            catch (...)
            {
                p.skipped = false;
            }
        }
        if (p.skipped) skippedExtra++;
        out.push_back(std::move(p));
    };
    size_t segStart = 0;
    for (size_t i = 0; i < mapped.size(); i++)
    {
        if (mapped[i] == L'\r' || mapped[i] == L'\a')
        {
            emit(segStart, i);
            segStart = i + 1;
        }
    }
    emit(segStart, mapped.size());
}

static void collectFootnotesOrEndnotes(IDispatch* doc, bool footnotes, const SkipOptions& skip, WordSnapshot& snapshot)
{
    const wchar_t* collName = footnotes ? L"Footnotes" : L"Endnotes";
    ParagraphOrigin origin = footnotes ? ParagraphOrigin::Footnote : ParagraphOrigin::Endnote;
    try
    {
        disp::Var collVar = disp::getProp(doc, collName);
        IDispatch* coll = disp::asDispatch(collVar.v);
        if (!coll) return;
        long count = disp::toLong(disp::getProp(coll, L"Count"));
        for (long i = 1; i <= count; i++)
        {
            try
            {
                disp::Var itemVar = disp::call(coll, L"Item", { disp::Var::fromLong(i) });
                IDispatch* item = disp::asDispatch(itemVar.v);
                if (!item) continue;
                disp::Var rangeVar = disp::getProp(item, L"Range");
                IDispatch* range = disp::asDispatch(rangeVar.v);
                if (!range) continue;
                appendStoryParagraphs(snapshot.extraParagraphs, range, origin, (int)i, 0, skip, snapshot.extraSkippedParagraphs);
            }
            catch (const std::exception& ex)
            {
                logx::error(footnotes ? L"Không đọc được footnote" : L"Không đọc được endnote", util::utf8ToWide(ex.what()));
            }
        }
    }
    catch (const std::exception& ex)
    {
        logx::error(footnotes ? L"Không đọc được Footnotes" : L"Không đọc được Endnotes", util::utf8ToWide(ex.what()));
    }
}

static void collectShapeText(IDispatch* shape, int depth, int& textBoxOrdinal, const SkipOptions& skip, WordSnapshot& snapshot)
{
    if (!shape || depth > 6) return;
    try
    {
        long type = 0;
        try { type = disp::toLong(disp::getProp(shape, L"Type")); } catch (...) {}
        if (type == 6) // msoGroup: duyệt các hình con (text box nằm trong nhóm)
        {
            disp::Var itemsVar = disp::getProp(shape, L"GroupItems");
            IDispatch* items = disp::asDispatch(itemsVar.v);
            if (items)
            {
                long count = disp::toLong(disp::getProp(items, L"Count"));
                for (long i = 1; i <= count; i++)
                {
                    try
                    {
                        disp::Var itemVar = disp::call(items, L"Item", { disp::Var::fromLong(i) });
                        collectShapeText(disp::asDispatch(itemVar.v), depth + 1, textBoxOrdinal, skip, snapshot);
                    }
                    catch (const std::exception& ex)
                    {
                        logx::error(L"Không đọc được group item", util::utf8ToWide(ex.what()));
                    }
                }
            }
            return;
        }
        disp::Var tfVar = disp::getProp(shape, L"TextFrame");
        IDispatch* tf = disp::asDispatch(tfVar.v);
        if (!tf) return;
        bool hasText = false;
        try { hasText = disp::toBool(disp::getProp(tf, L"HasText")); } catch (...) { hasText = false; }
        if (!hasText) return;
        disp::Var trVar = disp::getProp(tf, L"TextRange");
        IDispatch* tr = disp::asDispatch(trVar.v);
        if (!tr) return;
        textBoxOrdinal++;
        appendStoryParagraphs(snapshot.extraParagraphs, tr, ParagraphOrigin::TextBox, textBoxOrdinal, 0, skip,
                              snapshot.extraSkippedParagraphs);
    }
    catch (const std::exception& ex)
    {
        logx::error(L"Không đọc được shape", util::utf8ToWide(ex.what()));
    }
}

static void collectTextBoxes(IDispatch* doc, const SkipOptions& skip, WordSnapshot& snapshot)
{
    int textBoxOrdinal = 0;
    try
    {
        disp::Var shapesVar = disp::getProp(doc, L"Shapes");
        IDispatch* shapes = disp::asDispatch(shapesVar.v);
        if (!shapes) return;
        long count = disp::toLong(disp::getProp(shapes, L"Count"));
        for (long i = 1; i <= count; i++)
        {
            try
            {
                disp::Var shapeVar = disp::call(shapes, L"Item", { disp::Var::fromLong(i) });
                collectShapeText(disp::asDispatch(shapeVar.v), 0, textBoxOrdinal, skip, snapshot);
            }
            catch (const std::exception& ex)
            {
                logx::error(L"Không đọc được shape", util::utf8ToWide(ex.what()));
            }
        }
    }
    catch (const std::exception& ex)
    {
        logx::error(L"Không đọc được Shapes", util::utf8ToWide(ex.what()));
    }
}

// Header/footer đã có nội dung (tùy chọn): đọc cả 3 loại (primary, first page, even pages) của từng section,
// bỏ qua header/footer đang LinkToPrevious để không xử lý trùng story với section trước.
static void collectHeadersFooters(IDispatch* doc, const SkipOptions& skip, WordSnapshot& snapshot)
{
    try
    {
        disp::Var sectionsVar = disp::getProp(doc, L"Sections");
        IDispatch* sections = disp::asDispatch(sectionsVar.v);
        if (!sections) return;
        long sectionCount = disp::toLong(disp::getProp(sections, L"Count"));
        for (long s = 1; s <= sectionCount; s++)
        {
            disp::Var secVar = disp::call(sections, L"Item", { disp::Var::fromLong(s) });
            IDispatch* section = disp::asDispatch(secVar.v);
            if (!section) continue;
            for (int isFooter = 0; isFooter <= 1; isFooter++)
            {
                for (int kind = 1; kind <= 3; kind++)
                {
                    try
                    {
                        disp::Var collVar = disp::getProp(section, isFooter ? L"Footers" : L"Headers");
                        IDispatch* coll = disp::asDispatch(collVar.v);
                        if (!coll) continue;
                        disp::Var hfVar = disp::call(coll, L"Item", { disp::Var::fromLong(kind) });
                        IDispatch* hf = disp::asDispatch(hfVar.v);
                        if (!hf) continue;
                        if (s > 1)
                        {
                            bool linked = false;
                            try { linked = disp::toBool(disp::getProp(hf, L"LinkToPrevious")); } catch (...) { linked = false; }
                            if (linked) continue;
                        }
                        disp::Var rangeVar = disp::getProp(hf, L"Range");
                        IDispatch* range = disp::asDispatch(rangeVar.v);
                        if (!range) continue;
                        appendStoryParagraphs(snapshot.extraParagraphs, range,
                                              isFooter ? ParagraphOrigin::Footer : ParagraphOrigin::Header,
                                              (int)s, kind, skip, snapshot.extraSkippedParagraphs);
                    }
                    catch (const std::exception& ex)
                    {
                        logx::error(isFooter ? L"Không đọc được footer" : L"Không đọc được header", util::utf8ToWide(ex.what()));
                    }
                }
            }
        }
    }
    catch (const std::exception& ex)
    {
        logx::error(L"Không đọc được Sections (header/footer)", util::utf8ToWide(ex.what()));
    }
}

WordSnapshot readSnapshot(IDispatch* app, bool useSelection, bool includeLayoutInfo, const SkipOptions& skip, bool fixHeadersFooters, bool ignorePendingRevisions)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    Var docVar = activeDocument(app);
    IDispatch* doc = requireObj(docVar);
    if (!ignorePendingRevisions && revisionCount(doc) > 0) throw AppError(loc::t(L"err.pending_revisions"));

    WordSnapshot snapshot;
    snapshot.isSelection = useSelection;
    Var paragraphsVar;
    std::vector<TextSpan> bookmarkSpans;
    if (skip.bookmark) bookmarkSpans = skipBookmarkSpans(doc);

    if (useSelection)
    {
        Var selectionVar = disp::getProp(app, L"Selection");
        IDispatch* selection = requireObj(selectionVar);
        int storyType = (int)disp::toLong(disp::getProp(selection, L"StoryType"));
        if (storyType != 1) throw AppError(loc::t(L"err.selection_story"));
        int selType = (int)disp::toLong(disp::getProp(selection, L"Type"));
        std::wstring selText = disp::toString(disp::getProp(selection, L"Text"));
        if (selType == 1 || isBlank(selText)) throw AppError(loc::t(L"err.no_selection"));
        paragraphsVar = disp::getProp(selection, L"Paragraphs");
    }
    else
    {
        paragraphsVar = disp::getProp(doc, L"Paragraphs");
    }

    IDispatch* paragraphs = requireObj(paragraphsVar);
    int count = (int)disp::toLong(disp::getProp(paragraphs, L"Count"));
    std::wstring all;
    std::wstring processable;
    bool firstAll = true;
    bool firstProcessable = true;
    for (int i = 1; i <= count; i++)
    {
        Var paragraphVar = disp::call(paragraphs, L"Item", { Var::fromLong(i) });
        IDispatch* paragraph = requireObj(paragraphVar);
        Var rangeVar = disp::getProp(paragraph, L"Range");
        IDispatch* range = requireObj(rangeVar);
        std::wstring raw = disp::toString(disp::getProp(range, L"Text"));

        ParagraphSnapshot item;
        int pStart = (int)disp::toLong(disp::getProp(range, L"Start"));
        int pEnd = (int)disp::toLong(disp::getProp(range, L"End"));
        int span = pEnd - pStart;
        std::wstring mapped = raw;
        std::vector<int> mapAll;
        bool hasHidden = span > (int)raw.size();
        if (hasHidden)
        {
            auto visibleLenTo = [doc, pStart](int k) -> int
            {
                disp::Var prefix = disp::call(doc, L"Range", { disp::Var::fromLong(pStart), disp::Var::fromLong(pStart + k) });
                return (int)disp::toString(disp::getProp(disp::asDispatch(prefix.v), L"Text")).size();
            };
            buildMappedText(raw, pStart, span, visibleLenTo, mapped, mapAll);
            hasHidden = !mapAll.empty() && mapAll.size() == mapped.size();
        }
        size_t keep = mapped.size();
        while (keep > 0 && isTrailingParagraphMark(mapped[keep - 1])) keep--;
        item.text = mapped.substr(0, keep);
        item.start = pStart;
        item.rangeEnd = pEnd;
        if (hasHidden)
        {
            item.posMap.assign(mapAll.begin(), mapAll.begin() + (std::ptrdiff_t)keep);
            if (!item.posMap.empty())
            {
                item.start = item.posMap.front();
                item.endPos = item.posMap.back() + 1;
            }
            else
            {
                item.endPos = pStart;
            }
        }
        else
        {
            item.start = pStart;
            item.endPos = pStart + (int)keep;
        }

        bool skipped = false;
        if (skip.yellowHighlight && hasYellowHighlight(range)) skipped = true;
        if (!skipped && !bookmarkSpans.empty())
        {
            for (const TextSpan& span : bookmarkSpans)
            {
                if (item.start < span.end && span.start < item.rangeEnd) { skipped = true; break; }
            }
        }
        item.skipped = skipped;

        if (includeLayoutInfo)
        {
            item.inTable = disp::toBool(disp::call(range, L"Information", { Var::fromLong(12) }));
            Var fmtVar = disp::getProp(paragraph, L"Format");
            item.isCentered = (int)disp::toLong(disp::getProp(requireObj(fmtVar), L"Alignment")) == 1;
            Var fontVar = disp::getProp(range, L"Font");
            IDispatch* font = requireObj(fontVar);
            item.isBold = (int)disp::toLong(disp::getProp(font, L"Bold")) == -1;
            item.isItalic = (int)disp::toLong(disp::getProp(font, L"Italic")) == -1;
        }

        snapshot.paragraphs.push_back(item);
        std::wstring visibleText = stripHiddenMarkers(item.text);
        if (!firstAll) all.push_back(L'\n');
        firstAll = false;
        all += visibleText;
        if (skipped)
        {
            snapshot.skippedParagraphs++;
        }
        else
        {
            if (!firstProcessable) processable.push_back(L'\n');
            firstProcessable = false;
            processable += visibleText;
        }
    }

    snapshot.text = all;
    snapshot.processableText = processable;

    // Vùng mở rộng: footnote, endnote, hộp chữ/hình khối; header/footer có sẵn chỉ khi bật tùy chọn.
    // Khi "Chỉ vùng chọn" bật, chỉ xử lý đoạn được chọn trong bài chính (giữ nguyên hành vi cũ).
    if (!useSelection)
    {
        collectFootnotesOrEndnotes(doc, true, skip, snapshot);
        collectFootnotesOrEndnotes(doc, false, skip, snapshot);
        collectTextBoxes(doc, skip, snapshot);
        if (fixHeadersFooters) collectHeadersFooters(doc, skip, snapshot);
    }
    return snapshot;
}

static long alignToWord(PlanAlign align)
{
    switch (align)
    {
    case PlanAlign::Center: return 1;
    case PlanAlign::Right: return 2;
    case PlanAlign::Justify: return 3;
    default: return 0;
    }
}

static void putFloat(IDispatch* obj, const wchar_t* name, float value)
{
    disp::putProp(obj, name, Var::fromDouble((double)value));
}

static void applyParagraphStyle(IDispatch* paragraph, const ParagraphStyle& style)
{
    Var fmtVar = disp::getProp(paragraph, L"Format");
    IDispatch* fmt = requireObj(fmtVar);
    if (style.hasAlign) disp::putProp(fmt, L"Alignment", Var::fromLong(alignToWord(style.align)));
    if (style.hasFirstLineIndent) putFloat(fmt, L"FirstLineIndent", style.firstLineIndent);
    if (style.hasLeftIndent) putFloat(fmt, L"LeftIndent", style.leftIndent);
    if (style.hasRightIndent) putFloat(fmt, L"RightIndent", style.rightIndent);
    if (style.hasLineSpacingRule) disp::putProp(fmt, L"LineSpacingRule", Var::fromLong(style.lineSpacingRule));
    if (style.hasLineSpacing) putFloat(fmt, L"LineSpacing", style.lineSpacing);
    if (style.hasSpaceBefore) putFloat(fmt, L"SpaceBefore", style.spaceBefore);
    if (style.hasSpaceAfter) putFloat(fmt, L"SpaceAfter", style.spaceAfter);

    if (style.hasFont)
    {
        Var rangeVar = disp::getProp(paragraph, L"Range");
        IDispatch* range = requireObj(rangeVar);
        Var fontVar = disp::getProp(range, L"Font");
        IDispatch* font = requireObj(fontVar);
        if (style.font.hasSize) putFloat(font, L"Size", style.font.size);
        if (style.font.hasBold) disp::putProp(font, L"Bold", Var::fromLong(style.font.bold ? -1 : 0));
        if (style.font.hasItalic) disp::putProp(font, L"Italic", Var::fromLong(style.font.italic ? -1 : 0));
    }
}

static bool headerFooterBlank(IDispatch* section, const wchar_t* collectionName)
{
    Var collVar = disp::getProp(section, collectionName);
    IDispatch* coll = requireObj(collVar);
    for (long idx = 1; idx <= 2; idx++)
    {
        Var itemVar = disp::call(coll, L"Item", { Var::fromLong(idx) });
        IDispatch* item = requireObj(itemVar);
        Var rangeVar = disp::getProp(item, L"Range");
        std::wstring text = disp::toString(disp::getProp(requireObj(rangeVar), L"Text"));
        if (!isBlank(text)) return false;
    }
    return true;
}

ApplySummary apply(IDispatch* app, bool useSelection, StandardId standard, bool applyText, bool applyLayout,
                   bool trackChanges, const SkipOptions& skip, const std::vector<std::wstring>& protectedTerms,
                   const RuleOptions& rules, bool fixHeadersFooters, const CustomLayout& customLayout,
                   bool addPageNumberWhenHeaderNotEmpty)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    bool wantsLayout = applyLayout && standardHasLayout(standard);
    if (!applyText && !wantsLayout) throw AppError(loc::t(L"err.no_action"));

    Var docVar = activeDocument(app);
    IDispatch* doc = requireObj(docVar);
    bool isSelection = useSelection;

    WordSnapshot snapshot = readSnapshot(app, isSelection, wantsLayout, skip, fixHeadersFooters);
    if (snapshot.paragraphs.empty()) throw AppError(loc::t(L"err.no_paragraphs"));
    if (snapshot.skippedParagraphs == (int)snapshot.paragraphs.size()) throw AppError(loc::t(L"err.all_skipped"));

    ApplySummary summary;
    summary.textApplied = applyText;
    summary.layoutApplied = wantsLayout;
    summary.hasLayoutStandard = wantsLayout;
    summary.layoutStandard = standard;
    summary.customLayout = customLayout;
    summary.skippedParagraphs = snapshot.skippedParagraphs + snapshot.extraSkippedParagraphs;
    summary.extraSkippedParagraphs = snapshot.extraSkippedParagraphs;
    summary.processedParagraphs = (int)snapshot.paragraphs.size() - snapshot.skippedParagraphs;
    summary.trackRequested = trackChanges;
    bool wordTrackBefore = false;
    try { wordTrackBefore = disp::toBool(disp::getProp(doc, L"TrackRevisions")); } catch (...) {}
    summary.wordTrackWasOn = wordTrackBefore;
    // Tài liệu đang được bảo vệ: không đụng TrackRevisions/TrackFormatting (Word không cho tắt lại
    // TrackRevisions khi đã bảo vệ, nên tránh để lại trạng thái dư; thao tác ghi sẽ tự báo lỗi).
    long protectionType = -1;
    try { protectionType = disp::toLong(disp::getProp(doc, L"ProtectionType")); } catch (...) {}
    bool allowTrackToggle = protectionType == -1;

    // 1) Lập kế hoạch văn bản (chưa ghi): bài chính + vùng mở rộng (chỉ sửa ký tự, không áp thể thức).
    const size_t bodyCount = snapshot.paragraphs.size();
    const size_t extraCount = snapshot.extraParagraphs.size();
    std::vector<std::vector<Hunk>> hunksByParagraph(bodyCount + extraCount);
    std::vector<ParagraphInfo> infos;
    infos.reserve(bodyCount);
    Counts totalCounts;

    for (size_t i = 0; i < bodyCount; i++)
    {
        const ParagraphSnapshot& p = snapshot.paragraphs[i];
        std::wstring normalizedMarked = p.text;   // có ký hiệu ẩn, dùng cho toạ độ/diff
        std::wstring normalizedText = stripHiddenMarkers(p.text); // văn bản hiển thị, dùng cho layout
        std::vector<Hunk> hunks;

        if (applyText && !p.skipped)
        {
            NormalizeResult nr = normalizeText(p.text, standard, protectedTerms, rules);
            normalizedMarked = nr.text;
            normalizedText = stripHiddenMarkers(nr.text);
            if (normalizedMarked != p.text)
            {
                hunks = hunkDiff(p.text, normalizedMarked);
                if (!hunks.empty())
                {
                    totalCounts.add(nr.counts);
                    summary.changedParagraphs++;
                }
            }
        }

        hunksByParagraph[i] = hunks;
        infos.push_back(ParagraphInfo(normalizedText, p.inTable, p.isCentered, p.isBold, p.skipped));
    }

    int extraProcessed = 0;
    for (size_t ei = 0; applyText && ei < extraCount; ei++)
    {
        const ParagraphSnapshot& p = snapshot.extraParagraphs[ei];
        if (p.skipped) continue;
        extraProcessed++;
        switch (p.origin)
        {
        case ParagraphOrigin::Footnote: summary.footnoteParagraphs++; break;
        case ParagraphOrigin::Endnote: summary.endnoteParagraphs++; break;
        case ParagraphOrigin::TextBox: summary.textBoxParagraphs++; break;
        case ParagraphOrigin::Header:
        case ParagraphOrigin::Footer: summary.headerFooterParagraphs++; break;
        default: break;
        }
        NormalizeResult nr = normalizeText(p.text, standard, protectedTerms, rules);
        if (nr.text != p.text)
        {
            std::vector<Hunk> hunks = hunkDiff(p.text, nr.text);
            if (!hunks.empty())
            {
                totalCounts.add(nr.counts);
                hunksByParagraph[bodyCount + ei] = hunks;
                summary.extraChangedParagraphs++;
            }
        }
    }
    summary.changedParagraphs += summary.extraChangedParagraphs;
    summary.processedParagraphs += extraProcessed;
    summary.counts = totalCounts;

    // 2) Kiểm tra vị trí ký tự trước khi ghi (fail-closed) — cùng cơ chế cho mọi story.
    for (size_t pi = 0; pi < hunksByParagraph.size(); pi++)
    {
        const std::vector<Hunk>& hunks = hunksByParagraph[pi];
        if (hunks.empty()) continue;
        const ParagraphSnapshot& p = pi < bodyCount ? snapshot.paragraphs[pi] : snapshot.extraParagraphs[pi - bodyCount];
        const std::wstring& pText = p.text;
        for (size_t hi = 0; hi < hunks.size(); hi++)
        {
            const Hunk& h = hunks[hi];
            // Hunk chèn thuần (start == end, text không rỗng) hợp lệ — ví dụ V10 đệm "0" trước "5".
            if (h.end < h.start || (h.end == h.start && h.text.empty())) throw AppError(loc::t(L"err.position"));
            std::wstring expected = pText.substr((size_t)h.start, (size_t)(h.end - h.start));
            int absStart = 0, absEnd = 0;
            hunkAbsRange(p, h, absStart, absEnd);
            disp::Var rangeVar = makeParagraphRange(doc, p, absStart, absEnd);
            IDispatch* range = requireObj(rangeVar);
            std::wstring actual = disp::toString(disp::getProp(range, L"Text"));
            if (actual != expected)
            {
                logx::error(L"Lệch toạ độ ký tự khi kiểm tra",
                            L"origin=" + std::to_wstring((int)p.origin) + L" range=" + std::to_wstring(absStart) + L".." + std::to_wstring(absEnd) +
                            L" expected=[" + expected + L"] actual=[" + actual + L"]");
                throw AppError(loc::t(L"err.position_mismatch"));
            }
        }
    }

    // 3) Lập kế hoạch thể thức (chưa ghi).
    LayoutPlan layoutPlan;
    bool hasLayoutPlan = false;
    if (wantsLayout)
    {
        if (standard == StandardId::Apa) layoutPlan = planApa(infos);
        else if (standard == StandardId::Admin) layoutPlan = planAdmin(infos);
        else layoutPlan = planCustom(infos, customLayout);
        summary.layoutCounts = layoutPlan.counts;
        for (const auto& note : layoutPlan.notes) summary.notes.push_back(note);
        hasLayoutPlan = true;
    }

    // 4) Quyết định phần trang & số trang trước khi ghi.
    PageLayoutSpec page;
    if (wantsLayout)
    {
        if (standard == StandardId::Custom) page = PageLayoutSpec::fromCustom(customLayout);
        else page = PageLayoutSpec::forStandard(standard);
    }
    bool pageSetup = wantsLayout && !isSelection;
    bool headerEligible = false;        // vùng đích trống: chèn số trang như cũ (định dạng cả đoạn)
    bool headerAppendEligible = false;  // đã có nội dung + tùy chọn chèn thêm: chỉ chèn thêm, giữ nội dung cũ
    bool headerTargetHadContent = false;
    int sectionCount = 0;

    if (pageSetup)
    {
        Var sectionsVar = disp::getProp(doc, L"Sections");
        IDispatch* sectionsCol = requireObj(sectionsVar);
        sectionCount = (int)disp::toLong(disp::getProp(sectionsCol, L"Count"));
        if (sectionCount == 1 && page.pageNumber.enabled)
        {
            Var sectionVar = disp::call(sectionsCol, L"Item", { Var::fromLong(1) });
            IDispatch* section = requireObj(sectionVar);
            const wchar_t* targetCollection = page.pageNumber.inFooter ? L"Footers" : L"Headers";
            bool targetBlank = headerFooterBlank(section, targetCollection);
            bool anyHeaderFooter;
            if (standard == StandardId::Custom)
            {
                // Thể thức riêng: chỉ kiểm tra vùng sẽ chèn số trang (đầu HOẶC chân trang) để không ghi đè vùng kia.
                anyHeaderFooter = !targetBlank;
            }
            else
            {
                anyHeaderFooter = !headerFooterBlank(section, L"Headers") || !headerFooterBlank(section, L"Footers");
            }
            if (anyHeaderFooter)
            {
                headerTargetHadContent = !targetBlank;
                if (addPageNumberWhenHeaderNotEmpty)
                {
                    headerAppendEligible = true;
                    summary.notes.push_back(loc::t(L"note.page_number_appended"));
                }
                else
                {
                    summary.notes.push_back(loc::t(standard == StandardId::Custom ? L"note.page_number_area_present" : L"note.header_footer_present"));
                }
            }
            else
            {
                headerEligible = true;
            }
        }
        else if (sectionCount > 1)
        {
            summary.notes.push_back(loc::t(L"note.multi_section"));
        }
    }
    else if (wantsLayout && isSelection)
    {
        summary.notes.push_back(loc::t(L"note.selection_layout"));
    }

    // 5) Ghi thay đổi trong một UndoRecord (nếu Word hỗ trợ; Word 2007 không có UndoRecord).
    bool undoStarted = false;
    bool wrote = false;
    bool oldScreenUpdating = true;
    Var undoRecordVar;
    IDispatch* undoRecord = nullptr;
    std::wstring phase = L"screen";
    TrackGuard trackGuard;

    try
    {
        try
        {
            oldScreenUpdating = disp::toBool(disp::getProp(app, L"ScreenUpdating"));
            disp::putProp(app, L"ScreenUpdating", Var::fromBool(false));
        }
        catch (...)
        {
            oldScreenUpdating = true;
        }

        // Chế độ Theo dõi thay đổi: bật TrackRevisions (+ TrackFormatting) trước khi ghi,
        // để mọi sửa đổi ký tự lẫn định dạng thành revision; sẽ khôi phục ở cuối.
        if (trackChanges && allowTrackToggle)
        {
            phase = L"track";
            trackGuard.enable(doc, wordTrackBefore);
        }

        phase = L"undorecord";
        try
        {
            undoRecordVar = disp::getProp(app, L"UndoRecord");
            undoRecord = requireObj(undoRecordVar);
            disp::call(undoRecord, L"StartCustomRecord", { Var::fromBstr(L"Gọt Chữ") });
            undoStarted = true;
        }
        catch (const std::exception& ex)
        {
            undoRecord = nullptr;
            logx::info(std::wstring(L"Không dùng được UndoRecord: ") + util::utf8ToWide(ex.what()));
        }

        // 5a) Sửa ký tự / dấu câu: từ cuối về đầu để toạ độ không đổi — gồm bài chính và vùng mở rộng.
        phase = L"text";
        for (int pi = (int)hunksByParagraph.size() - 1; pi >= 0; pi--)
        {
            const std::vector<Hunk>& hunks = hunksByParagraph[(size_t)pi];
            if (hunks.empty()) continue;
            const ParagraphSnapshot& p = (size_t)pi < bodyCount ? snapshot.paragraphs[(size_t)pi]
                                                                 : snapshot.extraParagraphs[(size_t)pi - bodyCount];
            for (int hi = (int)hunks.size() - 1; hi >= 0; hi--)
            {
                const Hunk& h = hunks[(size_t)hi];
                phase = L"text-range";
                int absStart = 0, absEnd = 0;
                hunkAbsRange(p, h, absStart, absEnd);
                disp::Var rangeVar = makeParagraphRange(doc, p, absStart, absEnd);
                IDispatch* range = requireObj(rangeVar);
                wrote = true;
                phase = L"text-delete";
                if (h.text.empty())
                {
                    // Xoá sát cuối đoạn (ví dụ V06 cắt khoảng trắng cuối đoạn): Word Range.Delete()
                    // để sót lại một space trước dấu đoạn — gán Text rỗng mới xoá sạch.
                    if (h.end == (int)p.text.size())
                        disp::putProp(range, L"Text", Var::fromBstr(L""));
                    else
                        disp::call(range, L"Delete");
                }
                else { phase = L"text-put"; disp::putProp(range, L"Text", Var::fromBstr(h.text)); }
                summary.replacements++;
            }
        }

        // 5b) Định dạng đoạn. Phông nền được đặt theo từng đoạn sẽ định dạng (không đặt lên
        // toàn bộ Content) để đoạn bị bỏ qua / đoạn trong bảng hoàn toàn không bị đổi phông.
        if (hasLayoutPlan)
        {
            phase = L"layout";
            Var selectionVar;
            Var paragraphsVar;
            if (isSelection)
            {
                selectionVar = disp::getProp(app, L"Selection");
                IDispatch* selection = requireObj(selectionVar);
                paragraphsVar = disp::getProp(selection, L"Paragraphs");
            }
            else
            {
                paragraphsVar = disp::getProp(doc, L"Paragraphs");
            }
            IDispatch* paragraphs = requireObj(paragraphsVar);
            int count = (int)disp::toLong(disp::getProp(paragraphs, L"Count"));
            int limit = std::min(count, (int)layoutPlan.styles.size());
            for (int i = 1; i <= limit; i++)
            {
                const ParagraphStylePtr& style = layoutPlan.styles[(size_t)(i - 1)];
                if (!style) continue;
                Var paragraphVar = disp::call(paragraphs, L"Item", { Var::fromLong(i) });
                IDispatch* paragraph = requireObj(paragraphVar);
                Var paraRangeVar = disp::getProp(paragraph, L"Range");
                IDispatch* paraRange = requireObj(paraRangeVar);
                Var fontVar = disp::getProp(paraRange, L"Font");
                IDispatch* font = requireObj(fontVar);
                disp::putProp(font, L"Name", Var::fromBstr(page.fontName));
                putFloat(font, L"Size", page.fontSize);
                disp::putProp(font, L"Color", Var::fromLong(page.color));
                applyParagraphStyle(paragraph, *style);
                wrote = true;
            }
        }

        // 5c) Khổ giấy, lề, số trang.
        if (pageSetup)
        {
            Var sectionsVar = disp::getProp(doc, L"Sections");
            IDispatch* sectionsCol = requireObj(sectionsVar);
            for (int i = 1; i <= sectionCount; i++)
            {
                Var sectionVar = disp::call(sectionsCol, L"Item", { Var::fromLong(i) });
                IDispatch* section = requireObj(sectionVar);
                Var setupVar = disp::getProp(section, L"PageSetup");
                IDispatch* setup = requireObj(setupVar);
                // Đặt hướng giấy trước để Word không tự đảo/giữ Orientation cũ khi đổi khổ (nhất là khổ ngang).
                disp::putProp(setup, L"Orientation", Var::fromLong(page.pageWidth > page.pageHeight ? 1 : 0));
                putFloat(setup, L"PageWidth", page.pageWidth);
                putFloat(setup, L"PageHeight", page.pageHeight);
                putFloat(setup, L"TopMargin", page.topMargin);
                putFloat(setup, L"BottomMargin", page.bottomMargin);
                putFloat(setup, L"LeftMargin", page.leftMargin);
                putFloat(setup, L"RightMargin", page.rightMargin);
                putFloat(setup, L"HeaderDistance", page.headerDistance);
                putFloat(setup, L"FooterDistance", page.footerDistance);
                wrote = true;
            }

            if (sectionCount == 1 && (headerEligible || headerAppendEligible))
            {
                Var sectionVar = disp::call(sectionsCol, L"Item", { Var::fromLong(1) });
                IDispatch* section = requireObj(sectionVar);
                if (headerEligible)
                {
                    Var setupVar = disp::getProp(section, L"PageSetup");
                    IDispatch* setup = requireObj(setupVar);
                    disp::putProp(setup, L"DifferentFirstPageHeaderFooter", Var::fromLong(page.pageNumber.hideFirstPage ? -1 : 0));
                }

                const wchar_t* collectionName = page.pageNumber.inFooter ? L"Footers" : L"Headers";
                Var collVar = disp::getProp(section, collectionName);
                IDispatch* coll = requireObj(collVar);
                Var headerVar = disp::call(coll, L"Item", { Var::fromLong(1) });
                IDispatch* header = requireObj(headerVar);

                auto styleFieldRange = [&page](IDispatch* range)
                {
                    if (!range) return;
                    Var fontVar = disp::getProp(range, L"Font");
                    IDispatch* font = requireObj(fontVar);
                    disp::putProp(font, L"Name", Var::fromBstr(page.fontName));
                    putFloat(font, L"Size", page.pageNumber.fontSize);
                    disp::putProp(font, L"Color", Var::fromLong(page.color));
                    disp::putProp(font, L"Bold", Var::fromLong(0));
                    disp::putProp(font, L"Italic", Var::fromLong(0));
                };
                auto styleBlankHeaderParagraph = [&](IDispatch* headerObj)
                {
                    Var headerRangeVar = disp::getProp(headerObj, L"Range");
                    IDispatch* headerRange2 = requireObj(headerRangeVar);
                    Var paragraphsVar = disp::getProp(headerRange2, L"Paragraphs");
                    IDispatch* hpParagraphs = requireObj(paragraphsVar);
                    Var hpVar = disp::call(hpParagraphs, L"Item", { Var::fromLong(1) });
                    IDispatch* hp = requireObj(hpVar);
                    Var hpFormatVar = disp::getProp(hp, L"Format");
                    IDispatch* hpFormat = requireObj(hpFormatVar);
                    disp::putProp(hpFormat, L"Alignment", Var::fromLong(alignToWord(page.pageNumber.align)));
                    putFloat(hpFormat, L"FirstLineIndent", 0);
                    putFloat(hpFormat, L"LeftIndent", 0);
                    putFloat(hpFormat, L"RightIndent", 0);
                    putFloat(hpFormat, L"SpaceBefore", 0);
                    putFloat(hpFormat, L"SpaceAfter", 0);
                    disp::putProp(hpFormat, L"LineSpacingRule", Var::fromLong(0));

                    Var hpRangeVar = disp::getProp(hp, L"Range");
                    IDispatch* hpRange = requireObj(hpRangeVar);
                    styleFieldRange(hpRange);
                };

                Var headerRangeVar = disp::getProp(header, L"Range");
                IDispatch* headerRange = requireObj(headerRangeVar);
                if (headerEligible)
                {
                    disp::call(headerRange, L"Collapse", { Var::fromLong(1) });
                    Var headerRange2Var = disp::getProp(header, L"Range");
                    IDispatch* headerRange2 = requireObj(headerRange2Var);
                    Var fieldsVar = disp::getProp(headerRange2, L"Fields");
                    IDispatch* fields = requireObj(fieldsVar);
                    disp::call(fields, L"Add", { Var::fromDispatch(headerRange), Var::fromLong(33), Var::fromBstr(L""), Var::fromBool(false) });
                    styleBlankHeaderParagraph(header);
                }
                else if (headerTargetHadContent)
                {
                    // Đã có nội dung ở vùng đích: chèn thêm tab + trường số trang ngay trước dấu đoạn cuối,
                    // không xóa/sửa nội dung cũ và không đổi định dạng đoạn hiện có.
                    long endPos = disp::toLong(disp::getProp(headerRange, L"End"));
                    long insertPos = endPos > 0 ? endPos - 1 : 0;
                    disp::call(headerRange, L"SetRange", { Var::fromLong(insertPos), Var::fromLong(insertPos) });
                    disp::call(headerRange, L"InsertAfter", { Var::fromBstr(L"\t") });
                    disp::call(headerRange, L"Collapse", { Var::fromLong(0) });
                    Var headerRange2Var = disp::getProp(header, L"Range");
                    IDispatch* headerRange2 = requireObj(headerRange2Var);
                    Var fieldsVar = disp::getProp(headerRange2, L"Fields");
                    IDispatch* fields = requireObj(fieldsVar);
                    Var fieldVar = disp::call(fields, L"Add", { Var::fromDispatch(headerRange), Var::fromLong(33), Var::fromBstr(L""), Var::fromBool(false) });
                    IDispatch* field = disp::asDispatch(fieldVar.v);
                    if (field)
                    {
                        try
                        {
                            Var resultVar = disp::getProp(field, L"Result");
                            styleFieldRange(disp::asDispatch(resultVar.v));
                        }
                        catch (...) {}
                    }
                }
                else
                {
                    // Vùng đích trống nhưng vùng kia có nội dung: chèn số trang vào vùng trống, không đụng vùng kia.
                    disp::call(headerRange, L"Collapse", { Var::fromLong(1) });
                    Var headerRange2Var = disp::getProp(header, L"Range");
                    IDispatch* headerRange2 = requireObj(headerRange2Var);
                    Var fieldsVar = disp::getProp(headerRange2, L"Fields");
                    IDispatch* fields = requireObj(fieldsVar);
                    disp::call(fields, L"Add", { Var::fromDispatch(headerRange), Var::fromLong(33), Var::fromBstr(L""), Var::fromBool(false) });
                    styleBlankHeaderParagraph(header);
                }
                wrote = true;
            }
        }
    }
    catch (const std::exception& ex)
    {
        if (undoStarted)
        {
            try { disp::call(undoRecord, L"EndCustomRecord"); } catch (...) {}
            undoStarted = false;
            trackGuard.restore();
            if (wrote)
            {
                try { disp::call(app, L"Undo", { Var::fromLong(1) }); } catch (...) {}
            }
        }
        logx::error(L"Lỗi khi áp dụng Gọt Chữ (" + phase + L")", util::utf8ToWide(ex.what()));
        if (dynamic_cast<const AppError*>(&ex) != nullptr) throw;
        throw AppError(loc::f(L"err.apply_generic", { util::utf8ToWide(ex.what()) }));
    }

    if (undoStarted)
    {
        try
        {
            disp::call(undoRecord, L"EndCustomRecord");
            summary.undoGrouped = true;
        }
        catch (const std::exception& ex)
        {
            logx::error(L"Lỗi EndCustomRecord", util::utf8ToWide(ex.what()));
        }
    }
    trackGuard.restore();
    try { disp::putProp(app, L"ScreenUpdating", Var::fromBool(oldScreenUpdating)); } catch (...) {}

    if (!wrote) summary.undoGrouped = false;
    summary.wroteChanges = wrote;
    int revs = revisionCount(doc);
    summary.revisionCount = revs;
    if (trackChanges && allowTrackToggle && wrote && revs <= 0)
        summary.notes.push_back(loc::t(L"note.track_no_revisions"));
    return summary;
}

} // namespace wd
