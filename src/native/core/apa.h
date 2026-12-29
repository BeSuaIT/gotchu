#pragma once
#include <string>
#include <vector>
#include "gotchu_core.h"

namespace gotchu {

// ---------------- Trợ lý APA 7: gợi ý dòng tiêu đề (Heading 1-5) ----------------

struct ApaHeadingCandidate
{
    int paragraphIndex = 0; // 0-based trong danh sách đoạn bài chính (doc.Paragraphs)
    std::wstring text;
    int suggestedLevel = 1; // 1..5
    bool bold = false;
    bool italic = false;
    bool centered = false;
};

// Quét các đoạn (bài chính) để gợi ý dòng tiêu đề và cấp Heading APA gợi ý.
std::vector<ApaHeadingCandidate> suggestApaHeadings(const std::vector<ParagraphInfo>& paragraphs);

// ---------------- Trợ lý APA 7: kiểm tra danh mục tham khảo & trích dẫn (chỉ báo cáo) ----------------

bool isApaReferenceHeading(const std::wstring& text);
std::wstring apaSortKey(const std::wstring& raw);

struct ApaReferenceEntry
{
    int paragraphIndex = 0;
    std::wstring text;
    std::wstring author;    // tên tác giả hiển thị (phần đầu trước năm)
    std::wstring authorKey; // khóa so khớp (không dấu, chữ thường, bỏ dấu câu)
    std::wstring sortKey;   // khóa sắp xếp ABC (authorKey; rỗng thì từ toàn mục)
    int year = 0;           // 0 = không tìm thấy năm
};

struct ApaCitation
{
    int paragraphIndex = 0;
    std::wstring raw;       // dạng hiển thị, vd "(Smith, 2020)" hoặc "Smith (2020)"
    std::wstring author;
    std::wstring authorKey;
    int year = 0;
};

struct ApaReferenceCheck
{
    int headingIndex = -1;
    std::wstring headingText;
    std::vector<ApaReferenceEntry> entries;
    std::vector<int> sortedOrder; // chỉ số mục theo thứ tự ABC đề xuất
    bool sorted = true;
    std::vector<ApaCitation> citations;
    std::vector<int> missingCitations;       // chỉ số trong citations: không có tác giả trong danh mục
    std::vector<int> yearMismatchCitations;  // chỉ số trong citations: có tác giả nhưng không khớp năm
    std::vector<int> uncitedEntries;         // chỉ số trong entries: không thấy trích dẫn trong bài
};

// Hàm thuần: nhận toàn bộ đoạn bài chính (theo thứ tự), tìm mục "Tài liệu tham khảo"/"References",
// tách danh mục + trích dẫn và đối chiếu. Không sửa nội dung.
ApaReferenceCheck checkApaReferences(const std::vector<std::wstring>& paragraphs);

} // namespace gotchu
