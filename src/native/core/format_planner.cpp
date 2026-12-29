#include "gotchu_core.h"
#include "text_util.h"
#include <set>

namespace gotchu {

std::wstring cleanText(const std::wstring& text)
{
    size_t n = text.size();
    while (n > 0 && (text[n - 1] == L'\r' || text[n - 1] == L'\n' || text[n - 1] == 0x0007)) n--;
    return text.substr(0, n);
}

static std::wstring collapseAndTrim(const std::wstring& s)
{
    std::wstring out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++)
    {
        wchar_t c = s[i];
        if (isWhiteSpace(c))
        {
            if (!out.empty() && out.back() != L' ') out.push_back(L' ');
        }
        else out.push_back(c);
    }
    return trimRight(out);
}

std::wstring matchKey(const std::wstring& text)
{
    std::wstring folded = foldVietnamese(cleanText(text));
    for (size_t i = 0; i < folded.size(); i++)
    {
        if (folded[i] == 0x2013 || folded[i] == 0x2014 || folded[i] == 0x2212) folded[i] = L'-';
    }
    folded = collapseAndTrim(folded);
    // TrailingColonRegex: \s*:$ (sau khi đã trim chỉ còn dấu ':' ở cuối)
    if (!folded.empty() && folded.back() == L':')
    {
        folded.pop_back();
        folded = trimRight(folded);
    }
    return folded;
}

static bool isAllUppercase(const std::wstring& text)
{
    std::wstring trimmed = trim(text);
    std::wstring letters;
    for (size_t i = 0; i < trimmed.size(); i++)
        if (isLetter(trimmed[i])) letters.push_back(trimmed[i]);
    if (letters.empty()) return false;
    return letters == toUpper(letters);
}

static void bump(std::map<std::wstring, int>& counts, const wchar_t* key)
{
    counts[key] = counts[key] + 1;
}

namespace {

struct Styles
{
    ParagraphStylePtr adminBody, adminCentered, quocHieu, tieuNgu, ngayThang, soKyHieu, trichYeuVV;
    ParagraphStylePtr tenLoai, trichYeu, kinhGui, kinhGuiItem, noiNhan, noiNhanItem, noiNhanEmpty;
    ParagraphStylePtr quyenHan, phuLuc, phuLucTieuDe, phuLucGhiChu;
    ParagraphStylePtr apaBody, apaHeadingKeep, apaRefHeading, apaRefEntry;

    Styles()
    {
        const float cm = PageLayoutSpec::cm;
        const float adminBodyIndent = 1.0f * cm;
        const float apaIndent = 1.27f * cm;

        adminBody = std::make_shared<ParagraphStyle>();
        adminBody->kind = L"body";
        adminBody->hasAlign = true; adminBody->align = PlanAlign::Justify;
        adminBody->hasFirstLineIndent = true; adminBody->firstLineIndent = adminBodyIndent;
        adminBody->hasLeftIndent = true; adminBody->leftIndent = 0;
        adminBody->hasRightIndent = true; adminBody->rightIndent = 0;
        adminBody->hasLineSpacingRule = true; adminBody->lineSpacingRule = 1;
        adminBody->hasSpaceBefore = true; adminBody->spaceBefore = 0;
        adminBody->hasSpaceAfter = true; adminBody->spaceAfter = 6;

        adminCentered = std::make_shared<ParagraphStyle>();
        adminCentered->kind = L"centered";
        adminCentered->hasFirstLineIndent = true; adminCentered->firstLineIndent = 0;
        adminCentered->hasLineSpacingRule = true; adminCentered->lineSpacingRule = 0;
        adminCentered->hasSpaceBefore = true; adminCentered->spaceBefore = 0;
        adminCentered->hasSpaceAfter = true; adminCentered->spaceAfter = 6;

        auto fontStyle = [](const wchar_t* kind, PlanAlign align, float spaceAfter, float spaceBefore,
                            bool hasSize, float size, bool bold, bool italic) {
            auto s = std::make_shared<ParagraphStyle>();
            s->kind = kind;
            s->hasAlign = true; s->align = align;
            s->hasFirstLineIndent = true; s->firstLineIndent = 0;
            s->hasLeftIndent = true; s->leftIndent = 0;
            s->hasRightIndent = true; s->rightIndent = 0;
            s->hasLineSpacingRule = true; s->lineSpacingRule = 0;
            s->hasSpaceBefore = true; s->spaceBefore = spaceBefore;
            s->hasSpaceAfter = true; s->spaceAfter = spaceAfter;
            s->hasFont = true;
            s->font.hasSize = hasSize; s->font.size = size;
            s->font.hasBold = true; s->font.bold = bold;
            s->font.hasItalic = true; s->font.italic = italic;
            return s;
        };

        quocHieu = fontStyle(L"quoc-hieu", PlanAlign::Center, 0, 0, true, 13, true, false);

        auto inner = [](const wchar_t* kind, PlanAlign align, int lineRule, float before, float after,
                        bool hasSize, float size, bool bold, bool italic, bool withFont) {
            auto s = std::make_shared<ParagraphStyle>();
            s->kind = kind;
            s->hasAlign = true; s->align = align;
            s->hasFirstLineIndent = true; s->firstLineIndent = 0;
            s->hasLeftIndent = true; s->leftIndent = 0;
            s->hasRightIndent = true; s->rightIndent = 0;
            s->hasLineSpacingRule = true; s->lineSpacingRule = lineRule;
            s->hasSpaceBefore = true; s->spaceBefore = before;
            s->hasSpaceAfter = true; s->spaceAfter = after;
            if (withFont)
            {
                s->hasFont = true;
                s->font.hasSize = hasSize; s->font.size = size;
                s->font.hasBold = true; s->font.bold = bold;
                s->font.hasItalic = true; s->font.italic = italic;
            }
            return s;
        };

        tieuNgu = inner(L"tieu-ngu", PlanAlign::Center, 0, 0, 6, true, 14, true, false, true);
        ngayThang = inner(L"ngay-thang", PlanAlign::Center, 0, 0, 0, true, 14, false, true, true);
        soKyHieu = inner(L"so-ky-hieu", PlanAlign::Center, 0, 0, 0, true, 13, false, false, true);
        trichYeuVV = inner(L"v-v", PlanAlign::Center, 0, 0, 6, true, 13, false, false, true);
        tenLoai = inner(L"ten-loai", PlanAlign::Center, 0, 6, 0, true, 14, true, false, true);
        trichYeu = inner(L"trich-yeu", PlanAlign::Center, 0, 0, 6, true, 14, true, false, true);
        kinhGui = inner(L"kinh-gui", PlanAlign::Left, 1, 0, 6, true, 14, false, false, true);
        kinhGuiItem = inner(L"kinh-gui-item", PlanAlign::Left, 1, 0, 6, true, 14, false, false, true);
        noiNhan = inner(L"noi-nhan", PlanAlign::Left, 0, 0, 0, true, 12, true, true, true);
        noiNhanItem = inner(L"noi-nhan-item", PlanAlign::Left, 0, 0, 0, true, 11, false, false, true);
        quyenHan = inner(L"quyen-han", PlanAlign::Center, 0, 6, 0, true, 14, true, false, true);
        phuLuc = inner(L"phu-luc", PlanAlign::Center, 0, 6, 0, true, 14, true, false, true);
        phuLucTieuDe = inner(L"phu-luc-tieu-de", PlanAlign::Center, 0, 0, 0, true, 14, true, false, true);
        phuLucGhiChu = inner(L"phu-luc-ghi-chu", PlanAlign::Center, 0, 0, 6, true, 14, false, true, true);

        noiNhanEmpty = std::make_shared<ParagraphStyle>();
        noiNhanEmpty->kind = L"noi-nhan-item";
        noiNhanEmpty->hasAlign = true; noiNhanEmpty->align = PlanAlign::Left;
        noiNhanEmpty->hasFirstLineIndent = true; noiNhanEmpty->firstLineIndent = 0;
        noiNhanEmpty->hasLineSpacingRule = true; noiNhanEmpty->lineSpacingRule = 0;
        noiNhanEmpty->hasSpaceBefore = true; noiNhanEmpty->spaceBefore = 0;
        noiNhanEmpty->hasSpaceAfter = true; noiNhanEmpty->spaceAfter = 0;

        apaBody = std::make_shared<ParagraphStyle>();
        apaBody->kind = L"apa-body";
        apaBody->hasAlign = true; apaBody->align = PlanAlign::Left;
        apaBody->hasFirstLineIndent = true; apaBody->firstLineIndent = apaIndent;
        apaBody->hasLeftIndent = true; apaBody->leftIndent = 0;
        apaBody->hasRightIndent = true; apaBody->rightIndent = 0;
        apaBody->hasLineSpacingRule = true; apaBody->lineSpacingRule = 2;
        apaBody->hasSpaceBefore = true; apaBody->spaceBefore = 0;
        apaBody->hasSpaceAfter = true; apaBody->spaceAfter = 0;

        apaHeadingKeep = std::make_shared<ParagraphStyle>();
        apaHeadingKeep->kind = L"apa-heading";
        apaHeadingKeep->hasLineSpacingRule = true; apaHeadingKeep->lineSpacingRule = 2;
        apaHeadingKeep->hasSpaceBefore = true; apaHeadingKeep->spaceBefore = 0;
        apaHeadingKeep->hasSpaceAfter = true; apaHeadingKeep->spaceAfter = 0;

        apaRefHeading = std::make_shared<ParagraphStyle>();
        apaRefHeading->kind = L"apa-ref-heading";
        apaRefHeading->hasAlign = true; apaRefHeading->align = PlanAlign::Center;
        apaRefHeading->hasFirstLineIndent = true; apaRefHeading->firstLineIndent = 0;
        apaRefHeading->hasLeftIndent = true; apaRefHeading->leftIndent = 0;
        apaRefHeading->hasRightIndent = true; apaRefHeading->rightIndent = 0;
        apaRefHeading->hasLineSpacingRule = true; apaRefHeading->lineSpacingRule = 2;
        apaRefHeading->hasSpaceBefore = true; apaRefHeading->spaceBefore = 0;
        apaRefHeading->hasSpaceAfter = true; apaRefHeading->spaceAfter = 0;
        apaRefHeading->hasFont = true;
        apaRefHeading->font.hasSize = false;
        apaRefHeading->font.hasBold = true; apaRefHeading->font.bold = true;
        apaRefHeading->font.hasItalic = true; apaRefHeading->font.italic = false;

        apaRefEntry = std::make_shared<ParagraphStyle>();
        apaRefEntry->kind = L"apa-ref-entry";
        apaRefEntry->hasAlign = true; apaRefEntry->align = PlanAlign::Left;
        apaRefEntry->hasFirstLineIndent = true; apaRefEntry->firstLineIndent = -apaIndent;
        apaRefEntry->hasLeftIndent = true; apaRefEntry->leftIndent = apaIndent;
        apaRefEntry->hasRightIndent = true; apaRefEntry->rightIndent = 0;
        apaRefEntry->hasLineSpacingRule = true; apaRefEntry->lineSpacingRule = 2;
        apaRefEntry->hasSpaceBefore = true; apaRefEntry->spaceBefore = 0;
        apaRefEntry->hasSpaceAfter = true; apaRefEntry->spaceAfter = 0;
    }
};

const Styles& styles()
{
    static Styles instance;
    return instance;
}

bool matchLiteralAt(const std::wstring& s, size_t p, const wchar_t* literal)
{
    size_t len = wcslen(literal);
    return p + len <= s.size() && s.compare(p, len, literal) == 0;
}

bool skipSpaces(const std::wstring& s, size_t& p)
{
    size_t before = p;
    while (p < s.size() && isWhiteSpace(s[p])) p++;
    return p != before;
}

bool consumeDigits(const std::wstring& s, size_t& p, int minCount, int maxCount, int& consumed)
{
    int count = 0;
    while (p < s.size() && isAsciiDigit(s[p]) && count < maxCount) { p++; count++; }
    // Nếu còn chữ số ngay sau (vượt max) thì coi như không khớp (trừ khi regex cho phép dừng giữa chừng).
    if (p < s.size() && isAsciiDigit(s[p])) return false;
    consumed = count;
    return count >= minCount;
}

bool matchAdminDateAt(const std::wstring& lower, size_t p)
{
    // ngày\s+\d{1,2}\s+tháng\s+\d{1,2}\s+năm\s+\d{4}\.?\s*$
    if (!matchLiteralAt(lower, p, L"ngày")) return false;
    p += 4;
    if (!skipSpaces(lower, p)) return false;
    int d = 0;
    if (!consumeDigits(lower, p, 1, 2, d)) return false;
    if (!skipSpaces(lower, p)) return false;
    if (!matchLiteralAt(lower, p, L"tháng")) return false;
    p += 5;
    if (!skipSpaces(lower, p)) return false;
    if (!consumeDigits(lower, p, 1, 2, d)) return false;
    if (!skipSpaces(lower, p)) return false;
    if (!matchLiteralAt(lower, p, L"năm")) return false;
    p += 3;
    if (!skipSpaces(lower, p)) return false;
    if (!consumeDigits(lower, p, 4, 4, d)) return false;
    if (p < lower.size() && lower[p] == L'.') p++;
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    return p == lower.size();
}

bool isAdminDate(const std::wstring& trimmed)
{
    std::wstring lower = toLower(trimmed);
    if (matchAdminDateAt(lower, 0)) return true;
    // (?:[^,.;:\n]{1,60},\s*)? + phần ngày tháng
    size_t maxPrefix = std::min<size_t>(60, lower.size());
    size_t commaPos = std::wstring::npos;
    for (size_t i = 0; i < lower.size(); i++)
    {
        wchar_t c = lower[i];
        if (c == L',' || c == L'.' || c == L';' || c == L':' || c == L'\n')
        {
            if (c == L',' && i >= 1 && i <= 60) commaPos = i;
            break;
        }
        if (i >= maxPrefix) break;
    }
    if (commaPos == std::wstring::npos) return false;
    size_t p = commaPos + 1;
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    return matchAdminDateAt(lower, p);
}

bool isWordThenColon(const std::wstring& lower, const wchar_t* lowerWord)
{
    size_t len = wcslen(lowerWord);
    if (lower.compare(0, len, lowerWord) != 0) return false;
    size_t p = len;
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    return p < lower.size() && lower[p] == L':';
}

bool isAdminVV(const std::wstring& lower)
{
    if (lower.compare(0, 3, L"v/v") != 0) return false;
    size_t p = 3;
    if (p >= lower.size() || !isWhiteSpace(lower[p])) return false;
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    return p < lower.size() && !isWhiteSpace(lower[p]);
}

bool isAdminPhuLuc(const std::wstring& lower)
{
    const wchar_t* kw = L"phụ lục";
    size_t len = wcslen(kw);
    if (lower.compare(0, len, kw) != 0) return false;
    size_t p = len;
    // nhóm tùy chọn (?:\s+[IVXLCDM]+) (IgnoreCase → chữ thường sau khi lower)
    size_t look = p;
    if (look < lower.size() && isWhiteSpace(lower[look]))
    {
        while (look < lower.size() && isWhiteSpace(lower[look])) look++;
        size_t romanStart = look;
        while (look < lower.size() && wcschr(L"ivxlcdm", lower[look]) != nullptr) look++;
        if (look > romanStart) p = look;
    }
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    if (p < lower.size() && (lower[p] == L':' || lower[p] == L'.')) p++;
    while (p < lower.size() && isWhiteSpace(lower[p])) p++;
    return p == lower.size();
}

bool isQuyenHan(const std::wstring& trimmed)
{
    static const wchar_t* const prefixes[] = { L"TM.", L"KT.", L"TL.", L"TƯQ.", L"Q." };
    for (int i = 0; i < 5; i++)
    {
        size_t len = wcslen(prefixes[i]);
        if (trimmed.size() >= len && trimmed.compare(0, len, prefixes[i]) == 0)
        {
            size_t p = len;
            while (p < trimmed.size() && isWhiteSpace(trimmed[p])) p++;
            return true;
        }
    }
    return false;
}

bool isVeViec(const std::wstring& lower)
{
    const wchar_t* kw = L"về việc";
    size_t len = wcslen(kw);
    if (lower.compare(0, len, kw) != 0) return false;
    return len >= lower.size() || !isRegexWordChar(lower[len]);
}

bool isListDash(const std::wstring& trimmed)
{
    if (trimmed.empty()) return false;
    wchar_t c = trimmed[0];
    return c == L'-' || c == 0x2013 || c == 0x2014;
}

const std::set<std::wstring>& adminTitleKeys()
{
    static const std::set<std::wstring> keys = {
        L"nghi quyet", L"quyet dinh", L"chi thi", L"quy che", L"quy dinh", L"thong cao", L"thong bao",
        L"huong dan", L"chuong trinh", L"ke hoach", L"phuong an", L"de an", L"du an", L"bao cao",
        L"bien ban", L"to trinh", L"cong van", L"cong dien", L"ban ghi nho", L"ban thoa thuan",
        L"hop dong", L"giay uy quyen", L"giay moi", L"giay gioi thieu", L"giay nghi phep",
        L"phieu gui", L"phieu chuyen", L"phieu bao", L"thu cong", L"thuyet minh", L"sao y",
        L"trich sao", L"sao luc"
    };
    return keys;
}

const std::set<std::wstring>& apaRefHeadingKeys()
{
    static const std::set<std::wstring> keys = {
        L"tai lieu tham khao", L"danh muc tai lieu tham khao", L"danh muc tham khao", L"references", L"reference list"
    };
    return keys;
}

const std::set<std::wstring>& apaAppendixKeys()
{
    static const std::set<std::wstring> keys = { L"phu luc", L"appendix", L"appendices" };
    return keys;
}

} // namespace

LayoutPlan planAdmin(const std::vector<ParagraphInfo>& paragraphs)
{
    const Styles& st = styles();
    LayoutPlan plan;
    bool prevWasTitle = false;
    bool kinhGuiList = false;
    bool inNoiNhan = false;
    int phuLucPending = 0; // 0 none, 1 after-heading, 2 after-title

    for (size_t idx = 0; idx < paragraphs.size(); idx++)
    {
        const ParagraphInfo& info = paragraphs[idx];
        std::wstring text = cleanText(info.text);
        std::wstring trimmed = trim(text);

        if (info.inTable || info.skipped)
        {
            plan.styles.push_back(nullptr);
            prevWasTitle = false;
            continue;
        }

        if (inNoiNhan)
        {
            if (trimmed.empty())
            {
                plan.styles.push_back(st.noiNhanEmpty);
                continue;
            }
            if (isListDash(trimmed) || isWordThenColon(toLower(trimmed), L"lưu"))
            {
                plan.styles.push_back(st.noiNhanItem);
                bump(plan.counts, L"noi-nhan-item");
                continue;
            }
            inNoiNhan = false;
        }

        if (kinhGuiList)
        {
            if (trimmed.empty())
            {
                plan.styles.push_back(st.adminBody);
                continue;
            }
            if (isListDash(trimmed))
            {
                plan.styles.push_back(st.kinhGuiItem);
                bump(plan.counts, L"kinh-gui-item");
                continue;
            }
            kinhGuiList = false;
        }

        if (phuLucPending != 0 && !trimmed.empty())
        {
            if (trimmed[0] == L'(')
            {
                plan.styles.push_back(st.phuLucGhiChu);
                bump(plan.counts, L"phu-luc-ghi-chu");
                phuLucPending = 0;
                prevWasTitle = false;
                continue;
            }
            if (phuLucPending == 1)
            {
                plan.styles.push_back(st.phuLucTieuDe);
                bump(plan.counts, L"phu-luc-tieu-de");
                phuLucPending = 2;
                prevWasTitle = false;
                continue;
            }
            phuLucPending = 0;
        }

        std::wstring key = matchKey(trimmed);
        std::wstring lower = toLower(trimmed);

        if (key == L"cong hoa xa hoi chu nghia viet nam")
        {
            plan.styles.push_back(st.quocHieu);
            bump(plan.counts, L"quoc-hieu");
            prevWasTitle = false;
            continue;
        }
        if (key == L"doc lap - tu do - hanh phuc")
        {
            plan.styles.push_back(st.tieuNgu);
            bump(plan.counts, L"tieu-ngu");
            prevWasTitle = false;
            continue;
        }

        if (isAdminDate(trimmed))
        {
            plan.styles.push_back(st.ngayThang);
            bump(plan.counts, L"ngay-thang");
            prevWasTitle = false;
            continue;
        }

        if (isWordThenColon(lower, L"số"))
        {
            plan.styles.push_back(st.soKyHieu);
            bump(plan.counts, L"so-ky-hieu");
            prevWasTitle = false;
            continue;
        }
        if (isAdminVV(lower))
        {
            plan.styles.push_back(st.trichYeuVV);
            bump(plan.counts, L"v-v");
            prevWasTitle = false;
            continue;
        }
        if (isWordThenColon(lower, L"kính gửi"))
        {
            plan.styles.push_back(st.kinhGui);
            bump(plan.counts, L"kinh-gui");
            prevWasTitle = false;
            kinhGuiList = true;
            continue;
        }
        if (isWordThenColon(lower, L"nơi nhận"))
        {
            plan.styles.push_back(st.noiNhan);
            bump(plan.counts, L"noi-nhan");
            prevWasTitle = false;
            inNoiNhan = true;
            continue;
        }

        if (adminTitleKeys().count(key) > 0 && isAllUppercase(trimmed))
        {
            plan.styles.push_back(st.tenLoai);
            bump(plan.counts, L"ten-loai");
            prevWasTitle = true;
            continue;
        }
        if (prevWasTitle && isVeViec(lower))
        {
            plan.styles.push_back(st.trichYeu);
            bump(plan.counts, L"trich-yeu");
            prevWasTitle = false;
            continue;
        }

        if (isQuyenHan(trimmed))
        {
            plan.styles.push_back(st.quyenHan);
            bump(plan.counts, L"quyen-han");
            prevWasTitle = false;
            continue;
        }

        if (isAdminPhuLuc(lower))
        {
            plan.styles.push_back(st.phuLuc);
            bump(plan.counts, L"phu-luc");
            phuLucPending = 1;
            prevWasTitle = false;
            continue;
        }

        if (info.isCentered)
        {
            plan.styles.push_back(st.adminCentered);
            bump(plan.counts, L"centered");
            prevWasTitle = false;
            continue;
        }

        plan.styles.push_back(st.adminBody);
        bump(plan.counts, L"body");
        if (!trimmed.empty()) prevWasTitle = false;
    }

    plan.notes.push_back(L"Không tự vẽ đường kẻ ngang dưới Quốc hiệu, Tiêu ngữ, tên cơ quan, trích yếu.");
    plan.notes.push_back(L"Không tự tạo khung độ mật / mức độ khẩn và không sắp xếp lại bảng, biểu.");
    plan.notes.push_back(L"Các khối không nhận diện được (ví dụ trích yếu không bắt đầu bằng “Về việc”) giữ kiểu thân bài.");
    return plan;
}

LayoutPlan planApa(const std::vector<ParagraphInfo>& paragraphs)
{
    const Styles& st = styles();
    LayoutPlan plan;
    bool inReferences = false;

    for (size_t idx = 0; idx < paragraphs.size(); idx++)
    {
        const ParagraphInfo& info = paragraphs[idx];

        if (info.inTable || info.skipped)
        {
            plan.styles.push_back(nullptr);
            continue;
        }

        std::wstring trimmed = trim(cleanText(info.text));
        std::wstring key = matchKey(trimmed);

        if (apaRefHeadingKeys().count(key) > 0)
        {
            plan.styles.push_back(st.apaRefHeading);
            bump(plan.counts, L"apa-ref-heading");
            inReferences = true;
            continue;
        }

        if (inReferences)
        {
            if (apaAppendixKeys().count(key) > 0)
            {
                inReferences = false;
                plan.styles.push_back(st.apaHeadingKeep);
                bump(plan.counts, L"apa-heading");
                continue;
            }
            plan.styles.push_back(st.apaRefEntry);
            bump(plan.counts, L"apa-ref-entry");
            continue;
        }

        if (info.isCentered || info.isBold)
        {
            plan.styles.push_back(st.apaHeadingKeep);
            bump(plan.counts, L"apa-heading");
            continue;
        }

        plan.styles.push_back(st.apaBody);
        bump(plan.counts, L"apa-body");
    }

    plan.notes.push_back(L"Trang bìa, phân cấp tiêu đề, bảng, hình và nội dung danh mục tài liệu tham khảo không được tự động dàn trang.");
    plan.notes.push_back(L"Đoạn đã canh giữa hoặc in đậm được coi là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có.");
    plan.notes.push_back(L"Mục “Tài liệu tham khảo” / “References” được nhận diện theo đúng tên mục; các mục sau đó được thụt treo đến khi gặp “Phụ lục” / “Appendix”.");
    return plan;
}

// Thể thức riêng: áp dụng cho mọi đoạn cấp thân bài (trừ đoạn trong bảng / đoạn bị bỏ qua).
// Đoạn đã canh giữa được giữ canh giữa và không thụt đầu dòng; các đoạn khác theo đúng thiết lập.
LayoutPlan planCustom(const std::vector<ParagraphInfo>& paragraphs, const CustomLayout& custom)
{
    LayoutPlan plan;
    const float cm = PageLayoutSpec::cm;
    const float indent = custom.firstLineIndentCm * cm;

    auto makeStyle = [&](const wchar_t* kind, PlanAlign align, float firstLineIndent) {
        auto s = std::make_shared<ParagraphStyle>();
        s->kind = kind;
        s->hasAlign = true;
        s->align = align;
        s->hasFirstLineIndent = true;
        s->firstLineIndent = firstLineIndent;
        s->hasLeftIndent = true;
        s->leftIndent = 0;
        s->hasRightIndent = true;
        s->rightIndent = 0;
        s->hasSpaceBefore = true;
        s->spaceBefore = custom.spaceBeforePt;
        s->hasSpaceAfter = true;
        s->spaceAfter = custom.spaceAfterPt;
        s->hasLineSpacingRule = true;
        float m = custom.lineSpacing;
        if (m <= 0.0f) m = 1.0f;
        auto approx = [](float a, float b) { float d = a - b; return d > -0.005f && d < 0.005f; };
        if (approx(m, 1.0f)) s->lineSpacingRule = 0;
        else if (approx(m, 1.5f)) s->lineSpacingRule = 1;
        else if (approx(m, 2.0f)) s->lineSpacingRule = 2;
        else
        {
            s->lineSpacingRule = 5; // wdLineSpaceMultiple: LineSpacing tính bằng điểm, 12 pt = 1 dòng
            s->hasLineSpacing = true;
            s->lineSpacing = 12.0f * m;
        }
        return s;
    };

    ParagraphStylePtr bodyStyle = makeStyle(L"body", custom.align, indent);
    ParagraphStylePtr centeredStyle = makeStyle(L"centered", PlanAlign::Center, 0.0f);

    for (const ParagraphInfo& info : paragraphs)
    {
        if (info.inTable || info.skipped)
        {
            plan.styles.push_back(nullptr);
            continue;
        }
        if (info.isCentered)
        {
            plan.styles.push_back(centeredStyle);
            bump(plan.counts, L"centered");
        }
        else
        {
            plan.styles.push_back(bodyStyle);
            bump(plan.counts, L"body");
        }
    }

    plan.notes.push_back(L"Thể thức riêng: đoạn đã canh giữa được giữ canh giữa và không thụt đầu dòng; các đoạn khác theo thiết lập (không đổi in đậm/nghiêng).");
    plan.notes.push_back(L"Đoạn trong bảng và đoạn được bỏ qua (tô vàng / bookmark) không bị áp thể thức; không tự tạo tiêu đề, đường kẻ, khung hay dàn lại bảng.");
    return plan;
}

PageLayoutSpec PageLayoutSpec::forStandard(StandardId standard)
{
    PageLayoutSpec spec;
    spec.pageWidth = 21.0f * cm;
    spec.pageHeight = 29.7f * cm;
    spec.fontName = L"Times New Roman";
    spec.color = 0;
    if (standard == StandardId::Apa)
    {
        spec.topMargin = 2.54f * cm;
        spec.bottomMargin = 2.54f * cm;
        spec.leftMargin = 2.54f * cm;
        spec.rightMargin = 2.54f * cm;
        spec.headerDistance = 1.27f * cm;
        spec.footerDistance = 1.27f * cm;
        spec.fontSize = 12.0f;
        spec.pageNumber.enabled = true;
        spec.pageNumber.align = PlanAlign::Right;
        spec.pageNumber.fontSize = 12.0f;
        spec.pageNumber.hideFirstPage = false;
        return spec;
    }
    spec.topMargin = 2.0f * cm;
    spec.bottomMargin = 2.0f * cm;
    spec.leftMargin = 3.0f * cm;
    spec.rightMargin = 1.6f * cm;
    spec.headerDistance = 1.0f * cm;
    spec.footerDistance = 1.0f * cm;
    spec.fontSize = 14.0f;
    spec.pageNumber.enabled = true;
    spec.pageNumber.align = PlanAlign::Center;
    spec.pageNumber.fontSize = 13.0f;
    spec.pageNumber.hideFirstPage = true;
    return spec;
}

PageLayoutSpec PageLayoutSpec::fromCustom(const CustomLayout& custom)
{
    PageLayoutSpec spec;
    spec.pageWidth = custom.pageWidthCm * cm;
    spec.pageHeight = custom.pageHeightCm * cm;
    spec.topMargin = custom.marginTopCm * cm;
    spec.bottomMargin = custom.marginBottomCm * cm;
    spec.leftMargin = custom.marginLeftCm * cm;
    spec.rightMargin = custom.marginRightCm * cm;
    spec.headerDistance = custom.headerDistanceCm * cm;
    spec.footerDistance = custom.footerDistanceCm * cm;
    spec.fontName = custom.fontName.empty() ? L"Times New Roman" : custom.fontName;
    spec.fontSize = custom.fontSize;
    spec.color = 0;
    spec.pageNumber.enabled = custom.pageNumber != PageNumberPlace::None;
    switch (custom.pageNumber)
    {
    case PageNumberPlace::HeaderLeft: spec.pageNumber.inFooter = false; spec.pageNumber.align = PlanAlign::Left; break;
    case PageNumberPlace::HeaderCenter: spec.pageNumber.inFooter = false; spec.pageNumber.align = PlanAlign::Center; break;
    case PageNumberPlace::HeaderRight: spec.pageNumber.inFooter = false; spec.pageNumber.align = PlanAlign::Right; break;
    case PageNumberPlace::FooterLeft: spec.pageNumber.inFooter = true; spec.pageNumber.align = PlanAlign::Left; break;
    case PageNumberPlace::FooterCenter: spec.pageNumber.inFooter = true; spec.pageNumber.align = PlanAlign::Center; break;
    case PageNumberPlace::FooterRight: spec.pageNumber.inFooter = true; spec.pageNumber.align = PlanAlign::Right; break;
    default: spec.pageNumber.inFooter = false; spec.pageNumber.align = PlanAlign::Center; break;
    }
    spec.pageNumber.fontSize = custom.fontSize;
    spec.pageNumber.hideFirstPage = custom.hideFirstPage;
    return spec;
}

const wchar_t* styleKindLabel(const std::wstring& key)
{
    static const wchar_t* const pairs[][2] = {
        { L"body", L"thân bài" },
        { L"centered", L"đoạn canh giữa" },
        { L"quoc-hieu", L"Quốc hiệu" },
        { L"tieu-ngu", L"Tiêu ngữ" },
        { L"ngay-thang", L"địa danh, ngày tháng" },
        { L"so-ky-hieu", L"Số, ký hiệu" },
        { L"v-v", L"trích yếu V/v" },
        { L"ten-loai", L"tên loại văn bản" },
        { L"trich-yeu", L"trích yếu “Về việc…”" },
        { L"kinh-gui", L"Kính gửi" },
        { L"kinh-gui-item", L"dòng nơi nhận của Kính gửi" },
        { L"noi-nhan", L"Nơi nhận" },
        { L"noi-nhan-item", L"dòng danh sách Nơi nhận" },
        { L"quyen-han", L"quyền hạn người ký" },
        { L"phu-luc", L"Phụ lục" },
        { L"phu-luc-tieu-de", L"tên phụ lục" },
        { L"phu-luc-ghi-chu", L"ghi chú phụ lục" },
        { L"apa-body", L"đoạn thân bài APA" },
        { L"apa-heading", L"tiêu đề (giữ canh lề)" },
        { L"apa-ref-heading", L"tiêu đề danh mục tham khảo" },
        { L"apa-ref-entry", L"mục tài liệu tham khảo" }
    };
    for (size_t i = 0; i < _countof(pairs); i++)
        if (key == pairs[i][0]) return pairs[i][1];
    return nullptr;
}

const wchar_t* standardLabel(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return L"Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)";
    case StandardId::Apa: return L"Học thuật (APA 7)";
    case StandardId::Custom: return L"Thể thức riêng (tùy chỉnh)";
    default: return L"Quy định chung (V01–V05)";
    }
}

const wchar_t* shortStandardLabel(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return L"NĐ 30/2020/NĐ-CP";
    case StandardId::Apa: return L"APA 7";
    case StandardId::Custom: return L"Thể thức riêng";
    default: return L"Quy định chung";
    }
}

const wchar_t* countLabel(const std::wstring& key)
{
    if (key == L"dash") return L"gạch dài → gạch ngắn";
    if (key == L"quote") return L"nháy thẳng → nháy cong";
    if (key == L"ampersand") return L"“&” → “và”";
    if (key == L"commaBeforeVa") return L"bỏ phẩy trước “và”";
    if (key == L"pageRange") return L"khoảng số → gạch en dash";
    if (key == L"spaces") return L"khoảng trắng thừa";
    if (key == L"ellipsis") return L"dấu ba chấm → …";
    if (key == L"bullet") return L"gạch đầu dòng → -";
    if (key == L"tone") return L"vị trí dấu thanh";
    if (key == L"date") return L"ngày tháng → 05/01";
    return nullptr;
}

} // namespace gotchu
