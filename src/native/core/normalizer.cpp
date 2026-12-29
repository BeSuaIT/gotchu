#include "gotchu_core.h"
#include "text_util.h"
#include <climits>

namespace gotchu {

static const wchar_t* kOpenBeforeChars = L"([{\u201C\u2018-\u2013\u2014/";
static const wchar_t* kCloseAfterChars = L".,;:!?\u2026)]}\u201D\u2019";
static const wchar_t* kAmpRightBoundaryChars = L")]},.;:!?\u201D\u2019";

static bool isLongDash(wchar_t c)
{
    return (c >= 0x2010 && c <= 0x2015) || c == 0x2212 || c == 0xFE58 || c == 0xFE63 || c == 0xFF0D;
}

static bool isOpenBefore(wchar_t prev)
{
    return prev == 0 || isWhiteSpace(prev) || containsChar(kOpenBeforeChars, prev);
}

static bool isCloseAfter(wchar_t next)
{
    return next == 0 || isWhiteSpace(next) || containsChar(kCloseAfterChars, next);
}

std::wstring normalizeDashes(const std::wstring& input, int& count)
{
    count = 0;
    std::wstring out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); i++)
    {
        wchar_t c = input[i];
        if (isLongDash(c)) { out.push_back(L'-'); count++; }
        else out.push_back(c);
    }
    return out;
}

std::wstring normalizeQuotes(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;

    std::wstring out;
    out.reserve(input.size() + 8);
    bool doubleOpen = false;
    bool nestedSingleOpen = false;
    bool topSingle = false;

    for (size_t i = 0; i < input.size(); i++)
    {
        wchar_t ch = input[i];
        wchar_t prev = i > 0 ? input[i - 1] : 0;
        wchar_t next = i + 1 < input.size() ? input[i + 1] : 0;

        if (ch == L'"')
        {
            bool openBefore = isOpenBefore(prev);
            bool closeAfter = isCloseAfter(next);
            bool looksOpen = openBefore && !closeAfter;
            bool looksClose = prev != 0 && !isWhiteSpace(prev) && closeAfter;

            if (!doubleOpen)
            {
                if (looksClose && !openBefore)
                {
                    out.push_back(0x201D); // ”
                }
                else
                {
                    out.push_back(0x201C); // “
                    doubleOpen = true;
                    nestedSingleOpen = false;
                    topSingle = false;
                }
                count++;
                continue;
            }

            if (nestedSingleOpen)
            {
                bool nestedOpenAgain = looksOpen && !looksClose;
                out.push_back(nestedOpenAgain ? 0x2018 : 0x2019); // ‘ / ’
                nestedSingleOpen = nestedOpenAgain;
                count++;
                continue;
            }

            if (looksOpen && !looksClose)
            {
                out.push_back(0x2018); // ‘
                nestedSingleOpen = true;
                count++;
                continue;
            }

            out.push_back(0x201D); // ”
            doubleOpen = false;
            topSingle = false;
            count++;
            continue;
        }

        if (ch == L'\'')
        {
            // Apostrophe trong từ tiếng Anh: giữ nguyên ký tự thẳng.
            if (isWordChar(prev) && isWordChar(next))
            {
                out.push_back(L'\'');
                continue;
            }

            // '90s… : apostrophe đầu từ.
            if (next != 0 && isAsciiDigit(next) && isOpenBefore(prev))
            {
                out.push_back(L'\'');
                continue;
            }

            // 'n' trong "rock 'n' roll".
            if ((next == L'n' || next == L'N') && i + 2 < input.size() && input[i + 2] == L'\'' &&
                (i + 3 >= input.size() || !isWordChar(input[i + 3])))
            {
                out.push_back(L'\'');
                continue;
            }

            bool openBefore = isOpenBefore(prev);
            bool closeAfter = isCloseAfter(next);
            bool looksOpen = openBefore && next != 0 && !isWhiteSpace(next);
            bool looksClose = prev != 0 && !isWhiteSpace(prev) && closeAfter;

            if (nestedSingleOpen)
            {
                if (looksClose || !looksOpen)
                {
                    out.push_back(0x2019);
                    nestedSingleOpen = false;
                }
                else
                {
                    out.push_back(0x2018);
                }
                count++;
                continue;
            }

            if (topSingle && doubleOpen)
            {
                if (looksClose || !looksOpen)
                {
                    out.push_back(0x201D);
                    doubleOpen = false;
                    topSingle = false;
                }
                else
                {
                    out.push_back(0x2018);
                    nestedSingleOpen = true;
                }
                count++;
                continue;
            }

            if (isWordChar(prev) && !looksOpen)
            {
                out.push_back(L'\'');
                continue;
            }

            if (!doubleOpen)
            {
                if (looksClose && !looksOpen)
                {
                    out.push_back(L'\'');
                    continue;
                }
                out.push_back(0x201C);
                doubleOpen = true;
                topSingle = true;
                nestedSingleOpen = false;
                count++;
                continue;
            }

            if (looksOpen)
            {
                out.push_back(0x2018);
                nestedSingleOpen = true;
                count++;
                continue;
            }

            out.push_back(L'\'');
            continue;
        }

        if (ch == 0x201C) // “
        {
            if (!doubleOpen)
            {
                out.push_back(0x201C);
                doubleOpen = true;
                topSingle = false;
                nestedSingleOpen = false;
            }
            else if (!nestedSingleOpen)
            {
                out.push_back(0x2018);
                nestedSingleOpen = true;
                count++;
            }
            else
            {
                out.push_back(0x2018);
            }
            continue;
        }

        if (ch == 0x201D) // ”
        {
            if (nestedSingleOpen)
            {
                out.push_back(0x2019);
                nestedSingleOpen = false;
                count++;
            }
            else
            {
                out.push_back(0x201D);
                doubleOpen = false;
                topSingle = false;
            }
            continue;
        }

        if (ch == 0x2018) // ‘
        {
            if (!doubleOpen)
            {
                out.push_back(0x201C);
                doubleOpen = true;
                topSingle = true;
                nestedSingleOpen = false;
                count++;
            }
            else
            {
                out.push_back(0x2018);
                nestedSingleOpen = true;
            }
            continue;
        }

        if (ch == 0x2019) // ’
        {
            if (nestedSingleOpen)
            {
                out.push_back(0x2019);
                nestedSingleOpen = false;
            }
            else if (topSingle && doubleOpen)
            {
                out.push_back(0x201D);
                doubleOpen = false;
                topSingle = false;
            }
            else
            {
                out.push_back(0x2019);
            }
            continue;
        }

        out.push_back(ch);
    }

    return out;
}

static bool isWordPatternChar(wchar_t c)
{
    return isAsciiLetter(c) || c == L'.' || c == L'\'' || c == 0x2019 || c == L'-';
}

static bool hasAsciiLower(const std::wstring& s)
{
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= L'a' && s[i] <= L'z') return true;
    return false;
}

static bool findLeftWord(const std::wstring& text, int ampIndex, std::wstring& word)
{
    int p = ampIndex;
    while (p > 0 && isWhiteSpace(text[(size_t)p - 1])) p--;
    int end = p;
    int start = end;
    while (start > 0 && isWordPatternChar(text[(size_t)start - 1])) start--;
    // Regex bắt đầu bằng [A-Za-z]: bỏ qua dấu câu ở đầu chuỗi ứng viên.
    while (start < end && !isAsciiLetter(text[(size_t)start])) start++;
    if (start >= end) return false;
    if (start > 0 && isLetterOrDigit(text[(size_t)start - 1])) return false;
    word = text.substr((size_t)start, (size_t)(end - start));
    return true;
}

static bool findRightWord(const std::wstring& text, int ampIndex, std::wstring& word)
{
    int n = (int)text.size();
    int p = ampIndex + 1;
    while (p < n && isWhiteSpace(text[(size_t)p])) p++;
    if (p >= n || !isAsciiLetter(text[(size_t)p])) return false;
    int start = p;
    while (p < n && isWordPatternChar(text[(size_t)p])) p++;
    if (p < n && isLetterOrDigit(text[(size_t)p])) return false;
    word = text.substr((size_t)start, (size_t)(p - start));
    return true;
}

static bool shouldKeepAmpersand(const std::wstring& text, int index)
{
    int n = (int)text.size();
    wchar_t prev = index > 0 ? text[(size_t)index - 1] : 0;
    wchar_t next = index + 1 < n ? text[(size_t)index + 1] : 0;

    // Token dính liền kiểu R&D, P&G, AT&T, M&A, Q&A, URL ?a=1&b=2.
    if (isAsciiAlnum(prev) && isAsciiAlnum(next)) return true;

    std::wstring leftWord, rightWord;
    if (!findLeftWord(text, index, leftWord) || !findRightWord(text, index, rightWord)) return false;

    bool leftCap = !leftWord.empty() && leftWord[0] >= L'A' && leftWord[0] <= L'Z';
    bool rightCap = !rightWord.empty() && rightWord[0] >= L'A' && rightWord[0] <= L'Z';
    bool leftLower = hasAsciiLower(leftWord);
    bool rightLower = hasAsciiLower(rightWord);

    return leftCap && rightCap && (leftLower || rightLower);
}

std::wstring normalizeAmpersands(const std::wstring& input, int& count)
{
    count = 0;
    if (input.find(L'&') == std::wstring::npos) return input;

    std::wstring out;
    out.reserve(input.size() + 8);
    int n = (int)input.size();
    for (int i = 0; i < n; i++)
    {
        wchar_t ch = input[(size_t)i];
        if (ch != L'&' || shouldKeepAmpersand(input, i))
        {
            out.push_back(ch);
            continue;
        }

        wchar_t prev = i > 0 ? input[(size_t)i - 1] : 0;
        wchar_t next = i + 1 < n ? input[(size_t)i + 1] : 0;
        bool leftBoundary = isOpenBefore(prev);
        bool rightBoundary = next == 0 || isWhiteSpace(next) ||
                             containsChar(kAmpRightBoundaryChars, next) || next == L',';
        bool onlySpacesBefore = true;
        for (int k = 0; k < i; k++)
        {
            if (!isWhiteSpace(input[(size_t)k])) { onlySpacesBefore = false; break; }
        }

        if (!leftBoundary) out.push_back(L' ');
        out += onlySpacesBefore ? L"Và" : L"và";
        if (!rightBoundary) out.push_back(L' ');
        count++;
    }
    return out;
}

// Tương đương regex ,\s*[vV]à(?![\p{L}\p{N}])
std::wstring normalizeCommaBeforeVa(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;

    std::wstring out;
    out.reserve(input.size());
    int n = (int)input.size();
    int i = 0;
    while (i < n)
    {
        if (input[(size_t)i] == L',')
        {
            int j = i + 1;
            while (j < n && isWhiteSpace(input[(size_t)j])) j++;
            if (j + 1 < n && (input[(size_t)j] == L'v' || input[(size_t)j] == L'V') &&
                input[(size_t)j + 1] == 0x00E0) // à
            {
                int k = j + 2;
                if (k >= n || !isLetterOrDigit(input[(size_t)k]))
                {
                    out += L" và";
                    count++;
                    i = k;
                    continue;
                }
            }
        }
        out.push_back(input[(size_t)i]);
        i++;
    }
    return out;
}

struct IntRange { int start; int end; };

// Tương đương \b0\d{1,4}[- ]\d{3,4}[- ]\d{3,4}\b
static void findPhoneRanges(const std::wstring& input, std::vector<IntRange>& ranges)
{
    int n = (int)input.size();
    for (int i = 0; i < n; i++)
    {
        if (input[(size_t)i] != L'0') continue;
        if (i > 0 && isRegexWordChar(input[(size_t)i - 1])) continue;

        int p = i + 1;
        int d1 = 0;
        while (p < n && isAsciiDigit(input[(size_t)p]) && d1 < 5) { p++; d1++; }
        if (d1 < 1 || d1 > 4) continue;
        if (p >= n || (input[(size_t)p] != L'-' && input[(size_t)p] != L' ')) continue;
        p++;

        int d2 = 0;
        while (p < n && isAsciiDigit(input[(size_t)p]) && d2 < 5) { p++; d2++; }
        if (d2 < 3 || d2 > 4) continue;
        if (p >= n || (input[(size_t)p] != L'-' && input[(size_t)p] != L' ')) continue;
        p++;

        int d3 = 0;
        while (p < n && isAsciiDigit(input[(size_t)p]) && d3 < 5) { p++; d3++; }
        if (d3 < 3 || d3 > 4) continue;
        if (p < n && isRegexWordChar(input[(size_t)p])) continue;

        IntRange r; r.start = i; r.end = p;
        ranges.push_back(r);
        i = p - 1;
    }
}

// Tương đương regex (\p{N})[ \t]*[-\u2013][ \t]*(\p{N})
static bool matchNumericRangeAt(const std::wstring& s, int pos, int& endPos, int& rightIndex)
{
    int n = (int)s.size();
    if (pos >= n || !isDigit(s[(size_t)pos])) return false;
    int j = pos + 1;
    while (j < n && (s[(size_t)j] == L' ' || s[(size_t)j] == L'\t')) j++;
    if (j >= n || (s[(size_t)j] != L'-' && s[(size_t)j] != 0x2013)) return false;
    j++;
    while (j < n && (s[(size_t)j] == L' ' || s[(size_t)j] == L'\t')) j++;
    if (j >= n || !isDigit(s[(size_t)j])) return false;
    rightIndex = j;
    endPos = j + 1;
    return true;
}

std::wstring normalizeNumericRanges(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;

    std::vector<IntRange> protectedRanges;
    findPhoneRanges(input, protectedRanges);

    std::wstring out;
    out.reserve(input.size() + 4);
    int lastIndex = 0;
    int n = (int)input.size();
    int i = 0;
    while (i < n)
    {
        int endPos = 0, rightIndex = 0;
        if (matchNumericRangeAt(input, i, endPos, rightIndex))
        {
            bool insideProtected = false;
            for (size_t k = 0; k < protectedRanges.size(); k++)
            {
                if (i >= protectedRanges[k].start && endPos <= protectedRanges[k].end)
                {
                    insideProtected = true;
                    break;
                }
            }
            if (!insideProtected)
            {
                std::wstring replacement;
                replacement.push_back(input[(size_t)i]);
                replacement.push_back(0x2013); // –
                replacement.push_back(input[(size_t)rightIndex]);
                std::wstring matched = input.substr((size_t)i, (size_t)(endPos - i));
                if (matched != replacement)
                {
                    out.append(input, (size_t)lastIndex, (size_t)(i - lastIndex));
                    out += replacement;
                    lastIndex = endPos;
                    count++;
                }
            }
            i = endPos;
            continue;
        }
        i++;
    }
    out.append(input, (size_t)lastIndex, (size_t)(n - lastIndex));
    return out;
}

// ======================================================================
// Quy tắc tùy chọn V06–V10 (mặc định tắt; bật riêng trong Tùy chọn)
// ======================================================================

static bool isSpaceOrTab(wchar_t c) { return c == L' ' || c == L'\t'; }

static bool isV06Punctuation(wchar_t c)
{
    return c == L'.' || c == L',' || c == L';' || c == L':' || c == L'!' || c == L'?' ||
           c == 0x2026 || c == L')' || c == L']' || c == L'}';
}

static bool isV06OpenBracket(wchar_t c)
{
    return c == L'(' || c == L'[' || c == L'{';
}

// V06 — Khoảng trắng: bỏ space thừa trước dấu câu/trước ngoặc đóng, sau ngoặc mở,
// gộp nhiều space/tab liền nhau thành một space, bỏ space/tab cuối đoạn.
// Giữ nguyên khoảng trắng thụt lề đầu đoạn (và đầu dòng sau ngắt dòng mềm '\v').
std::wstring normalizeSpaces(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;
    std::wstring text = input;

    // 1) Bỏ khoảng trắng cuối đoạn.
    size_t end = text.size();
    while (end > 0 && isSpaceOrTab(text[end - 1])) end--;
    if (end < text.size())
    {
        text.resize(end);
        count++;
    }
    if (text.empty()) return text;

    // 2) Bỏ khoảng trắng ngay trước dấu câu / dấu đóng ngoặc.
    std::wstring out;
    out.reserve(text.size());
    size_t i = 0;
    while (i < text.size())
    {
        wchar_t c = text[i];
        if (isSpaceOrTab(c))
        {
            size_t j = i + 1;
            while (j < text.size() && isSpaceOrTab(text[j])) j++;
            if (j < text.size() && isV06Punctuation(text[j]))
            {
                count++;
                i = j;
                continue;
            }
            out.append(text, i, j - i);
            i = j;
            continue;
        }
        out.push_back(c);
        i++;
    }
    text.swap(out);

    // 3) Bỏ khoảng trắng ngay sau dấu mở ngoặc.
    out.clear();
    out.reserve(text.size());
    i = 0;
    while (i < text.size())
    {
        wchar_t c = text[i];
        out.push_back(c);
        i++;
        if (isV06OpenBracket(c))
        {
            size_t j = i;
            while (j < text.size() && isSpaceOrTab(text[j])) j++;
            if (j > i)
            {
                count++;
                i = j;
            }
        }
    }
    text.swap(out);

    // 4) Gộp nhiều space/tab liền nhau thành một space (trừ thụt lề đầu đoạn).
    out.clear();
    out.reserve(text.size());
    bool atLineStart = true;
    i = 0;
    while (i < text.size())
    {
        wchar_t c = text[i];
        if (isSpaceOrTab(c))
        {
            size_t j = i + 1;
            while (j < text.size() && isSpaceOrTab(text[j])) j++;
            size_t runLen = j - i;
            if (atLineStart)
            {
                out.append(text, i, runLen);
            }
            else if (runLen > 1)
            {
                out.push_back(L' ');
                count++;
            }
            else
            {
                out.append(text, i, runLen);
            }
            i = j;
            atLineStart = false;
            continue;
        }
        out.push_back(c);
        atLineStart = (c == L'\v' || c == L'\n' || c == L'\r');
        i++;
    }
    text.swap(out);
    return text;
}

// V07 — Dấu ba chấm: "..." → "…" (mỗi cụm 3 dấu chấm liên tiếp; ".." giữ nguyên).
std::wstring normalizeEllipsis(const std::wstring& input, int& count)
{
    count = 0;
    if (input.find(L"...") == std::wstring::npos) return input;
    std::wstring out;
    out.reserve(input.size());
    size_t i = 0;
    while (i < input.size())
    {
        if (input.compare(i, 3, L"...") == 0)
        {
            out.push_back(0x2026);
            count++;
            i += 3;
        }
        else
        {
            out.push_back(input[i]);
            i++;
        }
    }
    return out;
}

// V08 — Gạch đầu dòng: thống nhất •, ▪, + ở đầu đoạn thành "-".
// '+' chỉ đổi khi theo sau là khoảng trắng hoặc chữ cái (tránh "+84...", "+5").
std::wstring normalizeBulletMarkers(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;
    std::wstring out;
    out.reserve(input.size());
    bool lineStart = true;
    size_t i = 0;
    while (i < input.size())
    {
        wchar_t c = input[i];
        if (lineStart)
        {
            if (isSpaceOrTab(c))
            {
                out.push_back(c);
                i++;
                continue;
            }
            bool isBullet = (c == 0x2022 || c == 0x25AA); // •, ▪
            bool isPlusBullet = (c == L'+' && i + 1 < input.size() &&
                                 (isSpaceOrTab(input[i + 1]) || isLetter(input[i + 1])));
            if (isBullet || isPlusBullet)
            {
                out.push_back(L'-');
                count++;
                lineStart = false;
                i++;
                continue;
            }
            lineStart = false;
        }
        out.push_back(c);
        if (c == L'\v' || c == L'\n' || c == L'\r') lineStart = true;
        i++;
    }
    return out;
}

struct ToneVowelEntry
{
    wchar_t c;
    wchar_t base;
    bool upper;
    int tone;
};

static const ToneVowelEntry* toneVowelTable(size_t& count)
{
    static const ToneVowelEntry kEntries[] = {
        // a
        { 0x00E0, L'a', false, 0 }, { 0x00E1, L'a', false, 1 }, { 0x1EA3, L'a', false, 2 }, { 0x00E3, L'a', false, 3 }, { 0x1EA1, L'a', false, 4 },
        { 0x00C0, L'a', true, 0 },  { 0x00C1, L'a', true, 1 },  { 0x1EA2, L'a', true, 2 },  { 0x00C3, L'a', true, 3 },  { 0x1EA0, L'a', true, 4 },
        // e
        { 0x00E8, L'e', false, 0 }, { 0x00E9, L'e', false, 1 }, { 0x1EBB, L'e', false, 2 }, { 0x1EBD, L'e', false, 3 }, { 0x1EB9, L'e', false, 4 },
        { 0x00C8, L'e', true, 0 },  { 0x00C9, L'e', true, 1 },  { 0x1EBA, L'e', true, 2 },  { 0x1EBC, L'e', true, 3 },  { 0x1EB8, L'e', true, 4 },
        // o
        { 0x00F2, L'o', false, 0 }, { 0x00F3, L'o', false, 1 }, { 0x1ECF, L'o', false, 2 }, { 0x00F5, L'o', false, 3 }, { 0x1ECD, L'o', false, 4 },
        { 0x00D2, L'o', true, 0 },  { 0x00D3, L'o', true, 1 },  { 0x1ECE, L'o', true, 2 },  { 0x00D5, L'o', true, 3 },  { 0x1ECC, L'o', true, 4 },
        // u
        { 0x00F9, L'u', false, 0 }, { 0x00FA, L'u', false, 1 }, { 0x1EE7, L'u', false, 2 }, { 0x0169, L'u', false, 3 }, { 0x1EE5, L'u', false, 4 },
        { 0x00D9, L'u', true, 0 },  { 0x00DA, L'u', true, 1 },  { 0x1EE6, L'u', true, 2 },  { 0x0168, L'u', true, 3 },  { 0x1EE4, L'u', true, 4 },
        // y
        { 0x1EF3, L'y', false, 0 }, { 0x00FD, L'y', false, 1 }, { 0x1EF7, L'y', false, 2 }, { 0x1EF9, L'y', false, 3 }, { 0x1EF5, L'y', false, 4 },
        { 0x1EF2, L'y', true, 0 },  { 0x00DD, L'y', true, 1 },  { 0x1EF6, L'y', true, 2 },  { 0x1EF8, L'y', true, 3 },  { 0x1EF4, L'y', true, 4 },
    };
    count = sizeof(kEntries) / sizeof(kEntries[0]);
    return kEntries;
}

static bool toneInfo(wchar_t c, wchar_t& baseLower, bool& upper, int& tone)
{
    size_t count = 0;
    const ToneVowelEntry* table = toneVowelTable(count);
    for (size_t k = 0; k < count; k++)
    {
        if (table[k].c == c)
        {
            baseLower = table[k].base;
            upper = table[k].upper;
            tone = table[k].tone;
            return true;
        }
    }
    return false;
}

static wchar_t accentedVowel(wchar_t baseLower, bool upper, int tone)
{
    size_t count = 0;
    const ToneVowelEntry* table = toneVowelTable(count);
    for (size_t k = 0; k < count; k++)
    {
        if (table[k].base == baseLower && table[k].upper == upper && table[k].tone == tone) return table[k].c;
    }
    return 0;
}

static bool plainVowelInfo(wchar_t c, wchar_t& baseLower, bool& upper)
{
    wchar_t lower = c;
    if (c >= L'A' && c <= L'Z') lower = (wchar_t)(c - L'A' + L'a');
    if (lower == L'a' || lower == L'e' || lower == L'o' || lower == L'u' || lower == L'y')
    {
        baseLower = lower;
        upper = (c != lower);
        return true;
    }
    return false;
}

static wchar_t plainVowelChar(wchar_t baseLower, bool upper)
{
    if (!upper) return baseLower;
    return (wchar_t)(baseLower - L'a' + L'A');
}

// V09 — Vị trí dấu thanh kiểu cũ/mới cho vần mở oa, oe, uy (hết âm tiết, không có phụ âm cuối):
//   Kiểu cũ:  hoà, thuỷ, khoẻ   (dấu trên nguyên âm thứ hai)
//   Kiểu mới: hòa, thủy, khỏe   (dấu trên nguyên âm thứ nhất)
// Không đụng "qu" (quý, quỳ) và các vần có phụ âm cuối (hoàn, hoàng, khoẻn...).
std::wstring normalizeTonePlacement(const std::wstring& input, ToneStyle style, int& count)
{
    count = 0;
    if (input.empty() || style == ToneStyle::Keep) return input;
    std::wstring out;
    out.reserve(input.size() + 8);
    size_t n = input.size();
    for (size_t i = 0; i < n;)
    {
        wchar_t c = input[i];
        bool afterPairIsBoundary = (i + 2 >= n) || !isLetterOrDigit(input[i + 2]);
        bool precededByQ = (i > 0 && (input[i - 1] == L'q' || input[i - 1] == L'Q'));
        if (style == ToneStyle::New)
        {
            // Kiểu cũ → mới: o + (à/á/ả/ã/ạ, è/é/ẻ/ẽ/ẹ) hoặc u + (ỳ/ý/ỷ/ỹ/ỵ) → dấu lên nguyên âm đầu.
            wchar_t b1 = 0;
            bool u1 = false;
            if (i + 1 < n && afterPairIsBoundary && plainVowelInfo(c, b1, u1) &&
                (b1 == L'o' || (b1 == L'u' && !precededByQ)))
            {
                wchar_t b2 = 0;
                bool u2 = false;
                int tone = -1;
                if (toneInfo(input[i + 1], b2, u2, tone) &&
                    ((b1 == L'o' && (b2 == L'a' || b2 == L'e')) || (b1 == L'u' && b2 == L'y')))
                {
                    wchar_t accented = accentedVowel(b1, u1, tone);
                    if (accented)
                    {
                        out.push_back(accented);
                        out.push_back(plainVowelChar(b2, u2));
                        count++;
                        i += 2;
                        continue;
                    }
                }
            }
        }
        else
        {
            // Kiểu mới → cũ: (ò/ó/ỏ/õ/ọ) + a/e hoặc (ù/ú/ủ/ũ/ụ) + y → dấu xuống nguyên âm thứ hai.
            wchar_t b1 = 0;
            bool u1 = false;
            int tone = -1;
            if (i + 1 < n && afterPairIsBoundary && toneInfo(c, b1, u1, tone) &&
                (b1 == L'o' || (b1 == L'u' && !precededByQ)))
            {
                wchar_t b2 = 0;
                bool u2 = false;
                if (plainVowelInfo(input[i + 1], b2, u2) &&
                    ((b1 == L'o' && (b2 == L'a' || b2 == L'e')) || (b1 == L'u' && b2 == L'y')))
                {
                    wchar_t accented = accentedVowel(b2, u2, tone);
                    if (accented)
                    {
                        out.push_back(plainVowelChar(b1, u1));
                        out.push_back(accented);
                        count++;
                        i += 2;
                        continue;
                    }
                }
            }
        }
        out.push_back(c);
        i++;
    }
    return out;
}

static bool matchKeywordNoCase(const std::wstring& s, size_t pos, const wchar_t* keyword, size_t& endPos)
{
    size_t len = wcslen(keyword);
    if (pos + len > s.size()) return false;
    std::wstring part = s.substr(pos, len);
    if (toLower(part) != keyword) return false;
    endPos = pos + len;
    return true;
}

// V10 — Ngày tháng NĐ 30: "ngày 5 tháng 1 năm 2026" → "ngày 05 tháng 01 năm 2026"
// (chỉ đệm 0 cho ngày/tháng có 1 chữ số; không phân biệt hoa/thường; giữ nguyên khoảng trắng gốc).
std::wstring normalizeDecreeDates(const std::wstring& input, int& count)
{
    count = 0;
    if (input.empty()) return input;
    if (toLower(input).find(L"ngày") == std::wstring::npos) return input;

    auto skipSpaces = [&input](size_t q) {
        size_t n = input.size();
        while (q < n && isSpaceOrTab(input[q])) q++;
        return q;
    };

    std::wstring out;
    out.reserve(input.size() + 8);
    size_t n = input.size();
    size_t i = 0;
    while (i < n)
    {
        wchar_t c = input[i];
        size_t kwEnd = 0;
        if ((c == L'n' || c == L'N') && (i == 0 || !isLetterOrDigit(input[i - 1])) &&
            matchKeywordNoCase(input, i, L"ngày", kwEnd))
        {
            size_t d0 = skipSpaces(kwEnd);
            if (d0 > kwEnd && d0 < n && isAsciiDigit(input[d0]))
            {
                size_t d1 = d0;
                while (d1 < n && isAsciiDigit(input[d1]) && d1 - d0 < 3) d1++;
                int dayDigits = (int)(d1 - d0);
                bool dayTooLong = (d1 < n && isAsciiDigit(input[d1]));
                if (!dayTooLong && dayDigits >= 1 && dayDigits <= 2)
                {
                    size_t t0 = skipSpaces(d1);
                    size_t thangEnd = 0;
                    if (t0 > d1 && matchKeywordNoCase(input, t0, L"tháng", thangEnd))
                    {
                        size_t m0 = skipSpaces(thangEnd);
                        if (m0 > thangEnd && m0 < n && isAsciiDigit(input[m0]))
                        {
                            size_t m1 = m0;
                            while (m1 < n && isAsciiDigit(input[m1]) && m1 - m0 < 3) m1++;
                            int monthDigits = (int)(m1 - m0);
                            bool monthTooLong = (m1 < n && isAsciiDigit(input[m1]));
                            size_t nam0 = skipSpaces(m1);
                            size_t namEnd = 0;
                            if (!monthTooLong && monthDigits >= 1 && monthDigits <= 2 &&
                                nam0 > m1 && matchKeywordNoCase(input, nam0, L"năm", namEnd))
                            {
                                size_t y0 = skipSpaces(namEnd);
                                if (y0 > namEnd && y0 + 4 <= n &&
                                    isAsciiDigit(input[y0]) && isAsciiDigit(input[y0 + 1]) &&
                                    isAsciiDigit(input[y0 + 2]) && isAsciiDigit(input[y0 + 3]) &&
                                    (y0 + 4 >= n || !isLetterOrDigit(input[y0 + 4])))
                                {
                                    int dayVal = 0, monthVal = 0;
                                    for (size_t k = d0; k < d1; k++) dayVal = dayVal * 10 + (int)(input[k] - L'0');
                                    for (size_t k = m0; k < m1; k++) monthVal = monthVal * 10 + (int)(input[k] - L'0');
                                    if (dayVal >= 1 && dayVal <= 31 && monthVal >= 1 && monthVal <= 12)
                                    {
                                        out.append(input, i, d0 - i); // "ngày" + khoảng trắng
                                        if (dayDigits == 1) { out.push_back(L'0'); count++; }
                                        out.append(input, d0, d1 - d0);
                                        out.append(input, d1, m0 - d1); // khoảng trắng + "tháng" + khoảng trắng
                                        if (monthDigits == 1) { out.push_back(L'0'); count++; }
                                        out.append(input, m0, m1 - m0);
                                        out.append(input, m1, y0 + 4 - m1); // khoảng trắng + "năm" + khoảng trắng + năm
                                        i = y0 + 4;
                                        continue;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        out.push_back(c);
        i++;
    }
    return out;
}

static NormalizeResult normalizeTextCore(const std::wstring& input, StandardId standard, const RuleOptions& options)
{
    NormalizeResult result;
    if (input.empty())
    {
        result.text = input;
        return result;
    }

    std::wstring text = input;
    int n = 0;

    if (standard == StandardId::Apa)
    {
        text = normalizeQuotes(text, n);
        result.counts.quote = n;
        text = normalizeNumericRanges(text, n);
        result.counts.pageRange = n;
    }
    else
    {
        text = normalizeDashes(text, n);
        result.counts.dash = n;
        text = normalizeAmpersands(text, n);
        result.counts.ampersand = n;
        // V04 chạy sau V03 để "A, & B" cũng thành "A và B".
        text = normalizeCommaBeforeVa(text, n);
        result.counts.commaBeforeVa = n;
        text = normalizeQuotes(text, n);
        result.counts.quote = n;
    }

    // Quy tắc tùy chọn V06–V10 (mặc định tắt): V07 → V08 → V09 → V10 → V06 (dọn khoảng trắng sau cùng).
    if (options.v07Ellipsis)
    {
        text = normalizeEllipsis(text, n);
        result.counts.ellipsis = n;
    }
    if (options.v08Bullets)
    {
        text = normalizeBulletMarkers(text, n);
        result.counts.bullet = n;
    }
    if (options.v09Tone != ToneStyle::Keep)
    {
        text = normalizeTonePlacement(text, options.v09Tone, n);
        result.counts.tone = n;
    }
    if (options.v10Dates)
    {
        text = normalizeDecreeDates(text, n);
        result.counts.date = n;
    }
    if (options.v06Spaces)
    {
        text = normalizeSpaces(text, n);
        result.counts.spaces = n;
    }
    result.text = text;
    return result;
}

struct ProtectedSpan
{
    size_t start;
    size_t end;
};

// Tìm mọi đoạn khớp với từ điển bảo vệ (không phân biệt hoa/thường), gộp các đoạn chồng nhau.
static std::vector<ProtectedSpan> findProtectedSpans(const std::wstring& input, const std::vector<std::wstring>& terms)
{
    std::vector<ProtectedSpan> spans;
    if (input.empty() || terms.empty()) return spans;
    std::wstring lowerInput = toLower(input);
    for (const std::wstring& raw : terms)
    {
        std::wstring term = trim(raw);
        if (term.empty()) continue;
        std::wstring lowerTerm = toLower(term);
        if (lowerTerm.empty() || lowerTerm.size() != term.size()) continue;
        size_t pos = 0;
        while (pos + lowerTerm.size() <= lowerInput.size())
        {
            size_t found = lowerInput.find(lowerTerm, pos);
            if (found == std::wstring::npos) break;
            ProtectedSpan s;
            s.start = found;
            s.end = found + lowerTerm.size();
            spans.push_back(s);
            pos = found + lowerTerm.size();
        }
    }
    if (spans.empty()) return spans;
    std::sort(spans.begin(), spans.end(), [](const ProtectedSpan& a, const ProtectedSpan& b) {
        return a.start < b.start || (a.start == b.start && a.end > b.end);
    });
    std::vector<ProtectedSpan> merged;
    for (const ProtectedSpan& s : spans)
    {
        if (!merged.empty() && s.start <= merged.back().end)
        {
            if (s.end > merged.back().end) merged.back().end = s.end;
        }
        else merged.push_back(s);
    }
    return merged;
}

NormalizeResult normalizeText(const std::wstring& input, StandardId standard, const std::vector<std::wstring>& protectedTerms,
                              const RuleOptions& options)
{
    if (input.empty() || protectedTerms.empty()) return normalizeTextCore(input, standard, options);
    std::vector<ProtectedSpan> spans = findProtectedSpans(input, protectedTerms);
    if (spans.empty()) return normalizeTextCore(input, standard, options);

    // Mã hoá tạm mỗi đoạn được bảo vệ bằng một ký tự Private Use không có trong văn bản,
    // chạy các quy tắc V01–V05/APA trên phần còn lại rồi khôi phục nguyên văn.
    wchar_t placeholder = 0;
    for (int c = 0xE000; c <= 0xF8FF; c++)
    {
        wchar_t ch = (wchar_t)c;
        if (input.find(ch) == std::wstring::npos) { placeholder = ch; break; }
    }
    if (placeholder == 0) return normalizeTextCore(input, standard, options);

    std::wstring guarded;
    std::vector<std::wstring> kept;
    guarded.reserve(input.size());
    size_t last = 0;
    for (const ProtectedSpan& s : spans)
    {
        guarded.append(input, last, s.start - last);
        guarded.push_back(placeholder);
        kept.push_back(input.substr(s.start, s.end - s.start));
        last = s.end;
    }
    guarded.append(input, last, input.size() - last);

    NormalizeResult result = normalizeTextCore(guarded, standard, options);
    std::wstring restored;
    restored.reserve(result.text.size() + input.size());
    size_t next = 0;
    for (wchar_t ch : result.text)
    {
        if (ch == placeholder && next < kept.size()) restored += kept[next++];
        else restored.push_back(ch);
    }
    result.text = restored;
    return result;
}

NormalizeResult normalizeBlock(const std::wstring& input, StandardId standard, const std::vector<std::wstring>& protectedTerms,
                               const RuleOptions& options)
{
    NormalizeResult total;
    if (input.empty())
    {
        total.text = input;
        return total;
    }

    std::wstring out;
    out.reserve(input.size() + 8);
    int n = (int)input.size();
    int i = 0;
    while (i <= n)
    {
        int lineStart = i;
        while (i < n && input[(size_t)i] != L'\r' && input[(size_t)i] != L'\n') i++;
        std::wstring line = input.substr((size_t)lineStart, (size_t)(i - lineStart));
        NormalizeResult one = normalizeText(line, standard, protectedTerms, options);
        total.counts.add(one.counts);
        out += one.text;

        if (i >= n) break;
        if (input[(size_t)i] == L'\r' && i + 1 < n && input[(size_t)i + 1] == L'\n') i += 2;
        else i += 1;
        out.push_back(L'\n');
        if (i == n) break;
    }

    total.text = out;
    return total;
}

std::vector<std::wstring> parseProtectedTerms(const std::wstring& text)
{
    std::vector<std::wstring> out;
    std::vector<std::wstring> seenLower;
    const size_t maxTerms = 1000;
    const size_t maxLen = 300;
    size_t i = 0;
    if (!text.empty() && text[0] == 0xFEFF) i = 1;
    while (i < text.size() && out.size() < maxTerms)
    {
        size_t start = i;
        while (i < text.size() && text[i] != L'\r' && text[i] != L'\n') i++;
        std::wstring line = trim(text.substr(start, i - start));
        if (i < text.size())
        {
            if (text[i] == L'\r' && i + 1 < text.size() && text[i + 1] == L'\n') i += 2;
            else i += 1;
        }
        if (line.empty() || line[0] == L'#') continue;
        if (line.size() > maxLen) line.resize(maxLen);
        line = trimRight(line);
        if (line.empty()) continue;
        std::wstring lower = toLower(line);
        bool duplicate = false;
        for (const std::wstring& s : seenLower)
        {
            if (s == lower) { duplicate = true; break; }
        }
        if (duplicate) continue;
        seenLower.push_back(lower);
        out.push_back(line);
    }
    return out;
}

std::wstring joinProtectedTerms(const std::vector<std::wstring>& terms)
{
    std::wstring out;
    for (size_t i = 0; i < terms.size(); i++)
    {
        if (i > 0) out += L"\r\n";
        out += terms[i];
    }
    return out;
}

} // namespace gotchu
