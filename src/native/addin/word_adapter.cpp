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

WordSnapshot readSnapshot(IDispatch* app, bool useSelection, bool includeLayoutInfo, const SkipOptions& skip)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    Var docVar = activeDocument(app);
    IDispatch* doc = requireObj(docVar);
    if (revisionCount(doc) > 0) throw AppError(loc::t(L"err.pending_revisions"));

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
        item.text = cleanParagraphText(raw);
        item.start = (int)disp::toLong(disp::getProp(range, L"Start"));
        item.rangeEnd = (int)disp::toLong(disp::getProp(range, L"End"));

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
            item.isBold = (int)disp::toLong(disp::getProp(requireObj(fontVar), L"Bold")) == -1;
        }

        snapshot.paragraphs.push_back(item);
        if (!firstAll) all.push_back(L'\n');
        firstAll = false;
        all += item.text;
        if (skipped)
        {
            snapshot.skippedParagraphs++;
        }
        else
        {
            if (!firstProcessable) processable.push_back(L'\n');
            firstProcessable = false;
            processable += item.text;
        }
    }

    snapshot.text = all;
    snapshot.processableText = processable;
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
                   const RuleOptions& rules)
{
    if (!app) throw AppError(loc::t(L"err.not_connected"));
    bool wantsLayout = applyLayout && (standard == StandardId::Admin || standard == StandardId::Apa);
    if (!applyText && !wantsLayout) throw AppError(loc::t(L"err.no_action"));

    Var docVar = activeDocument(app);
    IDispatch* doc = requireObj(docVar);
    bool isSelection = useSelection;

    WordSnapshot snapshot = readSnapshot(app, isSelection, wantsLayout, skip);
    if (snapshot.paragraphs.empty()) throw AppError(loc::t(L"err.no_paragraphs"));
    if (snapshot.skippedParagraphs == (int)snapshot.paragraphs.size()) throw AppError(loc::t(L"err.all_skipped"));

    ApplySummary summary;
    summary.textApplied = applyText;
    summary.layoutApplied = wantsLayout;
    summary.hasLayoutStandard = wantsLayout;
    summary.layoutStandard = standard;
    summary.skippedParagraphs = snapshot.skippedParagraphs;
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

    // 1) Lập kế hoạch văn bản (chưa ghi).
    std::vector<std::vector<Hunk>> hunksByParagraph(snapshot.paragraphs.size());
    std::vector<ParagraphInfo> infos;
    infos.reserve(snapshot.paragraphs.size());
    Counts totalCounts;

    for (size_t i = 0; i < snapshot.paragraphs.size(); i++)
    {
        const ParagraphSnapshot& p = snapshot.paragraphs[i];
        std::wstring normalizedText = p.text;
        std::vector<Hunk> hunks;

        if (applyText && !p.skipped)
        {
            NormalizeResult nr = normalizeText(p.text, standard, protectedTerms, rules);
            normalizedText = nr.text;
            if (normalizedText != p.text)
            {
                hunks = hunkDiff(p.text, normalizedText);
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
    summary.counts = totalCounts;

    // 2) Kiểm tra vị trí ký tự trước khi ghi (fail-closed).
    for (size_t pi = 0; pi < hunksByParagraph.size(); pi++)
    {
        const std::vector<Hunk>& hunks = hunksByParagraph[pi];
        if (hunks.empty()) continue;
        int pStart = snapshot.paragraphs[pi].start;
        const std::wstring& pText = snapshot.paragraphs[pi].text;
        for (size_t hi = 0; hi < hunks.size(); hi++)
        {
            const Hunk& h = hunks[hi];
            // Hunk chèn thuần (start == end, text không rỗng) hợp lệ — ví dụ V10 đệm "0" trước "5".
            if (h.end < h.start || (h.end == h.start && h.text.empty())) throw AppError(loc::t(L"err.position"));
            std::wstring expected = pText.substr((size_t)h.start, (size_t)(h.end - h.start));
            Var rangeVar = disp::call(doc, L"Range", { Var::fromLong(pStart + h.start), Var::fromLong(pStart + h.end) });
            IDispatch* range = requireObj(rangeVar);
            std::wstring actual = disp::toString(disp::getProp(range, L"Text"));
            if (actual != expected) throw AppError(loc::t(L"err.position_mismatch"));
        }
    }

    // 3) Lập kế hoạch thể thức (chưa ghi).
    LayoutPlan layoutPlan;
    bool hasLayoutPlan = false;
    if (wantsLayout)
    {
        layoutPlan = standard == StandardId::Apa ? planApa(infos) : planAdmin(infos);
        summary.layoutCounts = layoutPlan.counts;
        for (const auto& note : layoutPlan.notes) summary.notes.push_back(note);
        hasLayoutPlan = true;
    }

    // 4) Quyết định phần trang & số trang trước khi ghi.
    PageLayoutSpec page;
    if (wantsLayout) page = PageLayoutSpec::forStandard(standard);
    bool pageSetup = wantsLayout && !isSelection;
    bool headerEligible = false;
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
            bool anyHeaderFooter = !headerFooterBlank(section, L"Headers") || !headerFooterBlank(section, L"Footers");
            if (anyHeaderFooter)
            {
                summary.notes.push_back(loc::t(L"note.header_footer_present"));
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

        // 5a) Sửa ký tự / dấu câu: từ cuối tài liệu về đầu để toạ độ không đổi.
        phase = L"text";
        for (int pi = (int)snapshot.paragraphs.size() - 1; pi >= 0; pi--)
        {
            const std::vector<Hunk>& hunks = hunksByParagraph[(size_t)pi];
            if (hunks.empty()) continue;
            int pStart = snapshot.paragraphs[(size_t)pi].start;
            for (int hi = (int)hunks.size() - 1; hi >= 0; hi--)
            {
                const Hunk& h = hunks[(size_t)hi];
                phase = L"text-range";
                Var rangeVar = disp::call(doc, L"Range", { Var::fromLong(pStart + h.start), Var::fromLong(pStart + h.end) });
                IDispatch* range = requireObj(rangeVar);
                wrote = true;
                phase = L"text-delete";
                if (h.text.empty())
                {
                    // Xoá sát cuối đoạn (ví dụ V06 cắt khoảng trắng cuối đoạn): Word Range.Delete()
                    // để sót lại một space trước dấu đoạn — gán Text rỗng mới xoá sạch.
                    if (h.end == (int)snapshot.paragraphs[(size_t)pi].text.size())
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

            if (sectionCount == 1 && headerEligible)
            {
                Var sectionVar = disp::call(sectionsCol, L"Item", { Var::fromLong(1) });
                IDispatch* section = requireObj(sectionVar);
                Var setupVar = disp::getProp(section, L"PageSetup");
                IDispatch* setup = requireObj(setupVar);
                disp::putProp(setup, L"DifferentFirstPageHeaderFooter", Var::fromLong(page.pageNumber.hideFirstPage ? -1 : 0));

                Var headersVar = disp::getProp(section, L"Headers");
                IDispatch* headers = requireObj(headersVar);
                Var headerVar = disp::call(headers, L"Item", { Var::fromLong(1) });
                IDispatch* header = requireObj(headerVar);
                Var headerRangeVar = disp::getProp(header, L"Range");
                IDispatch* headerRange = requireObj(headerRangeVar);
                disp::call(headerRange, L"Collapse", { Var::fromLong(1) });

                Var headerRange2Var = disp::getProp(header, L"Range");
                IDispatch* headerRange2 = requireObj(headerRange2Var);
                Var fieldsVar = disp::getProp(headerRange2, L"Fields");
                IDispatch* fields = requireObj(fieldsVar);
                disp::call(fields, L"Add", { Var::fromDispatch(headerRange), Var::fromLong(33), Var::fromBstr(L""), Var::fromBool(false) });

                Var paragraphsVar = disp::getProp(headerRange2, L"Paragraphs");
                IDispatch* hpParagraphs = requireObj(paragraphsVar);
                Var hpVar = disp::call(hpParagraphs, L"Item", { Var::fromLong(1) });
                IDispatch* hp = requireObj(hpVar);
                Var hpFormatVar = disp::getProp(hp, L"Format");
                IDispatch* hpFormat = requireObj(hpFormatVar);
                disp::putProp(hpFormat, L"Alignment", Var::fromLong(page.pageNumber.align == PlanAlign::Center ? 1 : 2));
                putFloat(hpFormat, L"FirstLineIndent", 0);
                putFloat(hpFormat, L"LeftIndent", 0);
                putFloat(hpFormat, L"RightIndent", 0);
                putFloat(hpFormat, L"SpaceBefore", 0);
                putFloat(hpFormat, L"SpaceAfter", 0);
                disp::putProp(hpFormat, L"LineSpacingRule", Var::fromLong(0));

                Var hpRangeVar = disp::getProp(hp, L"Range");
                IDispatch* hpRange = requireObj(hpRangeVar);
                Var hpFontVar = disp::getProp(hpRange, L"Font");
                IDispatch* hpFont = requireObj(hpFontVar);
                disp::putProp(hpFont, L"Name", Var::fromBstr(page.fontName));
                putFloat(hpFont, L"Size", page.pageNumber.fontSize);
                disp::putProp(hpFont, L"Color", Var::fromLong(page.color));
                disp::putProp(hpFont, L"Bold", Var::fromLong(0));
                disp::putProp(hpFont, L"Italic", Var::fromLong(0));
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
