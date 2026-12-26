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

NormalizeResult normalizeText(const std::wstring& input, StandardId standard)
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
        result.text = text;
        return result;
    }

    text = normalizeDashes(text, n);
    result.counts.dash = n;
    text = normalizeAmpersands(text, n);
    result.counts.ampersand = n;
    // V04 chạy sau V03 để "A, & B" cũng thành "A và B".
    text = normalizeCommaBeforeVa(text, n);
    result.counts.commaBeforeVa = n;
    text = normalizeQuotes(text, n);
    result.counts.quote = n;
    result.text = text;
    return result;
}

NormalizeResult normalizeBlock(const std::wstring& input, StandardId standard)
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
        NormalizeResult one = normalizeText(line, standard);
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

} // namespace gotchu
