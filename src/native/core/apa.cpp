#include "apa.h"
#include "text_util.h"
#include <algorithm>
#include <set>
#include <utility>

namespace gotchu {

namespace {

std::wstring collapseSpaces(const std::wstring& raw)
{
    std::wstring out;
    out.reserve(raw.size());
    bool pendingSpace = false;
    for (size_t i = 0; i < raw.size(); i++)
    {
        wchar_t c = raw[i];
        if (c == 0xFFFC || c == L'\r' || c == L'\n') continue;
        if (isWhiteSpace(c)) { if (!out.empty()) pendingSpace = true; continue; }
        if (pendingSpace) { out.push_back(L' '); pendingSpace = false; }
        out.push_back(c);
    }
    return trim(out);
}

std::wstring displayText(const std::wstring& raw)
{
    return collapseSpaces(raw);
}

bool isAllUppercaseLetters(const std::wstring& text)
{
    int letters = 0;
    bool anyLower = false;
    for (wchar_t c : text)
    {
        if (!isLetter(c)) continue;
        letters++;
        std::wstring one(1, c);
        if (one != toUpper(one)) anyLower = true;
    }
    return letters >= 3 && !anyLower;
}

bool startsWithWord(const std::wstring& folded, const wchar_t* word)
{
    size_t n = wcslen(word);
    if (folded.compare(0, n, word) != 0) return false;
    return folded.size() == n || !isRegexWordChar(folded[n]);
}

int detectNumberingDepth(const std::wstring& text)
{
    size_t p = 0;
    int components = 0;
    while (p < text.size())
    {
        size_t start = p;
        while (p < text.size() && isAsciiDigit(text[p])) p++;
        if (p == start) break;
        components++;
        if (p < text.size() && (text[p] == L'.' || text[p] == L'-'))
        {
            if (text[p] == L'-') { p++; break; }
            p++;
            // "1. " (dấu chấm kết thúc) hay "1.1" (tiếp tục cấp)
            if (p >= text.size() || !isAsciiDigit(text[p]))
            {
                if (p - 1 < text.size() && text[p - 1] == L'.')
                {
                    // dấu chấm cuối: phải có khoảng trắng hoặc hết dòng
                    if (p < text.size() && !isWhiteSpace(text[p])) { components = 0; }
                }
                break;
            }
            continue;
        }
        if (p < text.size() && text[p] == L')') { p++; }
        break;
    }
    if (components <= 0) return 0;
    if (components > 5) components = 5;
    // Kiểm tra ký tự ngay sau phần số: nếu không phải khoảng trắng / hết dòng thì không phải số thứ tự tiêu đề.
    if (p < text.size() && !isWhiteSpace(text[p]) && text[p] != L')') return 0;
    return components;
}

int keywordHeadingLevel(const std::wstring& rawText)
{
    // Bỏ tiền tố số thứ tự (vd "1.1 ") trước khi so khớp từ khóa. Dùng cả chữ gốc (giữ dấu) để
    // phân biệt "phần" (section) với "phân" (phân tích), "mục" với "mức".
    std::wstring sRaw = trimLeft(rawText);
    size_t p = 0;
    while (p < sRaw.size() && (isAsciiDigit(sRaw[p]) || sRaw[p] == L'.' || sRaw[p] == L')' || sRaw[p] == L'-')) p++;
    if (p > 0 && p < sRaw.size() && isWhiteSpace(sRaw[p])) sRaw = trimLeft(sRaw.substr(p));
    std::wstring lowerRaw = toLower(sRaw);
    std::wstring folded = foldVietnamese(sRaw);
    if (startsWithWord(lowerRaw, L"chương") || startsWithWord(lowerRaw, L"phần") ||
        startsWithWord(lowerRaw, L"chapter") || startsWithWord(folded, L"part") || startsWithWord(folded, L"section"))
        return 1;
    if (startsWithWord(lowerRaw, L"mục") || startsWithWord(lowerRaw, L"tiểu mục") || startsWithWord(folded, L"subsection"))
        return 2;
    static const wchar_t* const mainKeywords[] = {
        L"gioi thieu", L"introduction", L"phuong phap", L"phuong phap nghien cuu", L"methods", L"method",
        L"ket qua", L"results", L"ban luan", L"thao luan", L"discussion", L"ket luan", L"conclusion",
        L"conclusions", L"tong quan", L"co so ly thuyet", L"literature review", L"tai lieu tham khao",
        L"references", L"loi cam on", L"acknowledgments", L"acknowledgements", L"tom tat", L"abstract",
        L"phu luc", L"appendix", L"appendices"
    };
    for (const wchar_t* kw : mainKeywords)
    {
        if (startsWithWord(folded, kw)) return 1;
    }
    return 0;
}

// ---------------- Danh mục tham khảo & trích dẫn ----------------

bool isReferenceHeadingText(const std::wstring& text)
{
    std::wstring key = matchKey(text);
    static const std::set<std::wstring> keys = {
        L"tai lieu tham khao", L"danh muc tai lieu tham khao", L"danh muc tham khao",
        L"tai lieu trich dan", L"references", L"reference list", L"bibliography"
    };
    return keys.count(key) > 0;
}

bool isAppendixHeadingText(const std::wstring& text)
{
    std::wstring key = matchKey(text);
    static const std::set<std::wstring> keys = { L"phu luc", L"appendix", L"appendices" };
    return keys.count(key) > 0;
}

std::wstring stripTrailingPunct(std::wstring s)
{
    s = trim(s);
    while (!s.empty() && (s.back() == L'.' || s.back() == L',' || s.back() == L';' || s.back() == L':' || s.back() == L' '))
        s.pop_back();
    return trim(s);
}

std::wstring normalizeKey(const std::wstring& raw)
{
    std::wstring folded = foldVietnamese(collapseSpaces(raw));
    if (folded.empty() && !raw.empty()) folded = collapseSpaces(raw);
    std::wstring out;
    bool pendingSpace = false;
    for (wchar_t c : folded)
    {
        if (isWhiteSpace(c)) { if (!out.empty()) pendingSpace = true; continue; }
        if (isLetterOrDigit(c))
        {
            if (pendingSpace) { out.push_back(L' '); pendingSpace = false; }
            out.push_back(c);
        }
        else if (c == L'&' || c == L'/' || c == L'-')
        {
            if (!out.empty()) pendingSpace = true;
        }
    }
    return trim(out);
}

int findYearBracket(const std::wstring& text, size_t& openPos, size_t& yearPos)
{
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] != L'(' && text[i] != L'[') continue;
        size_t p = i + 1;
        while (p < text.size() && isWhiteSpace(text[p])) p++;
        if (p + 4 > text.size()) continue;
        bool digits = true;
        for (int k = 0; k < 4; k++) if (!isAsciiDigit(text[p + k])) { digits = false; break; }
        if (!digits) continue;
        if (p + 4 < text.size() && isAsciiDigit(text[p + 4])) continue;
        int year = (text[p] - L'0') * 1000 + (text[p + 1] - L'0') * 100 + (text[p + 2] - L'0') * 10 + (text[p + 3] - L'0');
        if (year < 1500 || year > 2099) continue;
        openPos = i;
        yearPos = p;
        return year;
    }
    return 0;
}

int findStandaloneYear(const std::wstring& text)
{
    for (size_t i = 0; i + 4 <= text.size(); i++)
    {
        if (i > 0 && isAsciiDigit(text[i - 1])) continue;
        if (i + 4 < text.size() && isAsciiDigit(text[i + 4])) continue;
        bool digits = true;
        for (int k = 0; k < 4; k++) if (!isAsciiDigit(text[i + k])) { digits = false; break; }
        if (!digits) continue;
        if (i > 0 && isLetter(text[i - 1])) continue;
        if (i + 4 < text.size() && isLetter(text[i + 4])) continue;
        int year = (text[i] - L'0') * 1000 + (text[i + 1] - L'0') * 100 + (text[i + 2] - L'0') * 10 + (text[i + 3] - L'0');
        if (year >= 1500 && year <= 2099) return year;
    }
    return 0;
}

ApaReferenceEntry parseReferenceEntry(const std::wstring& raw, int paragraphIndex)
{
    ApaReferenceEntry e;
    e.paragraphIndex = paragraphIndex;
    e.text = collapseSpaces(raw);
    size_t openPos = 0, yearPos = 0;
    e.year = findYearBracket(e.text, openPos, yearPos);
    std::wstring authorPart;
    if (e.year > 0)
    {
        authorPart = trim(e.text.substr(0, openPos));
    }
    else
    {
        e.year = findStandaloneYear(e.text);
        if (e.year > 0)
        {
            // Cắt trước năm nếu không có ngoặc (hiếm): lấy tối đa trước vị trí 4 số đầu tiên.
            for (size_t i = 0; i + 4 <= e.text.size(); i++)
            {
                if (e.text.compare(i, 4, std::to_wstring(e.year)) == 0) { authorPart = trim(e.text.substr(0, i)); break; }
            }
        }
        if (authorPart.empty()) authorPart = e.text;
    }
    authorPart = stripTrailingPunct(authorPart);
    // Tác giả đầu tiên: phần trước dấu phẩy đầu tiên (Smith, J., & Jones, K. -> Smith).
    size_t comma = authorPart.find(L',');
    if (comma != std::wstring::npos) authorPart = trim(authorPart.substr(0, comma));
    authorPart = stripTrailingPunct(authorPart);
    // Một số mục dạng "Smith (2020)." không có dấu phẩy: bỏ phần "& ..." nếu có.
    size_t amp = authorPart.find(L'&');
    if (amp != std::wstring::npos) authorPart = stripTrailingPunct(authorPart.substr(0, amp));
    e.author = authorPart;
    e.authorKey = normalizeKey(authorPart);
    e.sortKey = e.authorKey.empty() ? normalizeKey(e.text) : e.authorKey;
    return e;
}

std::wstring firstCitationAuthorKey(const std::wstring& rawAuthor)
{
    std::wstring s = collapseSpaces(rawAuthor);
    // Bỏ tiền tố dẫn dắt phổ biến trong trích dẫn trong ngoặc: "e.g., Smith", "xem Smith", "see Smith"...
    static const wchar_t* const prefixes[] = { L"e.g.,", L"e.g.", L"vd.,", L"vd.", L"ví dụ,", L"ví dụ", L"see ", L"xem ", L"cf. ", L"also ", L"và ", L"and " };
    bool changed = true;
    while (changed)
    {
        changed = false;
        std::wstring lower = trimLeft(s);
        std::wstring folded = foldVietnamese(lower);
        for (const wchar_t* prefix : prefixes)
        {
            std::wstring pfold = foldVietnamese(prefix);
            size_t n = pfold.size();
            if (folded.size() >= n && folded.compare(0, n, pfold) == 0)
            {
                s = trimLeft(lower.substr(n));
                changed = true;
                break;
            }
        }
    }
    // Bỏ hậu tố "et al." / "và cộng sự" / "and colleagues".
    std::wstring lower = toLower(s);
    const wchar_t* cutTokens[] = { L" et al", L" và cộng sự", L" and colleagues", L" & cộng sự" };
    size_t cut = std::wstring::npos;
    for (const wchar_t* tok : cutTokens)
    {
        size_t pos = lower.find(tok);
        if (pos != std::wstring::npos && (cut == std::wstring::npos || pos < cut)) cut = pos;
    }
    if (cut != std::wstring::npos) s = trim(s.substr(0, cut));
    // Nhiều tác giả: chỉ lấy tác giả đầu tiên (Smith & Jones / Smith and Jones / Smith và Jones).
    const wchar_t* connectors[] = { L" & ", L" and ", L" và ", L" &", L" và" };
    size_t firstSep = std::wstring::npos;
    std::wstring lowerNow = toLower(s);
    for (const wchar_t* sep : connectors)
    {
        size_t pos = lowerNow.find(sep);
        if (pos != std::wstring::npos && (firstSep == std::wstring::npos || pos < firstSep)) firstSep = pos;
    }
    if (firstSep != std::wstring::npos) s = trim(s.substr(0, firstSep));
    return normalizeKey(s);
}

bool isStopAuthorWord(const std::wstring& foldedWord)
{
    static const std::set<std::wstring> words = {
        L"nam", L"years", L"year", L"since", L"in", L"from", L"during", L"until", L"before", L"after",
        L"the", L"a", L"an", L"of", L"for", L"with", L"at", L"on", L"and", L"or", L"vao", L"tu", L"den",
        L"trong", L"ngoai", L"khoang", L"tai", L"theo", L"cho", L"boi", L"bang", L"la", L"co", L"duoc", L"va",
        L"see", L"xem", L"about", L"around", L"over", L"more", L"than", L"this", L"that", L"these", L"those",
        L"there", L"here", L"it", L"its", L"their", L"his", L"her", L"we", L"they", L"he", L"she"
    };
    return words.count(foldedWord) > 0;
}

std::vector<std::wstring> splitWords(const std::wstring& s)
{
    std::vector<std::wstring> words;
    std::wstring cur;
    for (wchar_t c : s)
    {
        if (isWhiteSpace(c)) { if (!cur.empty()) { words.push_back(cur); cur.clear(); } }
        else cur.push_back(c);
    }
    if (!cur.empty()) words.push_back(cur);
    return words;
}

std::wstring stripEdgePunct(std::wstring s)
{
    s = trim(s);
    while (!s.empty() && (s.front() == L'(' || s.front() == L'[' || s.front() == L'"' || s.front() == L'“' || s.front() == L'\'' || s.front() == L'‘' || s.front() == L',' || s.front() == L';' || s.front() == L'-' || s.front() == L'–'))
        s.erase(s.begin());
    while (!s.empty() && (s.back() == L',' || s.back() == L';' || s.back() == L':' || s.back() == L'.' && s.size() > 1)) s.pop_back();
    return trim(s);
}

void addCitationUnique(std::vector<ApaCitation>& list, const ApaCitation& c)
{
    if (c.authorKey.empty() || c.year <= 0) return;
    for (const ApaCitation& e : list)
        if (e.authorKey == c.authorKey && e.year == c.year) return;
    list.push_back(c);
}

void extractCitationsFromParagraph(const std::wstring& rawText, int paragraphIndex, std::vector<ApaCitation>& out)
{
    std::wstring text = collapseSpaces(rawText);
    if (text.empty()) return;

    // 1) Trích dẫn trong ngoặc: (Author, 2020; Author2 & Author3, 2021, p. 12)
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] != L'(') continue;
        size_t close = text.find(L')', i + 1);
        if (close == std::wstring::npos) break;
        std::wstring inside = text.substr(i + 1, close - i - 1);
        size_t partStart = 0;
        while (partStart <= inside.size())
        {
            size_t semi = inside.find(L';', partStart);
            std::wstring part = trim(inside.substr(partStart, semi == std::wstring::npos ? std::wstring::npos : semi - partStart));
            if (!part.empty())
            {
                // Tìm năm 4 số và dấu phẩy ngay trước nó.
                for (size_t p = 0; p + 4 <= part.size(); p++)
                {
                    if (!isAsciiDigit(part[p])) continue;
                    if (p + 4 < part.size() && isAsciiDigit(part[p + 4])) continue;
                    if (p > 0 && isAsciiDigit(part[p - 1])) continue;
                    bool digits = true;
                    for (int k = 1; k < 4; k++) if (!isAsciiDigit(part[p + k])) { digits = false; break; }
                    if (!digits) continue;
                    // Không cho phép chữ số dính liền sau (năm + chữ cái a/b hợp lệ, nhưng không phải số khác).
                    int year = (part[p] - L'0') * 1000 + (part[p + 1] - L'0') * 100 + (part[p + 2] - L'0') * 10 + (part[p + 3] - L'0');
                    if (year < 1500 || year > 2099) continue;
                    // Tìm dấu phẩy gần nhất trước năm.
                    size_t comma = part.rfind(L',', p);
                    if (comma == std::wstring::npos) continue;
                    // Giữa dấu phẩy và năm chỉ được có khoảng trắng.
                    bool onlyWs = true;
                    for (size_t q = comma + 1; q < p; q++) if (!isWhiteSpace(part[q])) { onlyWs = false; break; }
                    if (!onlyWs) continue;
                    std::wstring authorRaw = trim(part.substr(0, comma));
                    if (authorRaw.empty() || authorRaw.size() > 90) continue;
                    bool hasLetter = false;
                    for (wchar_t c : authorRaw) if (isLetter(c)) { hasLetter = true; break; }
                    if (!hasLetter) continue;
                    ApaCitation c;
                    c.paragraphIndex = paragraphIndex;
                    c.author = stripEdgePunct(authorRaw);
                    c.authorKey = firstCitationAuthorKey(authorRaw);
                    c.year = year;
                    c.raw = L"(" + part + L")";
                    addCitationUnique(out, c);
                    break; // mỗi phần chỉ lấy năm đầu tiên
                }
            }
            if (semi == std::wstring::npos) break;
            partStart = semi + 1;
        }
        i = close;
    }

    // 2) Trích dẫn kể chuyện: Smith (2020), Smith et al. (2021), Nguyễn Văn A (2020), Smith và Jones (2019)
    for (size_t i = 0; i + 4 < text.size(); i++)
    {
        if (text[i] != L'(') continue;
        size_t p = i + 1;
        while (p < text.size() && isWhiteSpace(text[p])) p++;
        if (p + 4 > text.size()) continue;
        bool digits = true;
        for (int k = 0; k < 4; k++) if (!isAsciiDigit(text[p + k])) { digits = false; break; }
        if (!digits) continue;
        if (p + 4 < text.size() && isAsciiDigit(text[p + 4])) continue;
        // Sau năm phải là ')' (có thể có khoảng trắng) — tránh số trang "(2020, p. 5)".
        size_t q = p + 4;
        while (q < text.size() && isWhiteSpace(text[q])) q++;
        if (q >= text.size() || text[q] != L')') continue;
        int year = (text[p] - L'0') * 1000 + (text[p + 1] - L'0') * 100 + (text[p + 2] - L'0') * 10 + (text[p + 3] - L'0');
        if (year < 1500 || year > 2099) continue;
        if (i == 0) continue;
        // Ký tự trước '(' phải là chữ/số hoặc khoảng trắng (không phải mở ngoặc/dấu câu khác).
        size_t back = i;
        while (back > 0 && isWhiteSpace(text[back - 1])) back--;
        if (back == 0) continue;
        wchar_t before = text[back - 1];
        if (before == L'(' || before == L'/' || before == L'-' || before == L'–' || before == L',') continue;
        if (!isLetterOrDigit(before) && before != L'.' && before != L')' && before != L'"' && before != L'”') continue;
        // Lùi về đầu cụm tác giả.
        size_t start = back;
        int guard = 0;
        while (start > 0 && guard < 90)
        {
            wchar_t c = text[start - 1];
            if (c == L'.' && start > 0)
            {
                // Dấu chấm sau "et al." vẫn thuộc cụm; dấu chấm câu thì dừng.
                // Nếu trước dấu chấm là "al" (et al.) thì tiếp tục.
                if (start >= 4 && toLower(text.substr(start - 4, 3)) == L" al") { start--; guard++; continue; }
                break;
            }
            if (c == L';' || c == L'!' || c == L'?' || c == L':' || c == L'\n' || c == L',' || c == L'(' || c == L')' || c == L'"' || c == L'“' || c == L'”')
                break;
            start--;
            guard++;
        }
        std::wstring phrase = trim(text.substr(start, i - start));
        phrase = trim(phrase);
        if (phrase.empty() || phrase.size() > 70) continue;
        // Bỏ từ dẫn dắt ở đầu (Theo, According to, By, In...).
        std::vector<std::wstring> words = splitWords(phrase);
        while (words.size() > 1 && isStopAuthorWord(foldVietnamese(words.front())))
            words.erase(words.begin());
        while (!words.empty())
        {
            std::wstring last = toLower(foldVietnamese(words.back()));
            if (last == L"the" || last == L"a" || last == L"an" || last == L"of" || last == L"and" || last == L"va") words.pop_back();
            else break;
        }
        if (words.empty() || words.size() > 7) continue;
        std::wstring cleaned;
        for (size_t w = 0; w < words.size(); w++) { if (w) cleaned += L" "; cleaned += words[w]; }
        cleaned = stripEdgePunct(cleaned);
        if (cleaned.empty()) continue;
        // Yêu cầu có ít nhất một chữ hoa (tên riêng/tác giả) để tránh cụm danh từ chung như "năm (2020)".
        bool anyUpper = false;
        for (wchar_t c : cleaned)
        {
            if (!isLetter(c)) continue;
            std::wstring one(1, c);
            if (one != toLower(one)) { anyUpper = true; break; }
        }
        if (!anyUpper) continue;
        std::wstring key = firstCitationAuthorKey(cleaned);
        if (key.empty()) continue;
        // Bỏ các từ khóa không phải tác giả.
        std::vector<std::wstring> firstWords = splitWords(key);
        if (firstWords.size() == 1 && isStopAuthorWord(firstWords.front())) continue;
        ApaCitation c;
        c.paragraphIndex = paragraphIndex;
        c.author = cleaned;
        c.authorKey = key;
        c.year = year;
        c.raw = phrase + L" (" + std::to_wstring(year) + L")";
        addCitationUnique(out, c);
        i = q;
    }
}

} // namespace

// ======================================================================
// Gợi ý tiêu đề Heading 1-5
// ======================================================================

std::vector<ApaHeadingCandidate> suggestApaHeadings(const std::vector<ParagraphInfo>& paragraphs)
{
    std::vector<ApaHeadingCandidate> out;
    for (size_t i = 0; i < paragraphs.size() && out.size() < 80; i++)
    {
        const ParagraphInfo& info = paragraphs[i];
        if (info.inTable || info.skipped) continue;
        std::wstring text = displayText(cleanText(info.text));
        if (text.empty()) continue;
        if (text.size() > 120) continue;
        wchar_t last = text.back();
        if (last == L'.' || last == L'!' || last == L'?') continue;
        wchar_t first = text.front();
        if (first == L'-' || first == L'–' || first == L'—' || first == L'•' || first == L'▪' || first == L'+' || first == L'*' || first == L'·') continue;

        std::vector<std::wstring> words = splitWords(text);
        if (words.size() > 18) continue;
        if (words.size() == 1 && text.size() > 40) continue;

        std::wstring folded = foldVietnamese(text);
        int depth = detectNumberingDepth(text);
        int kwLevel = keywordHeadingLevel(text);
        bool allCaps = isAllUppercaseLetters(text);
        bool formatted = info.isBold || info.isCentered || info.isItalic;
        bool signal = formatted || allCaps || depth > 0 || kwLevel > 0;
        if (!signal) continue;

        int level = 1;
        if (depth > 0) level = depth;
        else if (kwLevel > 0) level = kwLevel;
        else if (info.isCentered) level = 1;
        else if (info.isItalic) level = 3;
        else if (info.isBold) level = 2;
        else if (allCaps) level = 1;
        else level = 1;
        if (level < 1) level = 1;
        if (level > 5) level = 5;

        ApaHeadingCandidate c;
        c.paragraphIndex = (int)i;
        c.text = text;
        c.suggestedLevel = level;
        c.bold = info.isBold;
        c.italic = info.isItalic;
        c.centered = info.isCentered;
        out.push_back(c);
    }
    return out;
}

// ======================================================================
// Kiểm tra danh mục tham khảo & trích dẫn
// ======================================================================

bool isApaReferenceHeading(const std::wstring& text)
{
    return isReferenceHeadingText(text);
}

std::wstring apaSortKey(const std::wstring& raw)
{
    return normalizeKey(raw);
}

ApaReferenceCheck checkApaReferences(const std::vector<std::wstring>& paragraphs)
{
    ApaReferenceCheck result;
    for (size_t i = 0; i < paragraphs.size(); i++)
    {
        if (isReferenceHeadingText(paragraphs[i]))
        {
            result.headingIndex = (int)i;
            result.headingText = displayText(paragraphs[i]);
            break;
        }
    }

    // 1) Tách danh mục tham khảo sau tiêu đề mục.
    if (result.headingIndex >= 0)
    {
        for (size_t i = (size_t)result.headingIndex + 1; i < paragraphs.size(); i++)
        {
            std::wstring text = displayText(paragraphs[i]);
            if (text.empty()) continue;
            if (isAppendixHeadingText(paragraphs[i])) break;
            result.entries.push_back(parseReferenceEntry(paragraphs[i], (int)i));
        }
    }

    // 2) Quét trích dẫn trong bài (trước mục tham khảo; nếu không có mục thì toàn bộ).
    size_t bodyEnd = result.headingIndex >= 0 ? (size_t)result.headingIndex : paragraphs.size();
    for (size_t i = 0; i < bodyEnd; i++)
        extractCitationsFromParagraph(paragraphs[i], (int)i, result.citations);

    // 3) Thứ tự ABC (authorKey, rồi năm, rồi toàn văn).
    result.sortedOrder.resize(result.entries.size());
    for (size_t i = 0; i < result.entries.size(); i++) result.sortedOrder[i] = (int)i;
    auto lessEntry = [&result](int a, int b) {
        const ApaReferenceEntry& x = result.entries[(size_t)a];
        const ApaReferenceEntry& y = result.entries[(size_t)b];
        if (x.sortKey != y.sortKey) return x.sortKey < y.sortKey;
        if (x.year != y.year) return x.year < y.year;
        return normalizeKey(x.text) < normalizeKey(y.text);
    };
    std::stable_sort(result.sortedOrder.begin(), result.sortedOrder.end(), lessEntry);
    result.sorted = true;
    for (size_t i = 0; i < result.sortedOrder.size(); i++)
        if (result.sortedOrder[i] != (int)i) { result.sorted = false; break; }

    // 4) Đối chiếu trích dẫn ↔ danh mục.
    std::set<std::wstring> entryAuthors;
    for (const ApaReferenceEntry& e : result.entries)
        if (!e.authorKey.empty()) entryAuthors.insert(e.authorKey);
    for (size_t ci = 0; ci < result.citations.size(); ci++)
    {
        const ApaCitation& c = result.citations[ci];
        if (c.authorKey.empty() || c.year <= 0) continue;
        if (entryAuthors.count(c.authorKey) == 0)
        {
            result.missingCitations.push_back((int)ci);
            continue;
        }
        bool yearFound = false;
        for (const ApaReferenceEntry& e : result.entries)
            if (e.authorKey == c.authorKey && e.year == c.year) { yearFound = true; break; }
        if (!yearFound) result.yearMismatchCitations.push_back((int)ci);
    }
    // Mục không được trích dẫn trong bài.
    for (size_t ei = 0; ei < result.entries.size(); ei++)
    {
        const ApaReferenceEntry& e = result.entries[ei];
        if (e.authorKey.empty()) continue;
        bool cited = false;
        for (const ApaCitation& c : result.citations)
            if (c.authorKey == e.authorKey) { cited = true; break; }
        if (!cited) result.uncitedEntries.push_back((int)ei);
    }
    return result;
}

} // namespace gotchu
