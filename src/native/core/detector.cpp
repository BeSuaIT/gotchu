#include "gotchu_core.h"
#include "text_util.h"
#include <functional>
#include <cmath>

namespace gotchu {

std::wstring foldVietnamese(const std::wstring& input)
{
    if (input.empty()) return L"";

    std::wstring decomposed;
    int inLen = (int)input.size();
    int need = FoldStringW(MAP_COMPOSITE, input.c_str(), inLen, nullptr, 0);
    if (need > 0)
    {
        decomposed.resize((size_t)need);
        int got = FoldStringW(MAP_COMPOSITE, input.c_str(), inLen, &decomposed[0], need);
        if (got <= 0) decomposed = input;
        else decomposed.resize((size_t)got);
        while (!decomposed.empty() && decomposed.back() == L'\0') decomposed.pop_back();
    }
    else
    {
        decomposed = input;
    }

    std::wstring out;
    out.reserve(decomposed.size());
    for (size_t i = 0; i < decomposed.size(); i++)
    {
        wchar_t c = decomposed[i];
        if (c == 0x0110 || c == 0x0111) { out.push_back(L'd'); continue; } // Đ / đ
        if (isCombiningMark(c)) continue;
        out.push_back(c);
    }
    return toLower(out);
}

namespace {

struct SignalDef
{
    std::function<int(const std::wstring&)> count;
    double weight;
    std::wstring label;
    bool repeatable;
};

struct SignalScore
{
    double score = 0;
    int hits = 0;
    std::vector<std::wstring> labels;
};

static bool isWordAt(const std::wstring& s, size_t pos, size_t len)
{
    if (pos > 0 && isRegexWordChar(s[pos - 1])) return false;
    if (pos + len < s.size() && isRegexWordChar(s[pos + len])) return false;
    return true;
}

static int countKeyword(const std::wstring& s, const wchar_t* keyword)
{
    std::wstring kw = keyword;
    if (kw.empty()) return 0;
    int count = 0;
    size_t pos = 0;
    while (pos < s.size())
    {
        size_t found = s.find(kw, pos);
        if (found == std::wstring::npos) break;
        if (isWordAt(s, found, kw.size()))
        {
            count++;
            pos = found + kw.size();
        }
        else
        {
            pos = found + 1;
        }
    }
    return count;
}

static int countAnyKeyword(const std::wstring& s, const wchar_t* const* keywords, size_t count)
{
    int total = 0;
    for (size_t i = 0; i < count; i++)
    {
        int c = countKeyword(s, keywords[i]);
        if (c > 0) total += c;
    }
    return total;
}

static std::wstring lineTrimAt(const std::wstring& s, size_t start, size_t end)
{
    return trim(s.substr(start, end - start));
}

template <typename Fn>
static int countLines(const std::wstring& s, Fn predicate)
{
    int count = 0;
    size_t pos = 0;
    while (pos <= s.size())
    {
        size_t nl = s.find(L'\n', pos);
        size_t end = nl == std::wstring::npos ? s.size() : nl;
        if (predicate(lineTrimAt(s, pos, end))) count++;
        if (nl == std::wstring::npos) break;
        pos = nl + 1;
    }
    return count;
}

static bool skipWs(const std::wstring& s, size_t& p)
{
    size_t before = p;
    while (p < s.size() && isWhiteSpace(s[p])) p++;
    return p != before;
}

static int countWordThenColon(const std::wstring& s, const wchar_t* word)
{
    std::wstring w = word;
    int count = 0;
    size_t pos = 0;
    while (pos < s.size())
    {
        size_t found = s.find(w, pos);
        if (found == std::wstring::npos) break;
        if (found == 0 || !isRegexWordChar(s[found - 1]))
        {
            size_t p = found + w.size();
            skipWs(s, p);
            if (p < s.size() && s[p] == L':')
            {
                count++;
                pos = p + 1;
                continue;
            }
        }
        pos = found + 1;
    }
    return count;
}

static bool matchLoosePhrase(const std::wstring& s, size_t pos, const wchar_t* text, size_t& outEnd)
{
    size_t len = wcslen(text);
    if (pos + len > s.size() || s.compare(pos, len, text) != 0) return false;
    outEnd = pos + len;
    return true;
}

// doc lap\s*-\s*tu do\s*-\s*hanh phuc
static int countMotto(const std::wstring& s)
{
    int count = 0;
    size_t pos = 0;
    while (pos < s.size())
    {
        size_t found = s.find(L"doc lap", pos);
        if (found == std::wstring::npos) break;
        size_t p = found;
        size_t e = 0;
        if (matchLoosePhrase(s, p, L"doc lap", e))
        {
            p = e; skipWs(s, p);
            if (p < s.size() && s[p] == L'-')
            {
                p++; skipWs(s, p);
                if (matchLoosePhrase(s, p, L"tu do", e))
                {
                    p = e; skipWs(s, p);
                    if (p < s.size() && s[p] == L'-')
                    {
                        p++; skipWs(s, p);
                        if (matchLoosePhrase(s, p, L"hanh phuc", e))
                        {
                            count++;
                            pos = e;
                            continue;
                        }
                    }
                }
            }
        }
        pos = found + 1;
    }
    return count;
}

// (^|\n)\s*(references|reference list|bibliography)\s*(\n|$)
static int countReferenceHeadings(const std::wstring& s)
{
    return countLines(s, [](const std::wstring& line) {
        return line == L"references" || line == L"reference list" || line == L"bibliography";
    });
}

// \bdoi\s*:|\bhttps?://(dx\.)?doi\.org/
static int countDoi(const std::wstring& s)
{
    int count = 0;
    size_t i = 0;
    while (i < s.size())
    {
        bool matched = false;
        size_t end = 0;
        if (s.compare(i, 3, L"doi") == 0 && (i == 0 || !isRegexWordChar(s[i - 1])))
        {
            size_t p = i + 3;
            skipWs(s, p);
            if (p < s.size() && s[p] == L':') { end = p + 1; matched = true; }
        }
        if (!matched && s.compare(i, 4, L"http") == 0 && (i == 0 || !isRegexWordChar(s[i - 1])))
        {
            size_t p = i + 4;
            if (p < s.size() && s[p] == L's') p++;
            if (s.compare(p, 3, L"://") == 0)
            {
                p += 3;
                if (s.compare(p, 3, L"dx.") == 0) p += 3;
                if (s.compare(p, 8, L"doi.org/") == 0) { end = p + 8; matched = true; }
            }
        }
        if (matched) { count++; i = end; }
        else i++;
    }
    return count;
}

// \bet al\.?
static int countEtAl(const std::wstring& s)
{
    int count = 0;
    size_t i = 0;
    while (i < s.size())
    {
        size_t found = s.find(L"et al", i);
        if (found == std::wstring::npos) break;
        if (found == 0 || !isRegexWordChar(s[found - 1]))
        {
            size_t end = found + 5;
            if (end < s.size() && s[end] == L'.') end++;
            count++;
            i = end;
        }
        else
        {
            i = found + 1;
        }
    }
    return count;
}

static bool matchOptionalCitationTail(const std::wstring& s, size_t start, size_t limit, size_t& outEnd)
{
    // (19|20)\d{2}[a-z]?\s*(,\s*(tr\.|p\.|pp\.)\s*[\d–-]+)?\s*\)
    size_t p = start;
    if (p + 4 > limit) return false;
    if (!((s[p] == L'1' && s[p + 1] == L'9') || (s[p] == L'2' && s[p + 1] == L'0'))) return false;
    if (!isAsciiDigit(s[p + 2]) || !isAsciiDigit(s[p + 3])) return false;
    p += 4;
    if (p < limit && s[p] >= L'a' && s[p] <= L'z') p++;

    // Thử nhánh có nhóm (,\s*(tr.|p.|pp.)\s*[\d–-]+) rồi \s*\).
    for (int branch = 0; branch < 2; branch++)
    {
        size_t q = p;
        bool ok = true;
        if (branch == 1)
        {
            // cần ',' rồi \s* rồi (tr.|p.|pp.)
            while (q < limit && isWhiteSpace(s[q])) q++;
            if (q >= limit || s[q] != L',') ok = false;
            else
            {
                q++;
                while (q < limit && isWhiteSpace(s[q])) q++;
                if (q + 3 <= limit && s.compare(q, 3, L"pp.") == 0) q += 3;
                else if (q + 2 <= limit && s.compare(q, 2, L"tr.") == 0) q += 2;
                else if (q + 2 <= limit && s.compare(q, 2, L"p.") == 0) q += 2;
                else ok = false;
                if (ok)
                {
                    while (q < limit && isWhiteSpace(s[q])) q++;
                    size_t digitsStart = q;
                    while (q < limit && (isDigit(s[q]) || s[q] == 0x2013 || s[q] == L'-')) q++;
                    if (q == digitsStart) ok = false;
                }
            }
        }
        if (!ok) continue;
        while (q < limit && isWhiteSpace(s[q])) q++;
        if (q < limit && s[q] == L')')
        {
            outEnd = q + 1;
            return true;
        }
    }
    return false;
}

// \(\s*[^()\n]{1,80},\s*(19|20)\d{2}[a-z]?\s*(,\s*(tr\.|p\.|pp\.)\s*[\d–-]+)?\s*\)
static int countCitations(const std::wstring& s)
{
    int count = 0;
    size_t i = 0;
    size_t n = s.size();
    while (i < n)
    {
        if (s[i] != L'(') { i++; continue; }
        bool matched = false;
        // Tìm dấu ',' sau 1..80 ký tự không phải ( ) \n, rồi thử cú pháp năm.
        // Regex greedy: thử dấu phẩy xa nhất trước.
        std::vector<size_t> commas;
        for (size_t p = i + 1; p < n && p <= i + 81; p++)
        {
            wchar_t c = s[p];
            if (c == L'(' || c == L')' || c == L'\n') break;
            if (p > i + 1 && c == L',') commas.push_back(p);
        }
        for (size_t ci = commas.size(); ci > 0; ci--)
        {
            size_t commaPos = commas[ci - 1];
            size_t p = commaPos + 1;
            skipWs(s, p);
            size_t end = 0;
            if (matchOptionalCitationTail(s, p, n, end) && (p - commaPos) <= 200)
            {
                count++;
                i = end;
                matched = true;
                break;
            }
        }
        if (!matched) i++;
    }
    return count;
}

// (^|\n)\s*pp\.\s*\d+
static int countPpLine(const std::wstring& s)
{
    return countLines(s, [](const std::wstring& line) {
        if (line.size() < 4 || line.compare(0, 3, L"pp.") != 0) return false;
        size_t p = 3;
        skipWs(line, p);
        return p < line.size() && isDigit(line[p]);
    });
}

static int countLineStartsSoColon(const std::wstring& s)
{
    return countLines(s, [](const std::wstring& line) {
        if (line.size() < 3 || line.compare(0, 2, L"so") != 0) return false;
        size_t p = 2;
        skipWs(line, p);
        return p < line.size() && line[p] == L':';
    });
}

static int countPlain(const std::wstring& s, const std::wstring& needle)
{
    int count = 0;
    size_t pos = 0;
    while (true)
    {
        size_t found = s.find(needle, pos);
        if (found == std::wstring::npos) break;
        count++;
        pos = found + needle.size();
    }
    return count;
}

static SignalScore scoreSignals(const std::wstring& folded, const std::vector<SignalDef>& signals)
{
    SignalScore result;
    for (size_t i = 0; i < signals.size(); i++)
    {
        const SignalDef& signal = signals[i];
        int matches = signal.count(folded);
        if (matches == 0) continue;
        result.hits++;
        int repeat = signal.repeatable ? std::min(matches, 3) : 1;
        result.score += signal.weight * repeat;
        result.labels.push_back(signal.label);
    }
    return result;
}

static double round2(double v) { return std::floor(v * 100.0 + 0.5) / 100.0; }

} // namespace

DetectionResult detect(const std::wstring& rawText)
{
    std::wstring sample = rawText;
    if (sample.size() > 60000) sample.resize(60000);
    std::wstring folded = foldVietnamese(sample);
    for (size_t i = 0; i < folded.size(); i++)
    {
        if (folded[i] == 0x2013 || folded[i] == 0x2014 || folded[i] == 0x2212) folded[i] = L'-';
    }

    static const wchar_t* const adminTypes[] = {
        L"quyet dinh", L"to trinh", L"cong van", L"bao cao", L"ke hoach", L"thong bao",
        L"bien ban", L"giay moi", L"du an", L"thuyet minh", L"de an", L"phuong an",
        L"chuong trinh", L"quy che", L"quy dinh", L"chi thi", L"nghi quyet"
    };
    static const wchar_t* const adminPhrases[] = {
        L"uy ban nhan dan", L"hoi dong nhan dan", L"bo truong", L"thu tuong",
        L"co quan", L"don vi", L"can cu"
    };
    static const wchar_t* const academicWords[] = {
        L"luan van", L"luan an", L"khoa luan", L"bai bao", L"nghien cuu",
        L"tap chi", L"hoc thuat", L"phuong phap nghien cuu", L"apa"
    };

    std::vector<SignalDef> adminSignals = {
        { [](const std::wstring& s) { return countPlain(s, L"cong hoa xa hoi chu nghia viet nam"); }, 6, L"Quốc hiệu Việt Nam", false },
        { [](const std::wstring& s) { return countMotto(s); }, 5, L"Tiêu ngữ \"Độc lập - Tự do - Hạnh phúc\"", false },
        { [](const std::wstring& s) { return countLineStartsSoColon(s); }, 2, L"dòng \"Số:\"", false },
        { [](const std::wstring& s) { return countWordThenColon(s, L"kinh gui"); }, 2, L"\"Kính gửi:\"", false },
        { [](const std::wstring& s) { return countWordThenColon(s, L"noi nhan"); }, 2, L"\"Nơi nhận:\"", false },
        { [](const std::wstring& s) { return countAnyKeyword(s, adminTypes, _countof(adminTypes)); }, 1.5, L"tên loại văn bản hành chính", false },
        { [](const std::wstring& s) { return countAnyKeyword(s, adminPhrases, _countof(adminPhrases)); }, 0.75, L"cụm từ hành chính", false }
    };

    std::vector<SignalDef> academicSignals = {
        { [](const std::wstring& s) { return countKeyword(s, L"tai lieu tham khao"); }, 5, L"mục \"Tài liệu tham khảo\"", false },
        { [](const std::wstring& s) { return countReferenceHeadings(s); }, 4, L"mục \"References\"", false },
        { [](const std::wstring& s) { return countDoi(s); }, 2, L"DOI", false },
        { [](const std::wstring& s) { return countEtAl(s); }, 1.5, L"\"et al.\"", false },
        { [](const std::wstring& s) { return countCitations(s); }, 2, L"trích dẫn (Tác giả, năm)", true },
        { [](const std::wstring& s) { return countAnyKeyword(s, academicWords, _countof(academicWords)); }, 0.75, L"từ khóa học thuật", false },
        { [](const std::wstring& s) { return countPpLine(s); }, 1, L"\"pp.\" + số trang", false }
    };

    SignalScore admin = scoreSignals(folded, adminSignals);
    SignalScore academic = scoreSignals(folded, academicSignals);

    StandardId standard = StandardId::General;
    if (admin.score >= 5.5 && admin.score >= academic.score)
        standard = StandardId::Admin;
    else if (academic.score >= 5 && academic.score > admin.score)
        standard = StandardId::Apa;
    else if (admin.score >= 4 && admin.hits >= 2 && academic.score < 5)
        standard = StandardId::Admin;

    double winningScore = standard == StandardId::Admin ? admin.score : (standard == StandardId::Apa ? academic.score : 0);
    std::wstring confidence = standard == StandardId::General ? L"low" : (winningScore >= 8 ? L"high" : L"medium");

    DetectionResult result;
    result.standard = standard;
    result.confidence = confidence;
    result.adminScore = round2(admin.score);
    result.academicScore = round2(academic.score);
    result.adminReasons = admin.labels;
    result.academicReasons = academic.labels;
    return result;
}

std::vector<std::wstring> reasonsFor(const DetectionResult& detection)
{
    if (detection.standard == StandardId::Admin) return detection.adminReasons;
    if (detection.standard == StandardId::Apa) return detection.academicReasons;
    return std::vector<std::wstring>();
}

} // namespace gotchu
