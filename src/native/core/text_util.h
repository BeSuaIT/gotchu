#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdarg>

namespace gotchu {

inline bool isAsciiDigit(wchar_t c) { return c >= L'0' && c <= L'9'; }
inline bool isAsciiLetter(wchar_t c) { return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z'); }
inline bool isAsciiAlnum(wchar_t c) { return isAsciiDigit(c) || isAsciiLetter(c); }

// Vùng dấu kết hợp (Unicode category Mn) thường gặp — đủ cho tiếng Việt và chữ Latin.
inline bool isCombiningMark(wchar_t c)
{
    return (c >= 0x0300 && c <= 0x036F) || (c >= 0x1AB0 && c <= 0x1AFF) ||
           (c >= 0x1DC0 && c <= 0x1DFF) || (c >= 0x20D0 && c <= 0x20FF) ||
           (c >= 0xFE20 && c <= 0xFE2F);
}

// Tương đương char.IsLetter (đủ dùng cho văn bản Latin / tiếng Việt và fallback Win32).
inline bool isLetter(wchar_t c)
{
    if (c < 128) return isAsciiLetter(c);
    if (c >= 0x00C0 && c <= 0x024F) return c != 0x00D7 && c != 0x00F7;
    if (c >= 0x1E00 && c <= 0x1EFF) return true;
    if (c >= 0x0370 && c <= 0x052F) return true;
    if (c >= 0x3041 && c <= 0x30FF) return true;
    if (c >= 0x4E00 && c <= 0x9FFF) return true;
    WORD t = 0;
    if (GetStringTypeW(CT_CTYPE1, &c, 1, &t)) return (t & C1_ALPHA) != 0;
    return false;
}

// Tương đương char.IsDigit / \p{N} (chữ số thập phân).
inline bool isDigit(wchar_t c)
{
    if (c < 128) return isAsciiDigit(c);
    WORD t = 0;
    if (GetStringTypeW(CT_CTYPE1, &c, 1, &t)) return (t & C1_DIGIT) != 0;
    return false;
}

inline bool isLetterOrDigit(wchar_t c) { return isLetter(c) || isDigit(c); }

// Tương đương char.IsLetterOrDigit(c) || CharUnicodeInfo.GetUnicodeCategory(c) == NonSpacingMark.
inline bool isWordChar(wchar_t c) { return isLetterOrDigit(c) || isCombiningMark(c); }

// Ký tự "từ" cho biên \b của regex (xấp xỉ \w: chữ, số, dấu kết hợp, gạch dưới).
inline bool isRegexWordChar(wchar_t c) { return isLetterOrDigit(c) || isCombiningMark(c) || c == L'_'; }

// Tương đương char.IsWhiteSpace.
inline bool isWhiteSpace(wchar_t c)
{
    if (c == 0) return false;
    if (c == L' ' || (c >= 0x09 && c <= 0x0D)) return true;
    return c == 0x0085 || c == 0x00A0 || c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 ||
           c == 0x202F || c == 0x205F || c == 0x3000;
}

inline std::wstring mapCase(const std::wstring& s, DWORD flags)
{
    if (s.empty()) return L"";
    int need = LCMapStringW(LOCALE_INVARIANT, flags, s.c_str(), (int)s.size(), nullptr, 0);
    if (need <= 0) return s;
    std::wstring out((size_t)need, L'\0');
    int got = LCMapStringW(LOCALE_INVARIANT, flags, s.c_str(), (int)s.size(), &out[0], need);
    if (got <= 0) return s;
    out.resize((size_t)got);
    while (!out.empty() && out.back() == L'\0') out.pop_back();
    return out;
}

inline std::wstring toLower(const std::wstring& s) { return mapCase(s, LCMAP_LOWERCASE); }
inline std::wstring toUpper(const std::wstring& s) { return mapCase(s, LCMAP_UPPERCASE); }

inline std::wstring trimLeft(const std::wstring& s)
{
    size_t i = 0;
    while (i < s.size() && isWhiteSpace(s[i])) i++;
    return s.substr(i);
}

inline std::wstring trimRight(const std::wstring& s)
{
    size_t n = s.size();
    while (n > 0 && isWhiteSpace(s[n - 1])) n--;
    return s.substr(0, n);
}

inline std::wstring trim(const std::wstring& s) { return trimRight(trimLeft(s)); }

inline bool startsWith(const std::wstring& s, const wchar_t* prefix)
{
    size_t n = wcslen(prefix);
    return s.size() >= n && s.compare(0, n, prefix) == 0;
}

inline bool endsWith(const std::wstring& s, const wchar_t* suffix)
{
    size_t n = wcslen(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

inline bool containsChar(const wchar_t* chars, wchar_t c)
{
    return c != 0 && wcschr(chars, c) != nullptr;
}

inline std::wstring replaceAll(std::wstring s, wchar_t from, wchar_t to)
{
    for (size_t i = 0; i < s.size(); i++) if (s[i] == from) s[i] = to;
    return s;
}

// Tương đương string.Format đơn giản với các placeholder {0}, {1}…
inline std::wstring formatString(const std::wstring& pattern, const std::vector<std::wstring>& args)
{
    std::wstring out;
    out.reserve(pattern.size() + 32);
    for (size_t i = 0; i < pattern.size(); i++)
    {
        wchar_t c = pattern[i];
        if (c == L'{' && i + 1 < pattern.size() && isAsciiDigit(pattern[i + 1]))
        {
            size_t j = i + 1;
            int index = 0;
            while (j < pattern.size() && isAsciiDigit(pattern[j]))
            {
                index = index * 10 + (pattern[j] - L'0');
                j++;
            }
            if (j < pattern.size() && pattern[j] == L'}' && index >= 0 && (size_t)index < args.size())
            {
                out += args[(size_t)index];
                i = j;
                continue;
            }
        }
        out.push_back(c);
    }
    return out;
}

inline std::wstring intToWString(int value)
{
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", value);
    return buf;
}

} // namespace gotchu
