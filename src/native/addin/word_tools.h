#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>

// Tiện ích bổ sung — thao tác Word trên tài liệu đang mở.
// Nhóm tiện ích (đọc số tiền, căn giữa bảng/ảnh, lặp dòng tiêu đề bảng, căn ô,
// giữ cùng đoạn sau, tô vàng chỗ trống, kiểm tra thể thức, bố cục, trang giấy,
// số trang, đường kẻ, chữ & dấu, hiển thị) lấy cảm hứng từ add-in
// "Chuẩn hóa thể thức" của Nguyễn Ngọc Tiến (@tiennn.ict) — https://ngoctien.id.vn/
namespace wt {

std::wstring selectionText(IDispatch* app);
bool insertMoneyReading(IDispatch* app, const std::wstring& reading, std::wstring& error);

int countTables(IDispatch* app);
int centerTables(IDispatch* app);

int countInlineImages(IDispatch* app);
int centerImages(IDispatch* app);

int repeatHeaderRows(IDispatch* app);
int alignSelectionTables(IDispatch* app, bool centerBoth); // true: giữa ngang + dọc; false: trên
int keepWithNext(IDispatch* app);

int countPlaceholders(IDispatch* app);
int highlightPlaceholders(IDispatch* app);

// --- 3.3.0: kiểm tra, bố cục, trang giấy, chữ & dấu, hiển thị ---
struct CheckResult
{
    int pageIssues = 0;
    int structureIssues = 0;
    int fontIssues = 0;
    int sizeIssues = 0;
    int spacingIssues = 0;
    int indentIssues = 0;
    int comments = 0;
    int paragraphs = 0;
    int total() const { return pageIssues + structureIssues + fontIssues + sizeIssues + spacingIssues + indentIssues; }
};
CheckResult checkFormatting(IDispatch* app);
int removeCheckComments(IDispatch* app);

int applyPageSetup(IDispatch* app);
int insertPageNumbers(IDispatch* app);
// 1 = đã chèn, 0 = con trỏ đang ở trang cùng hướng (không làm gì)
int insertOrientationPage(IDispatch* app, bool landscape);
// 1 = đã xóa trang thừa, 0 = không có trang thừa, 2 = đã thử nhưng không bỏ được trang
int removeTrailingBlankPage(IDispatch* app);
int addDividerLine(IDispatch* app, int role); // 0 tất cả, 1 tiêu ngữ, 2 cơ quan, 3 trích yếu, 4 phụ lục

struct CleanBreakResult
{
    int trimmed = 0;
    int lineBreaks = 0;
    int appendix = 0;
};
CleanBreakResult countCleanBreaks(IDispatch* app);
CleanBreakResult applyCleanBreaks(IDispatch* app);

struct LayoutConvertResult
{
    bool headerFound = false;
    bool headerConverted = false;
    bool signerFound = false;
    bool signerConverted = false;
};
// mode: 0 = Quốc hiệu – Tiêu ngữ – Cơ quan ban hành, 1 = Nơi nhận – Người ký, 2 = cả hai
LayoutConvertResult convertLayout(IDispatch* app, int mode);

int setBodyFontSize(IDispatch* app, float size);
int applyTonePlacementDoc(IDispatch* app, bool newStyle, int& charsChanged);
int applyIyDoc(IDispatch* app, bool useI, int& wordsChanged);
int applyDecimalCommaDoc(IDispatch* app, int& numbersChanged);
// dir: -1 co lại, 0 về normal, +1 giãn ra; trả về true nếu đã áp dụng
bool adjustSelectionSpacing(IDispatch* app, int dir);
// Bước co/giãn mỗi lần bấm (pt), mặc định 0.1, cho phép 0.05–2.0; lưu registry.
double getCharSpacingStep(bool expand);
void setCharSpacingStep(bool expand, double value);

struct FitResult
{
    int fixed = 0;
    int noOrphan = 0;
    int failed = 0;
    int skipped = 0;
    bool noSelection = false;
};
FitResult fitSelectedParagraphs(IDispatch* app);

// true nếu đã xử lý; false nếu con trỏ không ở trong bảng
bool cleanExcelTables(IDispatch* app, int& cellsChanged);
bool insertQrCode(IDispatch* app, const std::wstring& text, std::wstring& error);
int convertLegacyToUnicode(IDispatch* app, int& charsChanged);

} // namespace wt
