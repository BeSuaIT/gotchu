#include "money_text.h"
#include "text_util.h"
#include <vector>

namespace gotchu {

namespace {

const wchar_t* const kDigitWords[] = {
    L"không", L"một", L"hai", L"ba", L"bốn", L"năm", L"sáu", L"bảy", L"tám", L"chín"
};

std::wstring scaleName(int groupIndex, const MoneyReadOptions& options)
{
    const wchar_t* thousand = options.nganAsNgan ? L"ngàn" : L"nghìn";
    switch (groupIndex)
    {
    case 0: return L"";
    case 1: return thousand;
    case 2: return L"triệu";
    case 3: return L"tỷ";
    case 4: return std::wstring(thousand) + L" tỷ";
    case 5: return L"triệu tỷ";
    case 6: return L"tỷ tỷ";
    default: return L"";
    }
}

std::wstring readGroup(int value, bool isLeading, const MoneyReadOptions& options)
{
    if (value <= 0) return L"";
    int hundreds = value / 100;
    int tens = (value % 100) / 10;
    int units = value % 10;
    std::vector<std::wstring> words;
    if (hundreds > 0)
    {
        words.push_back(kDigitWords[hundreds]);
        words.push_back(L"trăm");
    }
    else if (!isLeading)
    {
        words.push_back(L"không");
        words.push_back(L"trăm");
    }

    if (tens == 0)
    {
        if (units > 0)
        {
            if (!isLeading || hundreds > 0) words.push_back(options.leAsLe ? L"lẻ" : L"linh");
            words.push_back(kDigitWords[units]);
        }
    }
    else if (tens == 1)
    {
        words.push_back(L"mười");
        if (units > 0)
        {
            if (units == 5) words.push_back(L"lăm");
            else words.push_back(kDigitWords[units]);
        }
    }
    else
    {
        words.push_back(kDigitWords[tens]);
        words.push_back(L"mươi");
        if (units > 0)
        {
            if (units == 1) words.push_back(L"mốt");
            else if (units == 4) words.push_back(options.fourAsTu ? L"tư" : L"bốn");
            else if (units == 5) words.push_back(L"lăm");
            else words.push_back(kDigitWords[units]);
        }
    }

    std::wstring out;
    for (size_t i = 0; i < words.size(); i++)
    {
        if (i) out.push_back(L' ');
        out += words[i];
    }
    return out;
}

std::wstring readInteger(const std::wstring& digits, const MoneyReadOptions& options)
{
    // digits: chỉ gồm chữ số, không rỗng, đã bỏ số 0 thừa ở đầu (trừ "0")
    if (digits == L"0") return L"không";
    std::vector<int> groups;
    for (int end = (int)digits.size(); end > 0; end -= 3)
    {
        int start = end - 3;
        if (start < 0) start = 0;
        int value = 0;
        for (int i = start; i < end; i++) value = value * 10 + (digits[(size_t)i] - L'0');
        groups.push_back(value);
    }
    int highest = (int)groups.size() - 1;
    while (highest > 0 && groups[(size_t)highest] == 0) highest--;
    std::wstring out;
    for (int g = highest; g >= 0; g--)
    {
        int value = groups[(size_t)g];
        if (value == 0) continue;
        bool leading = (g == highest);
        std::wstring part = readGroup(value, leading, options);
        if (part.empty()) continue;
        if (!out.empty()) out.push_back(L' ');
        out += part;
        std::wstring scale = scaleName(g, options);
        if (!scale.empty())
        {
            out.push_back(L' ');
            out += scale;
        }
    }
    return out.empty() ? L"không" : out;
}

bool allZero(const std::wstring& s)
{
    for (wchar_t c : s) if (c != L'0') return false;
    return true;
}

} // namespace

bool tryReadMoneyVietnamese(const std::wstring& raw, const MoneyReadOptions& options, std::wstring& out)
{
    out.clear();
    std::wstring cleaned;
    bool negative = false;
    bool seenNonSpace = false;
    for (wchar_t c : raw)
    {
        if (!seenNonSpace && (c == L'-' || c == 0x2212))
        {
            negative = true;
            seenNonSpace = true;
            continue;
        }
        if (c >= L'0' && c <= L'9') { cleaned.push_back(c); seenNonSpace = true; }
        else if (c == L'.' || c == L',') { cleaned.push_back(c); seenNonSpace = true; }
        else if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == 0x00A0) { /* bỏ qua */ }
        else if (!seenNonSpace) { /* ký tự tiền tệ đứng trước, ví dụ "đ", "$" */ }
        // bỏ qua ký hiệu tiền tệ / chữ khác
    }
    if (cleaned.empty()) return false;

    // Xác định dấu phân cách thập phân (nếu có) theo vị trí dấu cuối cùng.
    size_t lastDot = cleaned.rfind(L'.');
    size_t lastComma = cleaned.rfind(L',');
    size_t lastSep = std::wstring::npos;
    if (lastDot != std::wstring::npos || lastComma != std::wstring::npos)
    {
        if (lastDot == std::wstring::npos) lastSep = lastComma;
        else if (lastComma == std::wstring::npos) lastSep = lastDot;
        else lastSep = lastDot > lastComma ? lastDot : lastComma;
    }

    size_t decimalPos = std::wstring::npos;
    if (lastSep != std::wstring::npos)
    {
        wchar_t sep = cleaned[lastSep];
        size_t digitsAfter = cleaned.size() - lastSep - 1;
        bool suffixDigits = digitsAfter > 0;
        for (size_t i = lastSep + 1; i < cleaned.size(); i++)
            if (cleaned[i] < L'0' || cleaned[i] > L'9') { suffixDigits = false; break; }
        bool otherSepBefore = false;
        wchar_t other = sep == L'.' ? L',' : L'.';
        for (size_t i = 0; i < lastSep; i++)
            if (cleaned[i] == other) { otherSepBefore = true; break; }
        bool sameSepBefore = false;
        for (size_t i = 0; i < lastSep; i++)
            if (cleaned[i] == sep) { sameSepBefore = true; break; }
        if (suffixDigits && digitsAfter >= 1 && digitsAfter <= 2)
        {
            // "1.234" (một dấu, 3 chữ số sau) coi là nghìn; "1,5" / "1.50" / "1.234,56" là thập phân.
            if (digitsAfter <= 2)
            {
                if (!sameSepBefore || otherSepBefore) decimalPos = lastSep;
                else decimalPos = lastSep; // "1.234.56" -> nghìn + thập phân
            }
        }
    }

    std::wstring intRaw, fracRaw;
    if (decimalPos != std::wstring::npos)
    {
        intRaw = cleaned.substr(0, decimalPos);
        fracRaw = cleaned.substr(decimalPos + 1);
    }
    else
    {
        intRaw = cleaned;
    }
    std::wstring intDigits;
    for (wchar_t c : intRaw) if (c >= L'0' && c <= L'9') intDigits.push_back(c);
    std::wstring fracDigits;
    for (wchar_t c : fracRaw) if (c >= L'0' && c <= L'9') fracDigits.push_back(c);
    if (intDigits.empty() && fracDigits.empty()) return false;
    if (intDigits.empty()) intDigits = L"0";
    // Bỏ số 0 thừa ở đầu phần nguyên.
    size_t firstNonZero = intDigits.find_first_not_of(L'0');
    if (firstNonZero == std::wstring::npos) intDigits = L"0";
    else if (firstNonZero > 0) intDigits.erase(0, firstNonZero);
    if (intDigits.size() > 18) return false;
    // Bỏ số 0 thừa ở cuối phần thập phân.
    while (!fracDigits.empty() && fracDigits.back() == L'0') fracDigits.pop_back();
    if (fracDigits.size() > 9) fracDigits.resize(9);

    bool negativeEffective = negative && !(intDigits == L"0" && fracDigits.empty());
    std::wstring text = readInteger(intDigits, options);
    if (!fracDigits.empty())
    {
        text += L" phẩy";
        for (wchar_t c : fracDigits)
        {
            text.push_back(L' ');
            text += kDigitWords[c - L'0'];
        }
    }
    if (negativeEffective) text = L"âm " + text;
    text += L" đồng";
    out = text;
    return true;
}

std::wstring readMoneyVietnamese(const std::wstring& raw, const MoneyReadOptions& options)
{
    std::wstring out;
    if (!tryReadMoneyVietnamese(raw, options, out)) return L"";
    return out;
}

} // namespace gotchu
