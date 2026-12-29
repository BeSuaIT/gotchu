#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>
#include <vector>
#include <map>
#include "../core/gotchu_core.h"
#include "dispatch.h"

using namespace gotchu;

namespace wd {

struct SkipOptions
{
    bool yellowHighlight = true;
    bool bookmark = true;
};

// Nguồn của từng đoạn: bài chính (Body) hoặc story mở rộng (chỉ sửa ký tự, không áp thể thức).
enum class ParagraphOrigin
{
    Body = 0,
    Footnote,
    Endnote,
    TextBox,
    Header,
    Footer
};

struct ParagraphSnapshot
{
    std::wstring text;          // có thể chứa ký hiệu ẩn 0xFFFC (footnote/endnote ref, hình nội tuyến…) tại đúng vị trí
    int start = 0;              // toạ độ tuyệt đối trong story của ký tự đầu tiên (hoặc vị trí chèn nếu text rỗng)
    int rangeEnd = 0;
    int endPos = 0;             // vị trí tuyệt đối ngay sau ký tự cuối cùng (dùng cho hunk chèn)
    std::vector<int> posMap;    // nếu không rỗng: posMap[i] = toạ độ tuyệt đối của text[i] (khi đoạn có ký tự ẩn)
    bool inTable = false;
    bool isCentered = false;
    bool isBold = false;
    bool isItalic = false;
    bool skipped = false;
    ParagraphOrigin origin = ParagraphOrigin::Body;
    int originIndex = 0;   // Footnote/Endnote/TextBox: số thứ tự; Header/Footer: chỉ số section (1-based)
    int originSlot = 0;    // Header/Footer: 1 = primary, 2 = first page, 3 = even pages
    disp::Var baseRange;   // Range gốc của story (chỉ dùng cho origin != Body)
};

struct WordSnapshot
{
    std::vector<ParagraphSnapshot> paragraphs;       // bài chính (layout + nhận diện chuẩn + đếm đoạn)
    std::vector<ParagraphSnapshot> extraParagraphs;  // footnote, endnote, hộp chữ/hình khối, đầu/chân trang
    std::wstring text;            // các đoạn bài chính, nối bằng '\n'
    std::wstring processableText; // đoạn bài chính không bị bỏ qua (dùng cho nhận diện chuẩn)
    bool isSelection = false;
    int skippedParagraphs = 0;        // đoạn bài chính bị bỏ qua
    int extraSkippedParagraphs = 0;   // đoạn mở rộng bị bỏ qua (tô vàng)
};

struct ApplySummary
{
    Counts counts;
    int processedParagraphs = 0;
    int skippedParagraphs = 0;
    int replacements = 0;
    int changedParagraphs = 0;
    bool textApplied = false;
    bool layoutApplied = false;
    bool hasLayoutStandard = false;
    StandardId layoutStandard = StandardId::General;
    CustomLayout customLayout;       // thể thức riêng đã dùng (khi layoutStandard == Custom)
    std::map<std::wstring, int> layoutCounts;
    std::vector<std::wstring> notes;
    bool undoGrouped = false;
    bool wroteChanges = false;
    bool trackRequested = false;
    bool wordTrackWasOn = false;
    int revisionCount = 0;
    // Vùng mở rộng (footnote/endnote/hộp chữ/đầu-chân trang): số đoạn đã kiểm tra (không bị bỏ qua)
    int footnoteParagraphs = 0;
    int endnoteParagraphs = 0;
    int textBoxParagraphs = 0;
    int headerFooterParagraphs = 0;
    int extraChangedParagraphs = 0;
    int extraSkippedParagraphs = 0;
};

HWND ownerWindow(IDispatch* app);
std::wstring cleanParagraphText(const std::wstring& raw);
WordSnapshot readSnapshot(IDispatch* app, bool useSelection, bool includeLayoutInfo, const SkipOptions& skip = SkipOptions(),
                          bool fixHeadersFooters = false, bool ignorePendingRevisions = false);
ApplySummary apply(IDispatch* app, bool useSelection, StandardId standard, bool applyText, bool applyLayout,
                   bool trackChanges = false, const SkipOptions& skip = SkipOptions(),
                   const std::vector<std::wstring>& protectedTerms = {},
                   const RuleOptions& rules = RuleOptions(), bool fixHeadersFooters = false,
                   const CustomLayout& customLayout = CustomLayout(),
                   bool addPageNumberWhenHeaderNotEmpty = false);

// Ghi nhớ chuẩn theo từng tài liệu bằng document variable "GotchuStandard"
// (giá trị: general | admin | apa | custom; rỗng = chưa lưu / đã xóa).
std::wstring readDocumentStandard(IDispatch* app);
void writeDocumentStandard(IDispatch* app, const std::wstring& key);

} // namespace wd
