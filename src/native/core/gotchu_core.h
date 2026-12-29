#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace gotchu {

enum class StandardId { General = 0, Admin = 1, Apa = 2, Custom = 3 };
enum class PlanAlign { Left = 0, Center = 1, Right = 2, Justify = 3 };

// Thể thức riêng (tùy chỉnh) có áp dụng thể thức không (Quy định chung thì không).
inline bool standardHasLayout(StandardId standard) { return standard != StandardId::General; }

// Vị trí số trang của thể thức riêng.
enum class PageNumberPlace
{
    None = 0,
    HeaderLeft = 1,
    HeaderCenter = 2,
    HeaderRight = 3,
    FooterLeft = 4,
    FooterCenter = 5,
    FooterRight = 6
};

// Thể thức riêng do người dùng định nghĩa (lưu trong Profile/preset): khổ giấy, lề, phông, cỡ,
// giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn, vị trí số trang, ẩn số trang trang đầu.
// Đơn vị: cm (kích thước), pt (cỡ chữ / khoảng cách đoạn), lần (giãn dòng).
struct CustomLayout
{
    float pageWidthCm = 21.0f;
    float pageHeightCm = 29.7f;
    float marginTopCm = 2.0f;
    float marginBottomCm = 2.0f;
    float marginLeftCm = 3.0f;
    float marginRightCm = 1.5f;
    float headerDistanceCm = 1.0f;
    float footerDistanceCm = 1.0f;
    std::wstring fontName = L"Times New Roman";
    float fontSize = 14.0f;
    float lineSpacing = 1.5f;         // số lần giãn dòng (0.8 - 5.0; 1.0 = đơn, 1.5, 2.0 = đôi)
    float firstLineIndentCm = 1.0f;   // dương = thụt đầu dòng, âm = thụt treo
    PlanAlign align = PlanAlign::Justify;
    float spaceBeforePt = 0.0f;
    float spaceAfterPt = 6.0f;
    PageNumberPlace pageNumber = PageNumberPlace::FooterCenter;
    bool hideFirstPage = false;
};

inline bool operator==(const CustomLayout& a, const CustomLayout& b)
{
    auto approx = [](float x, float y) { float d = x - y; return d > -0.0001f && d < 0.0001f; };
    return approx(a.pageWidthCm, b.pageWidthCm) && approx(a.pageHeightCm, b.pageHeightCm) &&
           approx(a.marginTopCm, b.marginTopCm) && approx(a.marginBottomCm, b.marginBottomCm) &&
           approx(a.marginLeftCm, b.marginLeftCm) && approx(a.marginRightCm, b.marginRightCm) &&
           approx(a.headerDistanceCm, b.headerDistanceCm) && approx(a.footerDistanceCm, b.footerDistanceCm) &&
           a.fontName == b.fontName && approx(a.fontSize, b.fontSize) &&
           approx(a.lineSpacing, b.lineSpacing) && approx(a.firstLineIndentCm, b.firstLineIndentCm) &&
           a.align == b.align && approx(a.spaceBeforePt, b.spaceBeforePt) && approx(a.spaceAfterPt, b.spaceAfterPt) &&
           a.pageNumber == b.pageNumber && a.hideFirstPage == b.hideFirstPage;
}
inline bool operator!=(const CustomLayout& a, const CustomLayout& b) { return !(a == b); }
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
    int lineSpacingRule = 0; // 0 = đơn, 1 = 1,5 dòng, 2 = đôi, 5 = bội số (dùng kèm lineSpacing)
    bool hasLineSpacing = false;
    float lineSpacing = 0;   // điểm (pt) khi lineSpacingRule = 5 (12 điểm = 1 dòng)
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
    bool isItalic = false;
    bool skipped = false;
    ParagraphInfo() {}
    ParagraphInfo(const std::wstring& t, bool table, bool centered, bool bold, bool skip = false, bool italic = false)
        : text(t), inTable(table), isCentered(centered), isBold(bold), isItalic(italic), skipped(skip) {}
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
    bool inFooter = false; // false = đầu trang (header), true = chân trang (footer)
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
    static PageLayoutSpec fromCustom(const CustomLayout& custom);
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
LayoutPlan planCustom(const std::vector<ParagraphInfo>& paragraphs, const CustomLayout& custom);

// ---------------- Labels (tiếng Việt; add-in bọc thêm tiếng Anh) ----------------
const wchar_t* styleKindLabel(const std::wstring& key);
const wchar_t* standardLabel(StandardId standard);
const wchar_t* shortStandardLabel(StandardId standard);
const wchar_t* countLabel(const std::wstring& key);

} // namespace gotchu
