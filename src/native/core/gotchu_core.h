#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace gotchu {

enum class StandardId { General = 0, Admin = 1, Apa = 2 };
enum class PlanAlign { Left = 0, Center = 1, Right = 2, Justify = 3 };
// V09 — vị trí dấu thanh trong vần mở oa/oe/uy: Keep = giữ nguyên (mặc định),
// Old = kiểu cũ (hoà, thuỷ, khoẻ), New = kiểu mới (hòa, thủy, khỏe).
enum class ToneStyle { Keep = 0, Old = 1, New = 2 };

// Các quy tắc tùy chọn V06–V10 (mặc định TẮT để không đổi hành vi V01–V05/APA).
struct RuleOptions
{
    bool v06Spaces = false;                  // V06 — bỏ khoảng trắng thừa
    bool v07Ellipsis = false;                // V07 — ... → …
    bool v08Bullets = false;                 // V08 — thống nhất gạch đầu dòng thành -
    ToneStyle v09Tone = ToneStyle::Keep;     // V09 — vị trí dấu thanh kiểu cũ/mới
    bool v10Dates = false;                   // V10 — ngày tháng NĐ 30 (05/01)
    bool any() const
    {
        return v06Spaces || v07Ellipsis || v08Bullets || v09Tone != ToneStyle::Keep || v10Dates;
    }
};

struct Counts
{
    int dash = 0;
    int quote = 0;
    int ampersand = 0;
    int commaBeforeVa = 0;
    int pageRange = 0;
    // Quy tắc tùy chọn V06–V10
    int spaces = 0;
    int ellipsis = 0;
    int bullet = 0;
    int tone = 0;
    int date = 0;

    int total() const
    {
        return dash + quote + ampersand + commaBeforeVa + pageRange +
               spaces + ellipsis + bullet + tone + date;
    }
    void add(const Counts& other)
    {
        dash += other.dash;
        quote += other.quote;
        ampersand += other.ampersand;
        commaBeforeVa += other.commaBeforeVa;
        pageRange += other.pageRange;
        spaces += other.spaces;
        ellipsis += other.ellipsis;
        bullet += other.bullet;
        tone += other.tone;
        date += other.date;
    }
};

struct Hunk
{
    int start = 0;
    int end = 0;
    std::wstring text;
    Hunk() {}
    Hunk(int s, int e, const std::wstring& t) : start(s), end(e), text(t) {}
};

struct FontPlan
{
    bool hasSize = false;
    float size = 0;
    bool hasBold = false;
    bool bold = false;
    bool hasItalic = false;
    bool italic = false;
};

struct ParagraphStyle
{
    std::wstring kind;
    bool hasAlign = false;
    PlanAlign align = PlanAlign::Left;
    bool hasFirstLineIndent = false;
    float firstLineIndent = 0;
    bool hasLeftIndent = false;
    float leftIndent = 0;
    bool hasRightIndent = false;
    float rightIndent = 0;
    bool hasLineSpacingRule = false;
    int lineSpacingRule = 0; // 0 = đơn, 1 = 1,5 dòng, 2 = đôi
    bool hasSpaceBefore = false;
    float spaceBefore = 0;
    bool hasSpaceAfter = false;
    float spaceAfter = 0;
    bool hasFont = false;
    FontPlan font;
};

using ParagraphStylePtr = std::shared_ptr<ParagraphStyle>;

struct ParagraphInfo
{
    std::wstring text;
    bool inTable = false;
    bool isCentered = false;
    bool isBold = false;
    bool skipped = false;
    ParagraphInfo() {}
    ParagraphInfo(const std::wstring& t, bool table, bool centered, bool bold, bool skip = false)
        : text(t), inTable(table), isCentered(centered), isBold(bold), skipped(skip) {}
};

struct LayoutPlan
{
    std::vector<ParagraphStylePtr> styles;
    std::map<std::wstring, int> counts;
    std::vector<std::wstring> notes;
};

struct NormalizeResult
{
    std::wstring text;
    Counts counts;
};

struct DetectionResult
{
    StandardId standard = StandardId::General;
    std::wstring confidence;
    double adminScore = 0;
    double academicScore = 0;
    std::vector<std::wstring> adminReasons;
    std::vector<std::wstring> academicReasons;
};

struct PageNumberSpec
{
    bool enabled = false;
    PlanAlign align = PlanAlign::Center;
    float fontSize = 12;
    bool hideFirstPage = false;
};

struct PageLayoutSpec
{
    float pageWidth = 0;
    float pageHeight = 0;
    float topMargin = 0;
    float bottomMargin = 0;
    float leftMargin = 0;
    float rightMargin = 0;
    float headerDistance = 0;
    float footerDistance = 0;
    std::wstring fontName;
    float fontSize = 0;
    int color = 0;
    PageNumberSpec pageNumber;

    static constexpr float cm = 72.0f / 2.54f;
    static PageLayoutSpec forStandard(StandardId standard);
};

// ---------------- Normalizer ----------------
std::wstring normalizeDashes(const std::wstring& input, int& count);
std::wstring normalizeQuotes(const std::wstring& input, int& count);
std::wstring normalizeAmpersands(const std::wstring& input, int& count);
std::wstring normalizeCommaBeforeVa(const std::wstring& input, int& count);
std::wstring normalizeNumericRanges(const std::wstring& input, int& count);
// V06–V10 — quy tắc tùy chọn (chạy sau V01–V05/APA, trước khi trả kết quả).
std::wstring normalizeSpaces(const std::wstring& input, int& count);
std::wstring normalizeEllipsis(const std::wstring& input, int& count);
std::wstring normalizeBulletMarkers(const std::wstring& input, int& count);
std::wstring normalizeTonePlacement(const std::wstring& input, ToneStyle style, int& count);
std::wstring normalizeDecreeDates(const std::wstring& input, int& count);
NormalizeResult normalizeText(const std::wstring& input, StandardId standard, const std::vector<std::wstring>& protectedTerms = {},
                              const RuleOptions& options = RuleOptions());
NormalizeResult normalizeBlock(const std::wstring& input, StandardId standard, const std::vector<std::wstring>& protectedTerms = {},
                               const RuleOptions& options = RuleOptions());
// Từ điển bảo vệ: mỗi dòng một từ/cụm; bỏ qua dòng trống, dòng bắt đầu bằng '#'; cắt khoảng trắng; bỏ trùng (không phân biệt hoa/thường).
std::vector<std::wstring> parseProtectedTerms(const std::wstring& text);
std::wstring joinProtectedTerms(const std::vector<std::wstring>& terms);

// ---------------- Diff ----------------
std::vector<Hunk> hunkDiff(const std::wstring& oldText, const std::wstring& newText);

// ---------------- Detector ----------------
std::wstring foldVietnamese(const std::wstring& input);
DetectionResult detect(const std::wstring& rawText);
std::vector<std::wstring> reasonsFor(const DetectionResult& detection);

// ---------------- FormatPlanner ----------------
std::wstring cleanText(const std::wstring& text);
std::wstring matchKey(const std::wstring& text);
LayoutPlan planAdmin(const std::vector<ParagraphInfo>& paragraphs);
LayoutPlan planApa(const std::vector<ParagraphInfo>& paragraphs);

// ---------------- Labels (tiếng Việt; add-in bọc thêm tiếng Anh) ----------------
const wchar_t* styleKindLabel(const std::wstring& key);
const wchar_t* standardLabel(StandardId standard);
const wchar_t* shortStandardLabel(StandardId standard);
const wchar_t* countLabel(const std::wstring& key);

} // namespace gotchu
