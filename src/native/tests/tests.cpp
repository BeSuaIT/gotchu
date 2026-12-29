#include "../core/gotchu_core.h"
#include "../core/presets.h"
#include "../core/apa.h"
#include "../core/money_text.h"
#include "../core/text_util.h"
#include <cstdio>
#include <cmath>
#include <iostream>
#include <random>
#include <sstream>

using namespace gotchu;

static int passed = 0;
static int failed = 0;

static std::string toUtf8(const std::wstring& w)
{
    if (w.empty()) return "";
    int need = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out((size_t)need, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &out[0], need, nullptr, nullptr);
    return out;
}

static void printLine(const std::wstring& w)
{
    std::string s = toUtf8(w);
    fwrite(s.data(), 1, s.size(), stdout);
    fputc('\n', stdout);
}

template <typename Fn>
static void Test(const std::wstring& name, Fn body)
{
    try
    {
        body();
        passed++;
        printLine(L"  PASS  " + name);
    }
    catch (const std::exception& ex)
    {
        failed++;
        printLine(L"  FAIL  " + name);
        std::string msg = ex.what();
        printLine(L"        " + std::wstring(msg.begin(), msg.end()));
    }
}

static std::wstring W(const std::string& s) { return std::wstring(s.begin(), s.end()); }

static void EqW(const std::wstring& actual, const std::wstring& expected, const std::wstring& context)
{
    if (actual != expected)
    {
        throw std::runtime_error(toUtf8(context) + "\n  expected: [" + toUtf8(expected) + "]\n  actual:   [" + toUtf8(actual) + "]");
    }
}

static void EqI(int actual, int expected, const std::wstring& context)
{
    if (actual != expected)
        throw std::runtime_error(toUtf8(context) + ": expected " + std::to_string(expected) + ", actual " + std::to_string(actual));
}

static void True(bool condition, const std::wstring& context)
{
    if (!condition) throw std::runtime_error(toUtf8(context));
}

static std::wstring Quote(const std::wstring& input, int& count) { return normalizeQuotes(input, count); }
static std::wstring Quote(const std::wstring& input) { int ignored = 0; return normalizeQuotes(input, ignored); }
static std::wstring Amp(const std::wstring& input) { int ignored = 0; return normalizeAmpersands(input, ignored); }

static std::vector<ParagraphInfo> Paras(std::initializer_list<const wchar_t*> texts)
{
    std::vector<ParagraphInfo> list;
    for (const wchar_t* t : texts) list.push_back(ParagraphInfo(t, false, false, false));
    return list;
}

static LayoutPlan PlanAdmin(std::initializer_list<const wchar_t*> texts) { return planAdmin(Paras(texts)); }

static std::wstring JoinKinds(const LayoutPlan& plan)
{
    std::wstring out;
    for (size_t i = 0; i < plan.styles.size(); i++)
    {
        if (i > 0) out.push_back(L',');
        out += plan.styles[i] ? plan.styles[i]->kind : L"NULL";
    }
    return out;
}

static void AssertHunksValid(const std::wstring& oldText, const std::wstring& newText)
{
    std::vector<Hunk> hunks = hunkDiff(oldText, newText);
    std::wstring sb;
    int pos = 0;
    for (const Hunk& hunk : hunks)
    {
        True(hunk.start >= pos, L"hunks tăng dần, không chồng nhau");
        True(hunk.end >= hunk.start, L"end >= start");
        sb += oldText.substr((size_t)pos, (size_t)(hunk.start - pos));
        sb += hunk.text;
        pos = hunk.end;
        (void)oldText;
    }
    sb += oldText.substr((size_t)pos);
    EqW(sb, newText, L"ghép hunk phải ra newText");
}

static std::wstring randomString(std::mt19937& rng, const std::wstring& alphabet, int maxLen)
{
    int len = (int)(rng() % (unsigned)(maxLen + 1));
    std::wstring sb;
    for (int i = 0; i < len; i++) sb.push_back(alphabet[rng() % alphabet.size()]);
    return sb;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    printLine(L"Gọt Chữ — kiểm thử lõi C++ (native)");

    Test(L"V01 — gạch dài, en dash, dấu trừ về gạch nối ngắn", [] {
        int n = 0;
        EqW(normalizeDashes(L"A — B – C − D ‒ E ― F", n), L"A - B - C - D - E - F", L"dash normalize");
        EqI(n, 5, L"dash count");
        EqW(normalizeText(L"2020–2025", StandardId::General).text, L"2020-2025", L"range general");
        EqW(normalizeText(L"mức −5", StandardId::General).text, L"mức -5", L"minus sign");
        EqW(normalizeText(L"A-B", StandardId::General).text, L"A-B", L"hyphen unchanged");
    });

    Test(L"V02 — nháy kép thẳng thành nháy kép cong", [] {
        EqW(Quote(L"Anh ấy nói \"xin chào\"."), L"Anh ấy nói “xin chào”.", L"basic double quotes");
        EqW(Quote(L"\"Đừng đi\", anh nói."), L"“Đừng đi”, anh nói.", L"closing before comma");
        EqW(Quote(L"Anh ấy nói: \"Đừng đi\"."), L"Anh ấy nói: “Đừng đi”.", L"opening after colon");
    });

    Test(L"V05 — trích lồng dùng nháy đơn cong; nháy đơn cấp ngoài thành nháy kép cong", [] {
        EqW(Quote(L"\"Nó bảo 'đi đi'.\""), L"“Nó bảo ‘đi đi’.”", L"nested single");
        EqW(Quote(L"'Xin chào'"), L"“Xin chào”", L"outer single");
        EqW(Quote(L"‘Xin chào’"), L"“Xin chào”", L"outer curly single");
        EqW(Quote(L"\"Ông ấy nói 'xin chào', rồi đi.\""), L"“Ông ấy nói ‘xin chào’, rồi đi.”", L"nested with comma");
        EqW(Quote(L"'Nó bảo \"đi đi\".'"), L"“Nó bảo ‘đi đi’.”", L"double nested in single");
        EqW(Quote(L"Anh ấy nói 'Đừng đi'."), L"Anh ấy nói “Đừng đi”.", L"top-level single");
        EqW(Quote(L"\"outer \"inner\" outer\""), L"“outer ‘inner’ outer”", L"double nested");
    });

    Test(L"Apostrophe tiếng Anh được giữ nguyên", [] {
        int n = 0;
        std::wstring text = L"client's don't students' rock 'n' roll";
        EqW(Quote(text, n), text, L"apostrophes");
        EqI(n, 0, L"apostrophe quote count");
        EqW(Quote(L"\"client's file\""), L"“client's file”", L"apostrophe in double quote");
        EqW(Quote(L"\"students' rights\""), L"“students' rights”", L"trailing possessive");
        EqW(Quote(L"Ông ấy viết \"client's file\" trong báo cáo."), L"Ông ấy viết “client's file” trong báo cáo.", L"English in Vietnamese");
    });

    Test(L"Nháy cong đã đúng là idempotent", [] {
        const wchar_t* samples[] = {
            L"“Xin chào”", L"“Nó bảo ‘đi đi’.”", L"“Ông ấy nói ‘xin chào’, rồi đi.”",
            L"Anh ấy nói “xin chào”.", L"“client's file”"
        };
        for (const wchar_t* sample : samples)
        {
            int n = 0;
            std::wstring once = Quote(sample, n);
            EqW(once, sample, L"idempotent text");
            EqI(n, 0, L"idempotent count");
        }
    });

    Test(L"V03 — thay & bằng và trong phần tiếng Việt", [] {
        EqW(Amp(L"Sở Kế hoạch & Đầu tư"), L"Sở Kế hoạch và Đầu tư", L"Vietnamese agencies");
        EqW(Amp(L"Nguyễn Văn A & Trần Thị B"), L"Nguyễn Văn A và Trần Thị B", L"Vietnamese names");
        EqW(Amp(L"Nghiên cứu & phát triển"), L"Nghiên cứu và phát triển", L"lowercase Vietnamese");
        EqW(Amp(L"Bộ NN & PTNT"), L"Bộ NN và PTNT", L"all-caps abbreviations");
        EqW(Amp(L"A & B"), L"A và B", L"single-letter names");
        EqW(Amp(L"Sở&Đầu tư"), L"Sở và Đầu tư", L"no spaces");
        EqW(Amp(L"& Đầu tư"), L"Và Đầu tư", L"sentence start");
    });

    Test(L"V03 — giữ & trong tên riêng, từ viết tắt và token tiếng Anh", [] {
        const wchar_t* samples[] = {
            L"Johnson & Johnson", L"Apple & Google", L"Research & Development", L"R&D", L"AT&T",
            L"P&G", L"M&A", L"Q&A", L"A&B", L"https://example.com/?a=1&b=2", L"Samsung & LG"
        };
        for (const wchar_t* sample : samples)
        {
            int n = 0;
            std::wstring result = normalizeAmpersands(sample, n);
            EqW(result, sample, L"keep & in " + std::wstring(sample));
            EqI(n, 0, L"amp count " + std::wstring(sample));
        }
    });

    Test(L"V04 — bỏ dấu phẩy trước và", [] {
        int n = 0;
        EqW(normalizeCommaBeforeVa(L"A, B, và C", n), L"A, B và C", L"basic comma");
        EqI(n, 1, L"comma count");
        EqW(normalizeCommaBeforeVa(L"A, B,và C", n), L"A, B và C", L"no space after comma");
        EqW(normalizeCommaBeforeVa(L"A,   Và B", n), L"A và B", L"capitalized và");
        EqW(normalizeCommaBeforeVa(L"A, vàng B", n), L"A, vàng B", L"vàng untouched");
        EqW(normalizeCommaBeforeVa(L"A, và B, và C", n), L"A và B và C", L"multiple");
        EqW(normalizeCommaBeforeVa(L"A, B và C", n), L"A, B và C", L"already correct");
    });

    Test(L"Quy định chung — phối hợp V01–V05", [] {
        NormalizeResult result = normalizeText(
            L"Sở Kế hoạch & Đầu tư nói: \"Chúng tôi chọn A, B, và C – không phải D\".", StandardId::General);
        EqW(result.text, L"Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.", L"combined");
        EqI(result.counts.dash, 1, L"dash");
        EqI(result.counts.quote, 2, L"quote");
        EqI(result.counts.ampersand, 1, L"amp");
        EqI(result.counts.commaBeforeVa, 1, L"comma");
        EqI(result.counts.total(), 5, L"total");
        NormalizeResult again = normalizeText(result.text, StandardId::General);
        EqW(again.text, result.text, L"idempotent");
        EqI(again.counts.total(), 0, L"idempotent counts");
    });

    Test(L"Hành chính — dùng cùng quy tắc ký tự, dấu câu với Quy định chung", [] {
        NormalizeResult result = normalizeText(
            L"Công văn số 05/UBND-VP & \"Kính gửi: A, B, và C\" — năm 2025.", StandardId::Admin);
        EqW(result.text, L"Công văn số 05/UBND-VP và “Kính gửi: A, B và C” - năm 2025.", L"admin text");
        EqI(result.counts.ampersand, 1, L"admin amp");
    });

    Test(L"APA 7 — giữ &, không bỏ phẩy trước và, đổi khoảng số sang en dash", [] {
        NormalizeResult result = normalizeText(
            L"Tỷ lệ (Nguyễn & Trần, 2020) đạt 45-67% trong giai đoạn 2020 - 2025; Sở Kế hoạch & Đầu tư, A, B, và C.",
            StandardId::Apa);
        EqW(result.text,
            L"Tỷ lệ (Nguyễn & Trần, 2020) đạt 45–67% trong giai đoạn 2020–2025; Sở Kế hoạch & Đầu tư, A, B, và C.",
            L"APA text");
        EqI(result.counts.dash, 0, L"APA no dash change");
        EqI(result.counts.ampersand, 0, L"APA keeps &");
        EqI(result.counts.commaBeforeVa, 0, L"APA keeps comma");
        EqI(result.counts.pageRange, 2, L"APA ranges");
    });

    Test(L"APA 7 — nháy cong, trích lồng, apostrophe; không đụng số điện thoại", [] {
        NormalizeResult result = normalizeText(
            L"Tác giả viết \"kết quả 'rất tốt'\" (client's view), liên hệ 0901-234-567, trang 45–67.", StandardId::Apa);
        EqW(result.text,
            L"Tác giả viết “kết quả ‘rất tốt’” (client's view), liên hệ 0901-234-567, trang 45–67.",
            L"APA quotes");
        EqI(result.counts.quote, 4, L"quote count");
        EqI(result.counts.pageRange, 0, L"existing en dash not counted");
    });

    Test(L"APA 7 — khoảng số có sẵn en dash và khoảng trắng", [] {
        int n = 0;
        EqW(normalizeNumericRanges(L"tr. 45 – 67", n), L"tr. 45–67", L"spaced en dash");
        EqW(normalizeNumericRanges(L"tr. 45 - 67", n), L"tr. 45–67", L"spaced hyphen");
        EqW(normalizeNumericRanges(L"COVID-19", n), L"COVID-19", L"COVID-19 untouched");
        EqW(normalizeNumericRanges(L"-12", n), L"-12", L"negative untouched");
        EqW(normalizeNumericRanges(L"ĐT: 024-3123-4567", n), L"ĐT: 024-3123-4567", L"phone protected");
        EqW(normalizeNumericRanges(L"(2019-2024)", n), L"(2019–2024)", L"year range");
    });

    Test(L"V03 + V04 — kết hợp khi & đứng sau dấu phẩy", [] {
        NormalizeResult result = normalizeText(L"A, & B", StandardId::General);
        EqW(result.text, L"A và B", L"comma + amp");
        EqI(result.counts.ampersand, 1, L"amp");
        EqI(result.counts.commaBeforeVa, 1, L"comma");
    });

    Test(L"normalizeBlock — mỗi dòng độc lập, giữ dòng trống, xuống dòng chuẩn hóa", [] {
        NormalizeResult result = normalizeBlock(L"Anh nói \"a\".\r\nChị nói \"b\".\n", StandardId::General);
        EqW(result.text, L"Anh nói “a”.\nChị nói “b”.\n", L"block text");
        EqI(result.counts.quote, 4, L"block quote count");
        EqW(normalizeBlock(L"", StandardId::General).text, L"", L"empty");
        EqW(normalizeBlock(L"a\n\nb", StandardId::General).text, L"a\n\nb", L"blank line");
        EqW(normalizeBlock(L"\n", StandardId::General).text, L"\n", L"single newline");
    });

    // ---------------- Detector ----------------
    Test(L"foldVietnamese — bỏ dấu và đ → d", [] {
        EqW(foldVietnamese(L"ĐỘC LẬP - Tự do"), L"doc lap - tu do", L"fold");
        EqW(foldVietnamese(L"Nguyễn Văn Ánh"), L"nguyen van anh", L"fold name");
    });

    std::wstring adminDoc =
        L"CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM\n"
        L"Độc lập - Tự do - Hạnh phúc\n\n"
        L"Số: 05/QĐ-UBND\n"
        L"Hà Nội, ngày 05 tháng 01 năm 2026\n\n"
        L"QUYẾT ĐỊNH\n"
        L"Về việc ban hành Kế hoạch chuyển đổi số\n\n"
        L"ỦY BAN NHÂN DÂN THÀNH PHỐ HÀ NỘI\n"
        L"Căn cứ Luật Tổ chức chính quyền địa phương;\n"
        L"QUYẾT ĐỊNH:\n"
        L"Điều 1. Ban hành kèm theo Quyết định này Kế hoạch chuyển đổi số.\n"
        L"Nơi nhận:\n- Như trên;\n- Lưu: VT, VP.";

    std::wstring academicDoc =
        L"TÀI LIỆU THAM KHẢO\n\n"
        L"Nguyễn, V. A. (2020). Nghiên cứu về ngôn ngữ học. Nhà xuất bản Giáo dục.\n\n"
        L"Smith, J., & Jones, M. (2021). A study of writing. Journal of Writing, 12(3), 45–67.\n"
        L"https://doi.org/10.1234/abcd\n\n"
        L"Trong nghiên cứu gần đây (Nguyễn, 2020; Smith & Jones, 2021), các tác giả cho thấy...";

    Test(L"nhận diện văn bản hành chính", [&] {
        DetectionResult r = detect(adminDoc);
        EqI((int)r.standard, (int)StandardId::Admin, L"admin standard");
        True(r.confidence != L"low", L"admin confidence");
        bool hasReason = false;
        for (const auto& x : r.adminReasons) if (x == L"Quốc hiệu Việt Nam") hasReason = true;
        True(hasReason, L"admin reason");
        True(r.adminScore >= 8, L"admin score");
    });

    Test(L"nhận diện văn bản học thuật theo Tài liệu tham khảo và trích dẫn", [&] {
        DetectionResult r = detect(academicDoc);
        EqI((int)r.standard, (int)StandardId::Apa, L"apa standard");
        True(r.confidence != L"low", L"apa confidence");
        bool hasReason = false;
        for (const auto& x : r.academicReasons) if (x.find(L"Tài liệu tham khảo") != std::wstring::npos) hasReason = true;
        True(hasReason, L"academic reason");
        True(r.academicScore >= 7, L"academic score");
    });

    Test(L"nhận diện References tiếng Anh + DOI", [] {
        std::wstring text = L"References\n\nSmith, J. (2020). Writing well. https://doi.org/10.1000/xyz\nBrown, A. (2019). Another source.";
        EqI((int)detect(text).standard, (int)StandardId::Apa, L"references");
    });

    Test(L"văn bản thông thường và rỗng → quy định chung", [] {
        std::wstring general = L"Ghi chú họp nhóm\n\nMinh nói: \"Tuần này mình làm phần giao diện – còn phần kiểm thử để sau\".\nMọi người đồng ý, và chốt lịch vào thứ Sáu.";
        EqI((int)detect(general).standard, (int)StandardId::General, L"general");
        EqI((int)detect(L"").standard, (int)StandardId::General, L"empty");
        EqI((int)detect(L"   ").standard, (int)StandardId::General, L"spaces");
    });

    Test(L"hồ sơ dự án có Quốc hiệu/Kính gửi → hành chính", [] {
        std::wstring text = L"CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM\nĐộc lập - Tự do - Hạnh phúc\n\nTỜ TRÌNH\nVề việc phê duyệt chủ trương đầu tư dự án\n\nKính gửi: Ủy ban nhân dân tỉnh\n\nNội dung tờ trình...";
        EqI((int)detect(text).standard, (int)StandardId::Admin, L"project dossier");
    });

    Test(L"bản trích hành chính không có Quốc hiệu nhưng có Số + Kính gửi", [] {
        std::wstring text = L"Số: 12/UBND-VX\nV/v tổ chức họp\n\nKính gửi: Sở Tài chính";
        EqI((int)detect(text).standard, (int)StandardId::Admin, L"truncated admin");
    });

    // ---------------- Diff ----------------
    Test(L"diff — chuỗi giống nhau không có hunk", [] {
        EqI((int)hunkDiff(L"xin chào", L"xin chào").size(), 0, L"equal");
        EqI((int)hunkDiff(L"", L"").size(), 0, L"empty");
    });

    Test(L"diff — thay một ký tự", [] {
        std::vector<Hunk> hunks = hunkDiff(L"xin chao", L"xin chào");
        EqI((int)hunks.size(), 1, L"one hunk");
        EqI(hunks[0].start, 6, L"start");
        EqI(hunks[0].end, 7, L"end");
        EqW(hunks[0].text, L"à", L"text");
    });

    Test(L"diff — nhiều thay đổi rời nhau", [] {
        std::vector<Hunk> hunks = hunkDiff(L"A – \"B\" – C", L"A - “B” - C");
        EqI((int)hunks.size(), 4, L"four hunks");
        AssertHunksValid(L"A – \"B\" – C", L"A - “B” - C");
    });

    Test(L"diff — thêm, xóa, thay thế", [] {
        const wchar_t* pairs[][2] = {
            { L"abc", L"abXc" }, { L"abXc", L"abc" }, { L"abc", L"XYZ" },
            { L"", L"xin chào" }, { L"xin chào", L"" }, { L"aaaa", L"aa" }, { L"aa", L"aaaa" }
        };
        for (size_t i = 0; i < _countof(pairs); i++) AssertHunksValid(pairs[i][0], pairs[i][1]);
    });

    Test(L"diff — chuỗi ngẫu nhiên (250 cặp, kiểm tra ghép lại)", [] {
        std::mt19937 rng(123456789u);
        std::wstring alphabet = L"abcde “”\"–-&, và";
        for (int i = 0; i < 250; i++)
        {
            std::wstring a = randomString(rng, alphabet, 40);
            std::wstring b = randomString(rng, alphabet, 40);
            AssertHunksValid(a, b);
        }
    });

    Test(L"diff — văn bản thật sau khi chuẩn hóa", [] {
        std::wstring oldText = L"Sở Kế hoạch & Đầu tư nói: \"Chúng tôi chọn A, B, và C – không phải D\".";
        std::wstring newText = normalizeText(oldText, StandardId::General).text;
        AssertHunksValid(oldText, newText);
        AssertHunksValid(L"Sở Kế hoạch & Đầu tư", normalizeText(L"Sở Kế hoạch & Đầu tư", StandardId::General).text);
    });

    // ---------------- FormatPlanner ----------------
    Test(L"hằng số trang A4 và lề mặc định", [] {
        PageLayoutSpec admin = PageLayoutSpec::forStandard(StandardId::Admin);
        PageLayoutSpec apa = PageLayoutSpec::forStandard(StandardId::Apa);
        True(std::abs(admin.pageWidth - 595.28f) < 0.1f, L"A4 width");
        True(std::abs(admin.pageHeight - 841.89f) < 0.1f, L"A4 height");
        True(std::abs(admin.topMargin - 2.0f * PageLayoutSpec::cm) < 0.01f, L"top margin");
        True(std::abs(admin.leftMargin - 3.0f * PageLayoutSpec::cm) < 0.01f, L"left margin");
        True(std::abs(admin.rightMargin - 1.6f * PageLayoutSpec::cm) < 0.01f, L"right margin");
        True(std::abs(apa.topMargin - 2.54f * PageLayoutSpec::cm) < 0.01f, L"APA margin");
        True(admin.pageNumber.hideFirstPage, L"admin hide first page");
        True(apa.pageNumber.align == PlanAlign::Right, L"APA page number right");
    });

    Test(L"matchKey — bỏ dấu, gộp khoảng trắng, bỏ dấu hai chấm cuối", [] {
        EqW(matchKey(L"  CỘNG HÒA   XÃ HỘI CHỦ NGHĨA VIỆT NAM \r"), L"cong hoa xa hoi chu nghia viet nam", L"match 1");
        EqW(matchKey(L"Nơi nhận:"), L"noi nhan", L"match 2");
        EqW(matchKey(L"Độc lập – Tự do – Hạnh phúc"), L"doc lap - tu do - hanh phuc", L"match 3");
    });

    Test(L"Nghị định 30 — nhận diện các khối chính", [] {
        LayoutPlan plan = PlanAdmin({
            L"CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM", L"Độc lập - Tự do - Hạnh phúc", L"Số: 05/QĐ-UBND",
            L"Hà Nội, ngày 05 tháng 01 năm 2026", L"QUYẾT ĐỊNH", L"Về việc ban hành Kế hoạch chuyển đổi số",
            L"Kính gửi: Ủy ban nhân dân thành phố", L"Nội dung đoạn thân bài.", L"TM. ỦY BAN NHÂN DÂN",
            L"Nơi nhận:", L"- Như trên;", L"- Lưu: VT, VP." });
        EqW(JoinKinds(plan), L"quoc-hieu,tieu-ngu,so-ky-hieu,ngay-thang,ten-loai,trich-yeu,kinh-gui,body,quyen-han,noi-nhan,noi-nhan-item,noi-nhan-item", L"admin kinds");
        ParagraphStyle quocHieu = *plan.styles[0];
        True(quocHieu.align == PlanAlign::Center, L"quoc hieu center");
        True(quocHieu.font.bold == true && quocHieu.font.size == 13, L"quoc hieu font");
        ParagraphStyle ngay = *plan.styles[3];
        True(ngay.align == PlanAlign::Center && ngay.font.italic == true && ngay.font.size == 14, L"date style");
        ParagraphStyle body = *plan.styles[7];
        True(body.align == PlanAlign::Justify, L"body justify");
        True(std::abs(body.firstLineIndent - PageLayoutSpec::cm) < 0.01f, L"body indent");
        True(body.lineSpacingRule == 1 && body.spaceAfter == 6 && body.leftIndent == 0, L"body spacing");
        True(plan.styles[9]->font.size == 12 && plan.styles[9]->font.bold == true && plan.styles[9]->font.italic == true, L"noi nhan font");
        True(plan.styles[10]->font.size == 11 && plan.styles[10]->font.bold == false, L"noi nhan item font");
    });

    Test(L"Nghị định 30 — Số, V/v, ngày tháng, tiêu đề không nhầm với thân bài", [] {
        LayoutPlan plan = PlanAdmin({
            L"Số: 12/UBND-VX", L"V/v tổ chức hội nghị", L"Thành phố Hồ Chí Minh, ngày 29 tháng 6 năm 2019",
            L"Tờ trình", L"Về việc xin chủ trương", L"Nội dung nói về ngày 05 tháng 01 năm 2026 trong câu.", L"Kết thúc." });
        EqW(JoinKinds(plan), L"so-ky-hieu,v-v,ngay-thang,body,body,body,body", L"mixed admin kinds");
    });

    Test(L"Nghị định 30 — Kính gửi nhiều nơi và Nơi nhận danh sách", [] {
        LayoutPlan plan = PlanAdmin({
            L"Kính gửi:", L"- Bộ Tài chính;", L"- Bộ Kế hoạch và Đầu tư.", L"Nội dung công văn.",
            L"Nơi nhận:", L"- Như trên;", L"- Lưu: VT, VP." });
        EqW(JoinKinds(plan), L"kinh-gui,kinh-gui-item,kinh-gui-item,body,noi-nhan,noi-nhan-item,noi-nhan-item", L"recipient lists");
    });

    Test(L"Nghị định 30 — phụ lục và ghi chú kèm theo", [] {
        LayoutPlan plan = PlanAdmin({
            L"PHỤ LỤC I", L"DANH MỤC DỰ ÁN ĐẦU TƯ",
            L"(Kèm theo Tờ trình số 05/TTr-UBND ngày 05 tháng 01 năm 2026)",
            L"Nội dung phụ lục.", L"Phụ lục kèm theo hồ sơ gồm nhiều tài liệu.",
            L"Phụ lục II", L"(Kèm theo Tờ trình số 05/TTr-UBND)" });
        EqW(JoinKinds(plan), L"phu-luc,phu-luc-tieu-de,phu-luc-ghi-chu,body,body,phu-luc,phu-luc-ghi-chu", L"appendix");
    });

    Test(L"Nghị định 30 — giữ canh giữa cho đoạn đã canh giữa; bỏ qua bảng", [] {
        std::vector<ParagraphInfo> paras = {
            ParagraphInfo(L"DỰ ÁN ĐẦU TƯ XÂY DỰNG\r", false, true, false),
            ParagraphInfo(L"Một đoạn trong bảng\r", true, false, false),
            ParagraphInfo(L"Nội dung thường\r", false, false, false)
        };
        LayoutPlan plan = planAdmin(paras);
        EqW(plan.styles[0]->kind, L"centered", L"centered kind");
        True(!plan.styles[0]->hasAlign && plan.styles[0]->firstLineIndent == 0, L"keep centered");
        True(plan.styles[1] == nullptr, L"table skipped");
        EqW(plan.styles[2]->kind, L"body", L"body after table");
        True(plan.counts.find(L"ten-loai") == plan.counts.end(), L"not title");
    });

    Test(L"Nghị định 30 — quyền hạn ký các loại", [] {
        const wchar_t* texts[] = { L"TM. ỦY BAN NHÂN DÂN", L"KT. CHỦ TỊCH", L"TL. GIÁM ĐỐC", L"TƯQ. GIÁM ĐỐC", L"Q. GIÁM ĐỐC" };
        for (const wchar_t* text : texts)
            EqW(planAdmin(Paras({ text })).styles[0]->kind, L"quyen-han", text);
    });

    Test(L"Nghị định 30 — bỏ qua đoạn rỗng khi nhận diện trích yếu sau tên loại", [] {
        LayoutPlan plan = PlanAdmin({ L"TỜ TRÌNH", L"", L"Về việc phê duyệt dự án" });
        EqW(JoinKinds(plan), L"ten-loai,body,trich-yeu", L"blank between title and summary");
    });

    Test(L"APA 7 — thân bài, tiêu đề giữ canh lề, mục tài liệu tham khảo thụt treo", [] {
        std::vector<ParagraphInfo> paras = {
            ParagraphInfo(L"Tên đề tài\r", false, true, true),
            ParagraphInfo(L"Đoạn mở đầu.\r", false, false, false),
            ParagraphInfo(L"Đoạn trong bảng.\r", true, false, false),
            ParagraphInfo(L"Tiêu đề cấp 2\r", false, false, true),
            ParagraphInfo(L"TÀI LIỆU THAM KHẢO\r", false, false, false),
            ParagraphInfo(L"Nguyễn, V. A. (2020). Tên sách. Nhà xuất bản.\r", false, false, false),
            ParagraphInfo(L"Smith, J. (2021). Article title. Journal, 12(3), 45–67.\r", false, false, false),
            ParagraphInfo(L"PHỤ LỤC\r", false, false, false),
            ParagraphInfo(L"Nội dung sau phụ lục.\r", false, false, false)
        };
        LayoutPlan plan = planApa(paras);
        EqW(JoinKinds(plan), L"apa-heading,apa-body,NULL,apa-heading,apa-ref-heading,apa-ref-entry,apa-ref-entry,apa-heading,apa-body", L"APA kinds");
        ParagraphStyle body = *plan.styles[1];
        True(body.align == PlanAlign::Left, L"APA body left");
        True(std::abs(body.firstLineIndent - 36.0f) < 0.01f && body.lineSpacingRule == 2 && body.spaceAfter == 0, L"APA body spacing");
        True(!plan.styles[0]->hasAlign && !plan.styles[0]->hasFirstLineIndent, L"APA heading keeps alignment/indent");
        True(plan.styles[4]->align == PlanAlign::Center && plan.styles[4]->font.bold == true, L"ref heading");
        True(plan.styles[5]->align == PlanAlign::Left && plan.styles[5]->firstLineIndent == -36.0f && plan.styles[5]->leftIndent == 36.0f, L"ref entry hanging");
    });

    Test(L"APA 7 — các biến thể tên mục tài liệu tham khảo", [] {
        const wchar_t* headings[] = { L"Tài liệu tham khảo", L"DANH MỤC TÀI LIỆU THAM KHẢO", L"Danh mục tham khảo", L"References", L"REFERENCE LIST" };
        for (const wchar_t* heading : headings)
        {
            LayoutPlan plan = planApa(Paras({ heading, L"Một mục tham khảo." }));
            EqW(plan.styles[0]->kind, L"apa-ref-heading", heading);
            EqW(plan.styles[1]->kind, L"apa-ref-entry", heading);
        }
    });

    Test(L"Nhãn hiển thị cho mọi kind được tạo ra", [] {
        LayoutPlan admin = PlanAdmin({
            L"CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM", L"Độc lập - Tự do - Hạnh phúc", L"Số: 01/QĐ-UBND",
            L"Hà Nội, ngày 01 tháng 01 năm 2026", L"V/v thông báo", L"QUYẾT ĐỊNH", L"Về việc thông báo",
            L"Kính gửi: Các đơn vị", L"- Đơn vị A;", L"Nội dung", L"TM. ỦY BAN NHÂN DÂN", L"Nơi nhận:",
            L"- Như trên;", L"PHỤ LỤC I", L"TÊN PHỤ LỤC", L"(Kèm theo văn bản)" });
        std::vector<ParagraphInfo> apaParas = {
            ParagraphInfo(L"Tiêu đề", false, true, false), ParagraphInfo(L"Nội dung", false, false, false),
            ParagraphInfo(L"TÀI LIỆU THAM KHẢO", false, false, false), ParagraphInfo(L"Một mục", false, false, false)
        };
        LayoutPlan apa = planApa(apaParas);
        auto check = [](const LayoutPlan& plan) {
            for (const auto& style : plan.styles)
            {
                if (!style) continue;
                const wchar_t* label = styleKindLabel(style->kind);
                if (style->kind == L"body" || style->kind == L"centered") continue;
                True(label != nullptr, L"missing label for " + style->kind);
            }
        };
        check(admin);
        check(apa);
    });

    Test(L"Từ điển bảo vệ — giữ nguyên cụm từ, không phân biệt hoa/thường", [] {
        std::vector<std::wstring> terms = { L"ACME & CO", L"eBay & PayPal", L"Works Cited", L"A, B, và C" };
        std::wstring input = L"ACME & CO hợp tác với eBay & PayPal nói \"Works Cited\" – A, B, và C.";
        NormalizeResult r = normalizeText(input, StandardId::General, terms);
        EqW(r.text, L"ACME & CO hợp tác với eBay & PayPal nói “Works Cited” - A, B, và C.", L"protected terms");
        EqI(r.counts.dash, 1, L"dash outside protected terms");
        EqI(r.counts.quote, 2, L"quotes outside protected terms");
        EqI(r.counts.ampersand, 0, L"& inside protected terms not counted");
        EqI(r.counts.commaBeforeVa, 0, L"comma inside protected term not counted");

        NormalizeResult r2 = normalizeText(L"acme & co và ACME & CO", StandardId::General, { L"ACME & CO" });
        EqW(r2.text, L"acme & co và ACME & CO", L"case-insensitive protection");

        NormalizeResult r2b = normalizeText(L"ĐẠI HỌC BÁCH KHOA & X", StandardId::General, { L"Đại học Bách khoa" });
        EqW(r2b.text, L"ĐẠI HỌC BÁCH KHOA và X", L"Vietnamese case-insensitive protection");

        NormalizeResult r3 = normalizeText(L"ACME & CO", StandardId::General);
        EqW(r3.text, L"ACME và CO", L"without protection");
    });

    Test(L"Từ điển bảo vệ — khoảng số APA và cụm chồng nhau được giữ nguyên", [] {
        NormalizeResult r = normalizeText(L"Trang 45-67 và giai đoạn 2020-2025.", StandardId::Apa, { L"2020-2025" });
        EqW(r.text, L"Trang 45–67 và giai đoạn 2020-2025.", L"APA protected range");
        EqI(r.counts.pageRange, 1, L"only unprotected range changes");

        NormalizeResult r2 = normalizeText(L"New York City và \"New York\"", StandardId::Apa, { L"New York", L"York City" });
        EqW(r2.text, L"New York City và “New York”", L"overlap + quotes outside");
    });

    Test(L"Từ điển bảo vệ — đọc/ghi danh sách (bỏ trống, #, trùng)", [] {
        std::wstring text = L"\uFEFF# ghi chú\r\n  ACME & CO  \r\n\r\neBay & PayPal\nacme & co\n# dòng khác\nWorks Cited\r\n";
        std::vector<std::wstring> terms = parseProtectedTerms(text);
        EqI((int)terms.size(), 3, L"term count");
        EqW(terms[0], L"ACME & CO", L"trim term");
        EqW(terms[1], L"eBay & PayPal", L"term 2");
        EqW(terms[2], L"Works Cited", L"term 3");
        EqW(joinProtectedTerms(terms), L"ACME & CO\r\neBay & PayPal\r\nWorks Cited", L"join terms");
        EqI((int)parseProtectedTerms(L"").size(), 0, L"empty term list");
    });

    Test(L"Vùng bỏ qua — planner không áp thể thức cho đoạn bị bỏ qua", [] {
        std::vector<ParagraphInfo> paras = {
            ParagraphInfo(L"Nội dung một", false, false, false),
            ParagraphInfo(L"Nội dung bị bỏ qua", false, false, false, true),
            ParagraphInfo(L"Nội dung hai", false, false, false)
        };
        LayoutPlan admin = planAdmin(paras);
        EqW(JoinKinds(admin), L"body,NULL,body", L"admin skip");
        EqI(admin.counts.at(L"body"), 2, L"admin skip counts");

        std::vector<ParagraphInfo> apaParas = {
            ParagraphInfo(L"Tiêu đề", false, true, false),
            ParagraphInfo(L"Đoạn bị bỏ qua", false, false, false, true),
            ParagraphInfo(L"Nội dung", false, false, false)
        };
        LayoutPlan apa = planApa(apaParas);
        EqW(JoinKinds(apa), L"apa-heading,NULL,apa-body", L"apa skip");
        EqI(apa.counts.at(L"apa-body"), 1, L"apa skip counts");
    });

    Test(L"Preset — ghi/đọc giữ nguyên thiết lập mặc định và danh sách preset", [] {
        PresetStore store;
        store.defaultProfile.standard = StandardChoice::Admin;
        store.defaultProfile.useSelection = true;
        store.defaultProfile.fixText = false;
        store.defaultProfile.applyLayout = true;
        store.defaultProfile.skipYellow = false;
        store.defaultProfile.skipBookmark = true;
        store.defaultProfile.fixHeadersFooters = true;
        Preset p1;
        p1.name = L"Văn bản cơ quan";
        p1.profile.standard = StandardChoice::Admin;
        p1.profile.useSelection = false;
        p1.profile.fixHeadersFooters = true;
        Preset p2;
        p2.name = L"Tiểu luận APA";
        p2.profile.standard = StandardChoice::Apa;
        p2.profile.skipBookmark = false;
        store.presets.push_back(p1);
        store.presets.push_back(p2);

        std::wstring text = serializePresetStore(store);
        PresetStore back = parsePresetStore(text);
        True(back.defaultProfile == store.defaultProfile, L"default roundtrip");
        EqI((int)back.presets.size(), 2, L"preset count");
        EqW(back.presets[0].name, L"Văn bản cơ quan", L"preset 1 name");
        True(back.presets[0].profile == p1.profile, L"preset 1 profile");
        EqW(back.presets[1].name, L"Tiểu luận APA", L"preset 2 name");
        True(back.presets[1].profile == p2.profile, L"preset 2 profile");
    });

    Test(L"Preset — đọc chịu lỗi: bỏ trùng/tên trống, bỏ qua khóa lạ", [] {
        std::wstring text =
            L"\uFEFF# ghi chú\r\n"
            L"[default]\r\nstandard=apa\r\nscope=selection\r\ntext=0\r\nlayout=true\r\nskipYellow=false\r\nfoo=bar\r\n"
            L"[preset]\r\nname=  Văn bản cơ quan  \r\nstandard=admin\r\nscope=document\r\ntext=1\r\n"
            L"[preset]\r\nname=văn bản cơ quan\r\nstandard=general\r\n"
            L"[preset]\r\nname=\r\n"
            L"[preset]\r\nname=Tiểu luận APA\r\nstandard=apa\r\nlayout=0\r\nskipBookmark=off\r\n";
        PresetStore s = parsePresetStore(text);
        True(s.defaultProfile.standard == StandardChoice::Apa && s.defaultProfile.useSelection &&
             !s.defaultProfile.fixText && s.defaultProfile.applyLayout &&
             !s.defaultProfile.skipYellow && s.defaultProfile.skipBookmark, L"default fields");
        EqI((int)s.presets.size(), 2, L"dedupe/empty filtering");
        EqW(s.presets[0].name, L"Văn bản cơ quan", L"trimmed name");
        True(s.presets[0].profile.standard == StandardChoice::Admin, L"preset 0 standard");
        EqW(s.presets[1].name, L"Tiểu luận APA", L"preset 1 name");
        True(s.presets[1].profile.standard == StandardChoice::Apa && s.presets[1].profile.fixText &&
             !s.presets[1].profile.applyLayout && s.presets[1].profile.skipYellow &&
             !s.presets[1].profile.skipBookmark, L"preset 1 fields");
    });

    Test(L"Preset — mặc định nhà máy và khóa chuẩn", [] {
        PresetStore empty = parsePresetStore(L"");
        True(empty.defaultProfile == factoryProfile(), L"empty text -> factory default");
        EqI((int)empty.presets.size(), 0, L"no presets");
        EqW(standardChoiceKey(StandardChoice::General), L"general", L"key general");
        EqW(standardChoiceKey(StandardChoice::Auto), L"auto", L"key auto");
        True(parseStandardChoice(L"ADMIN") == StandardChoice::Admin, L"parse admin");
        True(parseStandardChoice(L"apa") == StandardChoice::Apa, L"parse apa");
        True(parseStandardChoice(L"khác") == StandardChoice::Auto, L"parse unknown -> auto");
    });

    Test(L"Quy tắc tùy chọn V06–V10 — mặc định tắt, không đổi hành vi cũ", [] {
        EqW(normalizeText(L"Anh ấy nói ...  ( xem )  ", StandardId::General).text, L"Anh ấy nói ...  ( xem )  ", L"default off keeps spaces/ellipsis");
        EqW(normalizeText(L"• Mục", StandardId::General).text, L"• Mục", L"default off keeps bullet");
        EqW(normalizeText(L"hoà thuỷ khoẻ", StandardId::General).text, L"hoà thuỷ khoẻ", L"default off keeps tone style");
        EqW(normalizeText(L"ngày 5 tháng 1 năm 2026", StandardId::General).text, L"ngày 5 tháng 1 năm 2026", L"default off keeps dates");
        True(!factoryProfile().rules.any(), L"factory rules off");
        RuleOptions rules;
        EqW(normalizeText(L"x  ...", StandardId::General, {}, rules).text, L"x  ...", L"explicit default rules off");
    });

    Test(L"V06 — bỏ khoảng trắng thừa trước dấu câu, trong ngoặc, nhiều space, cuối đoạn", [] {
        int n = 0;
        EqW(normalizeSpaces(L"Anh  ấy  nói .  ( xem )  ", n), L"Anh ấy nói. (xem)", L"combined spaces");
        EqI(n, 7, L"combined spaces count");
        EqW(normalizeSpaces(L"abc   ", n), L"abc", L"trailing");
        EqI(n, 1, L"trailing count");
        EqW(normalizeSpaces(L"   Mục  một", n), L"   Mục một", L"preserve leading indent");
        EqI(n, 1, L"indent count");
        EqW(normalizeSpaces(L"a , b ; c : d ! e ? f … g", n), L"a, b; c: d! e? f… g", L"before punctuation");
        EqI(n, 6, L"before punctuation count");
        EqW(normalizeSpaces(L"(  a  ) [ b ]", n), L"(a) [b]", L"brackets");
        EqI(n, 4, L"brackets count");
        EqW(normalizeSpaces(L"(a)  b\t\tc", n), L"(a) b c", L"tab run collapse");
        EqI(n, 2, L"tab run count");
        EqW(normalizeSpaces(L"abc", n), L"abc", L"unchanged");
        EqI(n, 0, L"unchanged count");

        RuleOptions o;
        o.v06Spaces = true;
        NormalizeResult r = normalizeText(L"ACME  & CO  x .", StandardId::General, { L"ACME  & CO" }, o);
        EqW(r.text, L"ACME  & CO x.", L"protected term spaces kept");
        EqI(r.counts.spaces, 2, L"spaces outside protected");
    });

    Test(L"V07 — dấu ba chấm ... → …", [] {
        int n = 0;
        EqW(normalizeEllipsis(L"......", n), L"……", L"two ellipses");
        EqI(n, 2, L"ellipsis count");
        EqW(normalizeEllipsis(L"a.. b", n), L"a.. b", L"two dots unchanged");
        EqI(n, 0, L"two dots count");
        RuleOptions o;
        o.v07Ellipsis = true;
        NormalizeResult r = normalizeText(L"Chờ chút ... rồi đi....", StandardId::General, {}, o);
        EqW(r.text, L"Chờ chút … rồi đi….", L"ellipsis in text");
        EqI(r.counts.ellipsis, 2, L"ellipsis text count");
        NormalizeResult again = normalizeText(r.text, StandardId::General, {}, o);
        EqW(again.text, r.text, L"ellipsis idempotent");
        EqI(again.counts.ellipsis, 0, L"ellipsis idempotent count");
    });

    Test(L"V08 — gạch đầu dòng •, ▪, + → -", [] {
        RuleOptions o;
        o.v08Bullets = true;
        NormalizeResult r = normalizeText(L"• Một\n▪ Hai\n+ Ba\n  • Bốn\n+84 123\nA + B\n+Mục\n+5", StandardId::General, {}, o);
        EqW(r.text, L"- Một\n- Hai\n- Ba\n  - Bốn\n+84 123\nA + B\n-Mục\n+5", L"bullets");
        EqI(r.counts.bullet, 5, L"bullet count");
        NormalizeResult again = normalizeText(r.text, StandardId::General, {}, o);
        EqW(again.text, r.text, L"bullets idempotent");
        EqI(again.counts.bullet, 0, L"bullets idempotent count");
    });

    Test(L"V09 — vị trí dấu thanh kiểu cũ (hoà, thuỷ, khoẻ) ↔ kiểu mới (hòa, thủy, khỏe)", [] {
        RuleOptions newS;
        newS.v09Tone = ToneStyle::New;
        RuleOptions oldS;
        oldS.v09Tone = ToneStyle::Old;
        NormalizeResult r = normalizeText(L"hoà thuỷ khoẻ thoả", StandardId::General, {}, newS);
        EqW(r.text, L"hòa thủy khỏe thỏa", L"old to new");
        EqI(r.counts.tone, 4, L"old to new count");
        NormalizeResult back = normalizeText(r.text, StandardId::General, {}, oldS);
        EqW(back.text, L"hoà thuỷ khoẻ thoả", L"new to old roundtrip");
        EqI(back.counts.tone, 4, L"new to old count");
        EqW(normalizeText(L"HOÀ THUỶ KHOẺ", StandardId::General, {}, newS).text, L"HÒA THỦY KHỎE", L"uppercase to new");
        EqW(normalizeText(L"HÒA THỦY KHỎE", StandardId::General, {}, oldS).text, L"HOÀ THUỶ KHOẺ", L"uppercase to old");
        EqW(normalizeText(L"quý quỳ quỷ quỹ quỵ", StandardId::General, {}, newS).text, L"quý quỳ quỷ quỹ quỵ", L"qu unchanged (new)");
        EqW(normalizeText(L"quý quỳ quỷ quỹ quỵ", StandardId::General, {}, oldS).text, L"quý quỳ quỷ quỹ quỵ", L"qu unchanged (old)");
        NormalizeResult closed = normalizeText(L"hoàn toàn, tuỳ ý, quỳ gối", StandardId::General, {}, newS);
        EqW(closed.text, L"hoàn toàn, tùy ý, quỳ gối", L"closed syllable untouched, open uy changed");
        EqI(closed.counts.tone, 1, L"closed syllable count");
        NormalizeResult prot = normalizeText(L"Hoà và hoà", StandardId::General, { L"Hoà và" }, newS);
        EqW(prot.text, L"Hoà và hòa", L"protected tone word kept");
        EqI(prot.counts.tone, 1, L"protected tone count");
        NormalizeResult again = normalizeText(r.text, StandardId::General, {}, newS);
        EqW(again.text, r.text, L"tone idempotent");
        EqI(again.counts.tone, 0, L"tone idempotent count");
    });

    Test(L"V10 — ngày tháng NĐ 30: ngày 5 tháng 1 năm 2026 → ngày 05 tháng 01 năm 2026", [] {
        RuleOptions o;
        o.v10Dates = true;
        NormalizeResult r = normalizeText(L"Hà Nội, ngày 5 tháng 1 năm 2026.", StandardId::General, {}, o);
        EqW(r.text, L"Hà Nội, ngày 05 tháng 01 năm 2026.", L"date pad");
        EqI(r.counts.date, 2, L"date pad count");
        NormalizeResult r2 = normalizeText(L"Ngày 05 tháng 12 năm 2026", StandardId::General, {}, o);
        EqW(r2.text, L"Ngày 05 tháng 12 năm 2026", L"already padded");
        EqI(r2.counts.date, 0, L"already padded count");
        NormalizeResult r3 = normalizeText(L"ngày 9 tháng 4 năm 2025", StandardId::General, {}, o);
        EqW(r3.text, L"ngày 09 tháng 04 năm 2025", L"single digits");
        EqI(r3.counts.date, 2, L"single digits count");
        EqW(normalizeText(L"Ngày 5 Tháng 1 Năm 2026", StandardId::General, {}, o).text, L"Ngày 05 Tháng 01 Năm 2026", L"mixed case keywords");
        EqW(normalizeText(L"ngày 35 tháng 13 năm 2026", StandardId::General, {}, o).text, L"ngày 35 tháng 13 năm 2026", L"invalid values unchanged");
        EqW(normalizeText(L"ngày 5 tháng 1 năm 26", StandardId::General, {}, o).text, L"ngày 5 tháng 1 năm 26", L"2-digit year unchanged");
        EqW(normalizeText(L"ngày 5 tháng 1", StandardId::General, {}, o).text, L"ngày 5 tháng 1", L"missing year unchanged");
        EqW(normalizeText(L"ngày 5 tháng 1 năm 2026 và ngày 31 tháng 12 năm 2027", StandardId::General, {}, o).text,
            L"ngày 05 tháng 01 năm 2026 và ngày 31 tháng 12 năm 2027", L"two dates");
        NormalizeResult again = normalizeText(r.text, StandardId::General, {}, o);
        EqW(again.text, r.text, L"dates idempotent");
        EqI(again.counts.date, 0, L"dates idempotent count");
    });

    Test(L"Quy tắc tùy chọn — kết hợp V06–V10, APA, bảo vệ từ điển & idempotent", [] {
        RuleOptions all;
        all.v06Spaces = true;
        all.v07Ellipsis = true;
        all.v08Bullets = true;
        all.v09Tone = ToneStyle::New;
        all.v10Dates = true;
        NormalizeResult r = normalizeText(L"•  \"hoà\" ...  ngày 5 tháng 1 năm 2026  ", StandardId::Apa, {}, all);
        EqW(r.text, L"- “hòa”… ngày 05 tháng 01 năm 2026", L"combined on APA");
        EqI(r.counts.quote, 2, L"combined quotes");
        EqI(r.counts.ellipsis, 1, L"combined ellipsis");
        EqI(r.counts.bullet, 1, L"combined bullet");
        EqI(r.counts.tone, 1, L"combined tone");
        EqI(r.counts.date, 2, L"combined date");
        EqI(r.counts.spaces, 4, L"combined spaces");
        NormalizeResult again = normalizeText(r.text, StandardId::Apa, {}, all);
        EqW(again.text, r.text, L"combined idempotent");
        EqI(again.counts.total(), 0, L"combined idempotent count");

        NormalizeResult prot = normalizeText(L"ACME ...  ngày 5 tháng 1 năm 2026", StandardId::General, { L"ACME ..." }, all);
        EqW(prot.text, L"ACME ... ngày 05 tháng 01 năm 2026", L"protected ellipsis kept, date padded");
        EqI(prot.counts.ellipsis, 0, L"protected ellipsis count");
        EqI(prot.counts.date, 2, L"protected date count");
        EqI(prot.counts.spaces, 1, L"protected spaces count");

        RuleOptions dateAndSpace;
        dateAndSpace.v06Spaces = true;
        dateAndSpace.v10Dates = true;
        EqW(normalizeText(L"ngày  5  tháng  1  năm  2026", StandardId::General, {}, dateAndSpace).text,
            L"ngày 05 tháng 01 năm 2026", L"dates with repeated spaces");
        EqW(normalizeBlock(L"• Một ... \r\n+  Hai  ngày 5 tháng 1 năm 2026", StandardId::General, {}, all).text,
            L"- Một…\n- Hai ngày 05 tháng 01 năm 2026", L"normalizeBlock with rules");
    });

    Test(L"Preset — quy tắc tùy chọn V06–V10 roundtrip và tương thích presets.txt cũ", [] {
        PresetStore store;
        store.defaultProfile.rules.v06Spaces = true;
        store.defaultProfile.rules.v07Ellipsis = true;
        store.defaultProfile.rules.v08Bullets = true;
        store.defaultProfile.rules.v09Tone = ToneStyle::Old;
        store.defaultProfile.rules.v10Dates = true;
        store.defaultProfile.fixHeadersFooters = true;
        Preset p;
        p.name = L"Kiểu mới";
        p.profile.rules.v07Ellipsis = true;
        p.profile.rules.v09Tone = ToneStyle::New;
        p.profile.fixHeadersFooters = true;
        store.presets.push_back(p);

        std::wstring text = serializePresetStore(store);
        True(text.find(L"v06Spaces=1") != std::wstring::npos, L"serialize v06Spaces");
        True(text.find(L"v09Tone=old") != std::wstring::npos, L"serialize v09Tone");
        True(text.find(L"v09Tone=new") != std::wstring::npos, L"serialize preset v09Tone");
        True(text.find(L"v10Dates=1") != std::wstring::npos, L"serialize v10Dates");
        True(text.find(L"headersFooters=1") != std::wstring::npos, L"serialize headersFooters");
        PresetStore back = parsePresetStore(text);
        True(back.defaultProfile == store.defaultProfile, L"rules default roundtrip");
        True(back.defaultProfile.fixHeadersFooters, L"headersFooters default roundtrip");
        True(back.presets[0].profile.fixHeadersFooters, L"headersFooters preset roundtrip");
        EqI((int)back.presets.size(), 1, L"rules preset count");
        True(back.presets[0].profile == p.profile, L"rules preset roundtrip");

        PresetStore legacy = parsePresetStore(L"[default]\r\nstandard=admin\r\ntext=1\r\n[preset]\r\nname=Cũ\r\nstandard=general\r\n");
        True(!legacy.defaultProfile.rules.any(), L"legacy default rules off");
        True(!legacy.defaultProfile.fixHeadersFooters, L"legacy headersFooters off");
        True(legacy.defaultProfile.rules.v09Tone == ToneStyle::Keep, L"legacy tone keep");
        True(!legacy.presets[0].profile.rules.any(), L"legacy preset rules off");
        PresetStore parsed = parsePresetStore(L"[default]\r\nheadersFooters=yes\r\nv06Spaces=yes\r\nv07Ellipsis=on\r\nv08Bullets=1\r\nv09Tone=NEW\r\nv10Dates=true\r\n");
        True(parsed.defaultProfile.fixHeadersFooters, L"parse headersFooters");
        True(parsed.defaultProfile.rules.v06Spaces && parsed.defaultProfile.rules.v07Ellipsis &&
             parsed.defaultProfile.rules.v08Bullets && parsed.defaultProfile.rules.v10Dates &&
             parsed.defaultProfile.rules.v09Tone == ToneStyle::New, L"parse bool/tone variants");
        EqW(toneStyleKey(ToneStyle::Old), L"old", L"toneStyleKey old");
        EqW(toneStyleKey(ToneStyle::Keep), L"keep", L"toneStyleKey keep");
        True(parseToneStyle(L"kiểu cũ") == ToneStyle::Old, L"parseToneStyle vi old");
        True(parseToneStyle(L"kiểu mới") == ToneStyle::New, L"parseToneStyle vi new");
        True(parseToneStyle(L"khác") == ToneStyle::Keep, L"parseToneStyle unknown");
    });

    Test(L"Preset — tùy chọn chèn thêm số trang khi đầu/chân trang đã có nội dung", [] {
        True(!factoryProfile().addPageNumberWhenHeaderNotEmpty, L"add page number option default off");
        PresetStore store;
        store.defaultProfile.addPageNumberWhenHeaderNotEmpty = true;
        Preset p;
        p.name = L"Giữ đầu trang";
        p.profile.addPageNumberWhenHeaderNotEmpty = true;
        p.profile.addPageNumberWhenHeaderNotEmpty = true;
        store.presets.push_back(p);
        std::wstring text = serializePresetStore(store);
        True(text.find(L"addPageNumberWhenHeaderNotEmpty=1") != std::wstring::npos, L"serialize add page number option");
        PresetStore back = parsePresetStore(text);
        True(back.defaultProfile.addPageNumberWhenHeaderNotEmpty, L"default add page number roundtrip");
        True(back.presets.size() == 1 && back.presets[0].profile.addPageNumberWhenHeaderNotEmpty, L"preset add page number roundtrip");
        True(back.defaultProfile == store.defaultProfile, L"profile equality includes add page number option");
        PresetStore legacy = parsePresetStore(L"[default]\r\nheadersFooters=1\r\n");
        True(!legacy.defaultProfile.addPageNumberWhenHeaderNotEmpty, L"legacy add page number off");
        PresetStore parsed = parsePresetStore(L"[default]\r\naddPageNumberWhenHeaderNotEmpty=yes\r\n");
        True(parsed.defaultProfile.addPageNumberWhenHeaderNotEmpty, L"parse add page number bool");
        Profile a = factoryProfile();
        Profile b = factoryProfile();
        b.addPageNumberWhenHeaderNotEmpty = true;
        True(a != b, L"profile inequality detects add page number option");
    });

    Test(L"Thể thức riêng — preset roundtrip, chuẩn custom & tương thích presets.txt cũ", [] {
        True(standardChoiceKey(StandardChoice::Custom) == std::wstring(L"custom"), L"key custom");
        True(parseStandardChoice(L"CUSTOM") == StandardChoice::Custom, L"parse custom upper");
        True(parseStandardChoice(L"tùy chỉnh") == StandardChoice::Custom, L"parse custom vi");
        True(parseStandardChoice(L"thể thức riêng") == StandardChoice::Custom, L"parse custom vi 2");
        True(parseStandardChoice(L"khác") == StandardChoice::Auto, L"parse unknown still auto");

        PresetStore store;
        CustomLayout& d = store.defaultProfile.custom;
        d.pageWidthCm = 21.59f; d.pageHeightCm = 27.94f;
        d.marginTopCm = 1.9f; d.marginBottomCm = 1.8f; d.marginLeftCm = 2.5f; d.marginRightCm = 2.5f;
        d.headerDistanceCm = 1.1f; d.footerDistanceCm = 1.2f;
        d.fontName = L"Times New Roman"; d.fontSize = 13.0f;
        d.lineSpacing = 1.15f; d.firstLineIndentCm = 0.75f; d.align = PlanAlign::Justify;
        d.spaceBeforePt = 3.0f; d.spaceAfterPt = 9.0f;
        d.pageNumber = PageNumberPlace::HeaderRight; d.hideFirstPage = true;
        store.defaultProfile.standard = StandardChoice::Custom;

        Preset uni;
        uni.name = L"Đại học X";
        uni.profile.standard = StandardChoice::Custom;
        uni.profile.fixText = true;
        uni.profile.applyLayout = true;
        CustomLayout& u = uni.profile.custom;
        u.pageWidthCm = 29.7f; u.pageHeightCm = 21.0f;
        u.marginTopCm = 2.0f; u.marginBottomCm = 2.0f; u.marginLeftCm = 3.5f; u.marginRightCm = 2.0f;
        u.fontName = L"Arial"; u.fontSize = 12.5f; u.lineSpacing = 1.5f;
        u.firstLineIndentCm = -1.27f; u.align = PlanAlign::Left; u.spaceBeforePt = 0.0f; u.spaceAfterPt = 6.0f;
        u.pageNumber = PageNumberPlace::FooterRight; u.hideFirstPage = false;
        Preset agency;
        agency.name = L"Cơ quan Y";
        agency.profile.standard = StandardChoice::Custom;
        agency.profile.custom.fontName = L"Times New Roman";
        agency.profile.custom.pageNumber = PageNumberPlace::None;
        store.presets.push_back(uni);
        store.presets.push_back(agency);

        std::wstring text = serializePresetStore(store);
        True(text.find(L"standard=custom") != std::wstring::npos, L"serialize standard=custom");
        True(text.find(L"customPageWidth=29.7") != std::wstring::npos, L"serialize width");
        True(text.find(L"customPageHeight=21") != std::wstring::npos, L"serialize height");
        True(text.find(L"customMarginTop=1.9") != std::wstring::npos, L"serialize margin");
        True(text.find(L"customFont=Arial") != std::wstring::npos, L"serialize font");
        True(text.find(L"customFontSize=12.5") != std::wstring::npos, L"serialize font size");
        True(text.find(L"customLineSpacing=1.15") != std::wstring::npos, L"serialize line spacing");
        True(text.find(L"customFirstLineIndent=-1.27") != std::wstring::npos, L"serialize negative indent");
        True(text.find(L"customAlign=left") != std::wstring::npos, L"serialize align");
        True(text.find(L"customPageNumber=footer-right") != std::wstring::npos, L"serialize page number");
        True(text.find(L"customHideFirstPage=1") != std::wstring::npos, L"serialize hide first");

        PresetStore back = parsePresetStore(text);
        EqI((int)back.presets.size(), 2, L"custom preset count");
        True(back.defaultProfile == store.defaultProfile, L"custom default roundtrip");
        True(back.defaultProfile.standard == StandardChoice::Custom, L"custom default standard");
        EqW(back.presets[0].name, L"Đại học X", L"custom preset 1 name");
        EqW(back.presets[1].name, L"Cơ quan Y", L"custom preset 2 name");
        True(back.presets[0].profile == uni.profile, L"custom preset 1 roundtrip");
        True(back.presets[1].profile == agency.profile, L"custom preset 2 roundtrip");
        True(back.presets[0].profile.custom.pageNumber == PageNumberPlace::FooterRight &&
             !back.presets[0].profile.custom.hideFirstPage, L"preset 1 page number fields");
        True(back.presets[1].profile.custom.pageNumber == PageNumberPlace::None, L"preset 2 no page number");

        // presets.txt cũ (không có khóa custom*) -> CustomLayout mặc định.
        PresetStore legacy = parsePresetStore(L"[default]\r\nstandard=admin\r\n[preset]\r\nname=Cũ\r\nstandard=custom\r\nlayout=1\r\n");
        True(legacy.defaultProfile.custom == CustomLayout(), L"legacy default custom layout default");
        True(legacy.presets[0].profile.custom == CustomLayout(), L"legacy preset custom layout default");
        True(legacy.presets[0].profile.standard == StandardChoice::Custom, L"legacy preset standard custom");

        // Chấp nhận dấu phẩy thập phân; giá trị sai/ngoài khoảng bị kẹp hoặc giữ mặc định.
        PresetStore parsed = parsePresetStore(
            L"[default]\r\nstandard=custom\r\ncustomPageWidth=999\r\ncustomPageHeight=abc\r\n"
            L"customMarginTop=2,5\r\ncustomMarginLeft=-3\r\ncustomFont=\r\ncustomFontSize=4\r\n"
            L"customLineSpacing=99\r\ncustomFirstLineIndent=-9\r\ncustomAlign=weird\r\n"
            L"customSpaceAfter=12,25\r\ncustomPageNumber=bogus\r\ncustomHideFirstPage=yes\r\n");
        const CustomLayout& pc = parsed.defaultProfile.custom;
        True(fabs(pc.pageWidthCm - 60.0f) < 0.001f, L"clamp width");
        True(fabs(pc.pageHeightCm - 29.7f) < 0.001f, L"invalid height keeps default");
        True(fabs(pc.marginTopCm - 2.5f) < 0.001f, L"comma decimal margin");
        True(fabs(pc.marginLeftCm - 0.0f) < 0.001f, L"clamp negative margin");
        EqW(pc.fontName, L"Times New Roman", L"empty font fallback");
        True(fabs(pc.fontSize - 6.0f) < 0.001f, L"clamp font size");
        True(fabs(pc.lineSpacing - 5.0f) < 0.001f, L"clamp line spacing");
        True(fabs(pc.firstLineIndentCm - (-5.0f)) < 0.001f, L"clamp negative indent");
        True(pc.align == PlanAlign::Justify, L"invalid align keeps default");
        True(fabs(pc.spaceAfterPt - 12.25f) < 0.001f, L"comma decimal spacing");
        True(pc.pageNumber == PageNumberPlace::FooterCenter, L"invalid page number keeps default");
        True(pc.hideFirstPage, L"parse hide first yes");
        EqI((int)factoryProfile().standard, (int)StandardChoice::Auto, L"factory standard auto");
        True(factoryProfile().custom == CustomLayout(), L"factory custom layout default");
    });

    Test(L"Thể thức riêng — planCustom & PageLayoutSpec::fromCustom", [] {
        auto para = [](const wchar_t* text, bool table, bool centered, bool skipped) {
            return ParagraphInfo(text, table, centered, false, skipped);
        };
        std::vector<ParagraphInfo> paras = {
            para(L"Mở đầu", false, false, false),
            para(L"TIÊU ĐỀ", false, true, false),
            para(L"Ô bảng", true, false, false),
            para(L"Bỏ qua", false, false, true),
            para(L"Thân bài", false, false, false)
        };

        CustomLayout c;
        c.align = PlanAlign::Right;
        c.firstLineIndentCm = 1.5f;
        c.lineSpacing = 1.15f;
        c.spaceBeforePt = 3.0f;
        c.spaceAfterPt = 9.0f;
        LayoutPlan plan = planCustom(paras, c);
        EqI((int)plan.styles.size(), 5, L"custom styles count");
        True(plan.styles[0] != nullptr && plan.styles[0]->kind == L"body", L"custom body style kind");
        True(plan.styles[0]->hasAlign && plan.styles[0]->align == PlanAlign::Right, L"custom body align");
        True(plan.styles[0]->hasFirstLineIndent && fabs(plan.styles[0]->firstLineIndent - 1.5f * PageLayoutSpec::cm) < 0.01f, L"custom body indent");
        True(plan.styles[0]->hasLineSpacingRule && plan.styles[0]->lineSpacingRule == 5 && plan.styles[0]->hasLineSpacing &&
             fabs(plan.styles[0]->lineSpacing - 13.8f) < 0.01f, L"custom multiple line spacing 1.15");
        True(fabs(plan.styles[0]->spaceBefore - 3.0f) < 0.001f && fabs(plan.styles[0]->spaceAfter - 9.0f) < 0.001f, L"custom paragraph spacing");
        True(plan.styles[1] != nullptr && plan.styles[1]->kind == L"centered" && plan.styles[1]->align == PlanAlign::Center &&
             plan.styles[1]->firstLineIndent == 0.0f, L"custom centered paragraph keeps center, no indent");
        True(plan.styles[2] == nullptr, L"custom table paragraph skipped");
        True(plan.styles[3] == nullptr, L"custom skipped paragraph null");
        True(plan.styles[4] != nullptr && plan.styles[4]->kind == L"body" && plan.styles[4]->align == PlanAlign::Right, L"custom last body");
        EqI(plan.counts.at(L"body"), 2, L"custom body count");
        EqI(plan.counts.at(L"centered"), 1, L"custom centered count");
        EqI((int)plan.notes.size(), 2, L"custom notes count");

        // Các mức giãn dòng phổ biến dùng đúng LineSpacingRule của Word; 2.0 -> đôi, 1.0 -> đơn.
        c.lineSpacing = 1.5f;
        LayoutPlan p15 = planCustom({ paras[0] }, c);
        True(p15.styles[0]->lineSpacingRule == 1 && !p15.styles[0]->hasLineSpacing, L"custom line spacing 1.5 rule");
        c.lineSpacing = 2.0f;
        LayoutPlan p20 = planCustom({ paras[0] }, c);
        True(p20.styles[0]->lineSpacingRule == 2 && !p20.styles[0]->hasLineSpacing, L"custom line spacing 2.0 rule");
        c.lineSpacing = 1.0f;
        LayoutPlan p10 = planCustom({ paras[0] }, c);
        True(p10.styles[0]->lineSpacingRule == 0 && !p10.styles[0]->hasLineSpacing, L"custom line spacing 1.0 rule");

        // PageLayoutSpec::fromCustom: đổi đơn vị cm -> pt, vị trí số trang, khổ ngang, ẩn trang đầu.
        CustomLayout pageSpec;
        pageSpec.pageWidthCm = 29.7f; pageSpec.pageHeightCm = 21.0f;
        pageSpec.marginTopCm = 1.5f; pageSpec.marginBottomCm = 1.6f; pageSpec.marginLeftCm = 2.0f; pageSpec.marginRightCm = 2.1f;
        pageSpec.headerDistanceCm = 0.8f; pageSpec.footerDistanceCm = 0.9f;
        pageSpec.fontName = L"Arial"; pageSpec.fontSize = 13.0f;
        pageSpec.pageNumber = PageNumberPlace::FooterRight; pageSpec.hideFirstPage = true;
        PageLayoutSpec ps = PageLayoutSpec::fromCustom(pageSpec);
        const float cm = PageLayoutSpec::cm;
        True(fabs(ps.pageWidth - 29.7f * cm) < 0.01f && fabs(ps.pageHeight - 21.0f * cm) < 0.01f, L"custom page dimensions");
        True(fabs(ps.topMargin - 1.5f * cm) < 0.01f && fabs(ps.bottomMargin - 1.6f * cm) < 0.01f &&
             fabs(ps.leftMargin - 2.0f * cm) < 0.01f && fabs(ps.rightMargin - 2.1f * cm) < 0.01f, L"custom margins");
        True(fabs(ps.headerDistance - 0.8f * cm) < 0.01f && fabs(ps.footerDistance - 0.9f * cm) < 0.01f, L"custom header/footer distance");
        EqW(ps.fontName, L"Arial", L"custom page font");
        True(fabs(ps.fontSize - 13.0f) < 0.001f, L"custom page font size");
        True(ps.pageNumber.enabled && ps.pageNumber.inFooter && ps.pageNumber.align == PlanAlign::Right &&
             ps.pageNumber.hideFirstPage && fabs(ps.pageNumber.fontSize - 13.0f) < 0.001f, L"custom footer right page number");
        pageSpec.pageNumber = PageNumberPlace::HeaderLeft;
        PageLayoutSpec ph = PageLayoutSpec::fromCustom(pageSpec);
        True(ph.pageNumber.enabled && !ph.pageNumber.inFooter && ph.pageNumber.align == PlanAlign::Left, L"custom header left page number");
        pageSpec.pageNumber = PageNumberPlace::None;
        PageLayoutSpec pn = PageLayoutSpec::fromCustom(pageSpec);
        True(!pn.pageNumber.enabled, L"custom no page number");

        // StandardId::Custom dùng quy tắc ký tự của Quy định chung (không phải APA).
        NormalizeResult nr = normalizeText(L"Anh & em \"nói\" 45-67 – hết.", StandardId::Custom);
        EqW(nr.text, L"Anh và em “nói” 45-67 - hết.", L"custom text rules = General");
        True(standardHasLayout(StandardId::Custom) && standardHasLayout(StandardId::Admin) &&
             standardHasLayout(StandardId::Apa) && !standardHasLayout(StandardId::General), L"standardHasLayout");
        True(std::wstring(shortStandardLabel(StandardId::Custom)) == L"Thể thức riêng", L"custom short label");
    });

    Test(L"Trợ lý APA 7 — gợi ý dòng tiêu đề & cấp Heading 1–5", [] {
        std::vector<ParagraphInfo> paras;
        paras.push_back(ParagraphInfo(L"TRƯỜNG ĐẠI HỌC X", false, true, true));                 // 0: canh giữa -> cấp 1
        paras.push_back(ParagraphInfo(L"1. Giới thiệu", false, false, false));                 // 1: số cấp 1 -> cấp 1
        paras.push_back(ParagraphInfo(L"1.1. Bối cảnh nghiên cứu", false, false, false));       // 2: số cấp 2 -> cấp 2
        paras.push_back(ParagraphInfo(L"1.1.1 Câu hỏi nghiên cứu", false, false, false));       // 3: số cấp 3 -> cấp 3
        paras.push_back(ParagraphInfo(L"Phương pháp nghiên cứu", false, false, true));          // 4: từ khóa -> cấp 1
        paras.push_back(ParagraphInfo(L"Mô tả mẫu nghiên cứu", false, false, true));            // 5: in đậm -> cấp 2
        paras.push_back(ParagraphInfo(L"Kiểm định giả thuyết", false, false, false, false, true)); // 6: nghiêng -> cấp 3
        paras.push_back(ParagraphInfo(L"Đây là câu văn bình thường.", false, false, false));    // 7: có dấu chấm -> bỏ
        paras.push_back(ParagraphInfo(L"Một dòng trong bảng", true, false, true));              // 8: bảng -> bỏ
        paras.push_back(ParagraphInfo(L"Đoạn bị bỏ qua", false, false, true, true));           // 9: bỏ qua -> bỏ
        paras.push_back(ParagraphInfo(L"KẾT LUẬN", false, false, false));                       // 10: in hoa -> cấp 1
        paras.push_back(ParagraphInfo(L"3.2 Kết quả khảo sát", false, false, false));           // 11: số cấp 2 -> cấp 2
        paras.push_back(ParagraphInfo(L"4.1.2.1 Chi tiết kỹ thuật", false, false, false));      // 12: số cấp 4 -> cấp 4
        paras.push_back(ParagraphInfo(L"4.1.2.1.1 Mức 5", false, false, false));                // 13: số cấp 5 -> cấp 5
        paras.push_back(ParagraphInfo(L"- Gạch đầu dòng", false, false, true));                 // 14: gạch đầu dòng -> bỏ
        std::vector<ApaHeadingCandidate> cands = suggestApaHeadings(paras);
        EqI((int)cands.size(), 11, L"heading candidate count");
        if (cands.size() == 11)
        {
            EqI(cands[0].paragraphIndex, 0, L"heading idx 0"); EqI(cands[0].suggestedLevel, 1, L"heading centered -> 1");
            EqI(cands[1].paragraphIndex, 1, L"heading idx 1"); EqI(cands[1].suggestedLevel, 1, L"heading 1. -> 1");
            EqI(cands[2].paragraphIndex, 2, L"heading idx 2"); EqI(cands[2].suggestedLevel, 2, L"heading 1.1 -> 2");
            EqI(cands[3].paragraphIndex, 3, L"heading idx 3"); EqI(cands[3].suggestedLevel, 3, L"heading 1.1.1 -> 3");
            EqI(cands[4].paragraphIndex, 4, L"heading idx 4"); EqI(cands[4].suggestedLevel, 1, L"heading keyword -> 1");
            EqI(cands[5].paragraphIndex, 5, L"heading idx 5"); EqI(cands[5].suggestedLevel, 2, L"heading bold -> 2");
            EqI(cands[6].paragraphIndex, 6, L"heading idx 6"); EqI(cands[6].suggestedLevel, 3, L"heading italic -> 3");
            EqI(cands[7].paragraphIndex, 10, L"heading idx 10"); EqI(cands[7].suggestedLevel, 1, L"heading caps -> 1");
            EqI(cands[8].paragraphIndex, 11, L"heading idx 11"); EqI(cands[8].suggestedLevel, 2, L"heading 3.2 -> 2");
            EqI(cands[9].paragraphIndex, 12, L"heading idx 12"); EqI(cands[9].suggestedLevel, 4, L"heading depth 4");
            EqI(cands[10].paragraphIndex, 13, L"heading idx 13"); EqI(cands[10].suggestedLevel, 5, L"heading depth 5");
            EqW(cands[2].text, L"1.1. Bối cảnh nghiên cứu", L"heading text kept");
            True(cands[5].bold && !cands[5].centered, L"heading flags");
            True(cands[6].italic && !cands[6].bold, L"heading italic flag");
        }
        std::vector<ApaHeadingCandidate> none = suggestApaHeadings({ ParagraphInfo(L"Câu bình thường.", false, false, false) });
        EqI((int)none.size(), 0, L"no heading candidates for normal sentence");
    });

    Test(L"Trợ lý APA 7 — kiểm tra danh mục tham khảo: ABC & đối chiếu trích dẫn (chỉ báo cáo)", [] {
        True(isApaReferenceHeading(L"TÀI LIỆU THAM KHẢO:"), L"ref heading vi");
        True(isApaReferenceHeading(L"  References  "), L"ref heading en");
        True(!isApaReferenceHeading(L"Tài liệu tham khảo mở rộng"), L"ref heading needs exact name");
        EqW(apaSortKey(L"  Đặng, Văn B."), L"dang van b", L"sort key folds diacritics");
        EqW(apaSortKey(L"Smith & Jones"), L"smith jones", L"sort key drops &");

        std::vector<std::wstring> paras = {
            L"Giới thiệu",                                                                                   // 0
            L"Mở đầu. Theo Smith (2020), nghiên cứu này cho thấy (Nguyễn Văn A, 2020; Trần Thị B, 2019).",   // 1
            L"Smith et al. (2021) và Jones & Lee (2018) cho rằng dữ liệu mới hơn (Smith, 2019) và (Brown, 2023).", // 2
            L"Tài liệu tham khảo",                                                                           // 3
            L"Trần Thị B. (2019). Tên sách. Nhà xuất bản.",                                                  // 4
            L"Smith, J. (2020). Article title. Journal, 12(3), 45-67.",                                      // 5
            L"Nguyễn Văn A. (2020). Tên sách. Nhà xuất bản.",                                                // 6
            L"Jones, K., & Lee, M. (2018). Report title. Publisher.",                                        // 7
            L"Không được trích dẫn, Z. (2022). Unused work. Publisher.",                                     // 8
            L"Phụ lục",                                                                                      // 9
            L"Nội dung sau phụ lục (Smith, 2020) không được quét."                                           // 10
        };
        ApaReferenceCheck r = checkApaReferences(paras);
        EqI(r.headingIndex, 3, L"ref heading index");
        EqI((int)r.entries.size(), 5, L"ref entries count (appendix excluded)");
        if (r.entries.size() == 5)
        {
            EqW(r.entries[0].author, L"Trần Thị B", L"entry 0 author");
            EqW(r.entries[0].authorKey, L"tran thi b", L"entry 0 key");
            EqI(r.entries[0].year, 2019, L"entry 0 year");
            EqW(r.entries[1].author, L"Smith", L"entry 1 author (before comma)");
            EqI(r.entries[1].year, 2020, L"entry 1 year");
            EqW(r.entries[2].authorKey, L"nguyen van a", L"entry 2 key");
            EqW(r.entries[3].authorKey, L"jones", L"entry 3 key");
            EqW(r.entries[4].authorKey, L"khong duoc trich dan", L"entry 4 key");
            True(!r.sorted, L"entries not in ABC order");
            EqI((int)r.sortedOrder.size(), 5, L"sorted order size");
            EqI(r.sortedOrder[0], 3, L"ABC first jones");
            EqI(r.sortedOrder[1], 4, L"ABC second khong duoc");
            EqI(r.sortedOrder[2], 2, L"ABC third nguyen");
            EqI(r.sortedOrder[3], 1, L"ABC fourth smith");
            EqI(r.sortedOrder[4], 0, L"ABC fifth tran");
            EqI(r.uncitedEntries.size(), 1, L"uncited entries count");
            if (r.uncitedEntries.size() == 1) EqI(r.uncitedEntries[0], 4, L"uncited entry index 4");
        }
        EqI((int)r.citations.size(), 7, L"unique citations count");
        bool hasSmith2020 = false, hasNguyen2020 = false, hasTran2019 = false, hasBrown2023 = false, hasSmith2019 = false, hasSmith2021 = false, hasJones2018 = false;
        for (const ApaCitation& c : r.citations)
        {
            if (c.authorKey == L"smith" && c.year == 2020) hasSmith2020 = true;
            if (c.authorKey == L"nguyen van a" && c.year == 2020) hasNguyen2020 = true;
            if (c.authorKey == L"tran thi b" && c.year == 2019) hasTran2019 = true;
            if (c.authorKey == L"brown" && c.year == 2023) { hasBrown2023 = true; EqI(c.paragraphIndex, 2, L"brown paragraph"); }
            if (c.authorKey == L"smith" && c.year == 2019) hasSmith2019 = true;
            if (c.authorKey == L"smith" && c.year == 2021) hasSmith2021 = true;
            if (c.authorKey == L"jones" && c.year == 2018) hasJones2018 = true;
        }
        True(hasSmith2020 && hasNguyen2020 && hasTran2019 && hasBrown2023 && hasSmith2019 && hasSmith2021 && hasJones2018, L"all citations extracted");
        EqI((int)r.missingCitations.size(), 1, L"missing citations count");
        if (r.missingCitations.size() == 1)
        {
            const ApaCitation& c = r.citations[(size_t)r.missingCitations[0]];
            EqW(c.authorKey, L"brown", L"missing author brown");
            EqI(c.year, 2023, L"missing year 2023");
        }
        EqI((int)r.yearMismatchCitations.size(), 2, L"year mismatch count");
        bool mm2019 = false, mm2021 = false;
        for (int idx : r.yearMismatchCitations)
        {
            const ApaCitation& c = r.citations[(size_t)idx];
            if (c.authorKey == L"smith" && c.year == 2019) mm2019 = true;
            if (c.authorKey == L"smith" && c.year == 2021) mm2021 = true;
        }
        True(mm2019 && mm2021, L"year mismatch smith 2019 & 2021");

        // Không có mục tham khảo: vẫn quét trích dẫn và báo thiếu.
        ApaReferenceCheck noHeading = checkApaReferences({ L"Đoạn văn (Smith, 2020)." });
        EqI(noHeading.headingIndex, -1, L"no heading index");
        EqI((int)noHeading.entries.size(), 0, L"no entries");
        EqI((int)noHeading.citations.size(), 1, L"citation despite no heading");
        EqI((int)noHeading.missingCitations.size(), 1, L"missing when no entries");

        // Danh mục đã đúng ABC (cùng tác giả sắp theo năm tăng dần).
        ApaReferenceCheck sortedOk = checkApaReferences({
            L"References",
            L"Jones, K. (2018). A. Publisher.",
            L"Jones, K. (2020). B. Publisher.",
            L"Smith, J. (2019). C. Publisher."
        });
        True(sortedOk.sorted, L"sorted list is sorted");
        EqI((int)sortedOk.entries.size(), 3, L"sorted entries count");
    });

    Test(L"Đọc số tiền — số nguyên, đơn vị, quy tắc tư/lẻ/ngàn", [] {
        EqW(readMoneyVietnamese(L"0"), L"không đồng", L"money 0");
        EqW(readMoneyVietnamese(L"1"), L"một đồng", L"money 1");
        EqW(readMoneyVietnamese(L"15"), L"mười lăm đồng", L"money 15");
        EqW(readMoneyVietnamese(L"21"), L"hai mươi mốt đồng", L"money 21");
        EqW(readMoneyVietnamese(L"24"), L"hai mươi bốn đồng", L"money 24 default");
        EqW(readMoneyVietnamese(L"105"), L"một trăm linh năm đồng", L"money 105 default linh");
        EqW(readMoneyVietnamese(L"1005"), L"một nghìn không trăm linh năm đồng", L"money 1005");
        EqW(readMoneyVietnamese(L"1250000"), L"một triệu hai trăm năm mươi nghìn đồng", L"money 1.25m");
        EqW(readMoneyVietnamese(L"1000000000"), L"một tỷ đồng", L"money 1b");
        EqW(readMoneyVietnamese(L"1234567890"), L"một tỷ hai trăm ba mươi bốn triệu năm trăm sáu mươi bảy nghìn tám trăm chín mươi đồng", L"money 1.23b");
        EqW(readMoneyVietnamese(L"1001000"), L"một triệu không trăm linh một nghìn đồng", L"money 1,001,000");
        MoneyReadOptions opts;
        opts.fourAsTu = true; opts.leAsLe = true; opts.nganAsNgan = true;
        EqW(readMoneyVietnamese(L"24", opts), L"hai mươi tư đồng", L"money 24 tu");
        EqW(readMoneyVietnamese(L"105", opts), L"một trăm lẻ năm đồng", L"money 105 le");
        EqW(readMoneyVietnamese(L"1005", opts), L"một ngàn không trăm lẻ năm đồng", L"money 1005 ngan");
        EqW(readMoneyVietnamese(L"2004", opts), L"hai ngàn không trăm lẻ bốn đồng", L"money 2004");
        EqW(readMoneyVietnamese(L"114", opts), L"một trăm mười bốn đồng", L"money 114 keeps bon");
        EqW(readMoneyVietnamese(L"-25000"), L"âm hai mươi lăm nghìn đồng", L"money negative");
        EqW(readMoneyVietnamese(L"0", opts), L"không đồng", L"money zero ignores options");
    });

    Test(L"Đọc số tiền — thập phân, dấu phân cách, ký hiệu tiền tệ và dữ liệu sai", [] {
        EqW(readMoneyVietnamese(L"1.234"), L"một nghìn hai trăm ba mươi bốn đồng", L"money dot thousands");
        EqW(readMoneyVietnamese(L"1,234"), L"một nghìn hai trăm ba mươi bốn đồng", L"money comma thousands");
        EqW(readMoneyVietnamese(L"1,5"), L"một phẩy năm đồng", L"money comma decimal");
        EqW(readMoneyVietnamese(L"1.50"), L"một phẩy năm đồng", L"money dot decimal trailing zero");
        EqW(readMoneyVietnamese(L"1.234,56"), L"một nghìn hai trăm ba mươi bốn phẩy năm sáu đồng", L"money vn decimal");
        EqW(readMoneyVietnamese(L"1,234,567.89"), L"một triệu hai trăm ba mươi bốn nghìn năm trăm sáu mươi bảy phẩy tám chín đồng", L"money en decimal");
        EqW(readMoneyVietnamese(L"1.234.567,05"), L"một triệu hai trăm ba mươi bốn nghìn năm trăm sáu mươi bảy phẩy không năm đồng", L"money leading zero fraction");
        EqW(readMoneyVietnamese(L"1.250.000 đ"), L"một triệu hai trăm năm mươi nghìn đồng", L"money currency d");
        EqW(readMoneyVietnamese(L"2.500.000 VNĐ"), L"hai triệu năm trăm nghìn đồng", L"money VND");
        EqW(readMoneyVietnamese(L"  12 345 000  "), L"mười hai triệu ba trăm bốn mươi lăm nghìn đồng", L"money spaces");
        std::wstring out;
        MoneyReadOptions opts;
        True(!tryReadMoneyVietnamese(L"", opts, out), L"money empty invalid");
        True(!tryReadMoneyVietnamese(L"abc", opts, out), L"money letters invalid");
        True(!tryReadMoneyVietnamese(L"---", opts, out), L"money separators invalid");
        True(!tryReadMoneyVietnamese(L"1234567890123456789", opts, out), L"money >18 digits invalid");
        True(tryReadMoneyVietnamese(L"500", opts, out) && out == L"năm trăm đồng", L"money tryRead ok");
        EqW(readMoneyVietnamese(L"abc"), L"", L"money wrapper invalid empty");
    });

    printLine(L"");
    printLine(L"Kết quả: " + std::to_wstring(passed) + L" đạt, " + std::to_wstring(failed) + L" lỗi.");
    return failed > 0 ? 1 : 0;
}
