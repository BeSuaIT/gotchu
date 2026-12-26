using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using Gotchu.Core;

namespace Gotchu.Tests
{
    internal static class Program
    {
        private static int passed;
        private static int failed;

        private static void Test(string name, Action body)
        {
            try
            {
                body();
                passed++;
                Console.WriteLine("  PASS  " + name);
            }
            catch (Exception ex)
            {
                failed++;
                Console.WriteLine("  FAIL  " + name);
                Console.WriteLine("        " + ex.Message.Replace("\n", "\n        "));
            }
        }

        private static void Eq(string actual, string expected, string context)
        {
            if (!string.Equals(actual, expected, StringComparison.Ordinal))
            {
                throw new Exception(context + "\n  expected: [" + expected + "]\n  actual:   [" + actual + "]");
            }
        }

        private static void Eq(int actual, int expected, string context)
        {
            if (actual != expected) throw new Exception(context + ": expected " + expected + ", actual " + actual);
        }

        private static void True(bool condition, string context)
        {
            if (!condition) throw new Exception(context);
        }

        private static bool IsNull(object value)
        {
            return ReferenceEquals(value, null);
        }

        private static string Quote(string input, out int count)
        {
            return Normalizer.NormalizeQuotes(input, out count);
        }

        private static string Quote(string input)
        {
            int ignored;
            return Normalizer.NormalizeQuotes(input, out ignored);
        }

        private static string Amp(string input)
        {
            int ignored;
            return Normalizer.NormalizeAmpersands(input, out ignored);
        }

        private static void Main()
        {
            Console.OutputEncoding = Encoding.UTF8;
            Console.WriteLine("Gọt Chữ — kiểm thử lõi C#");

            // ---------------- Normalizer ----------------
            Test("V01 — gạch dài, en dash, dấu trừ về gạch nối ngắn", delegate
            {
                int n;
                Eq(Normalizer.NormalizeDashes("A — B – C − D ‒ E ― F", out n), "A - B - C - D - E - F", "dash normalize");
                Eq(n, 5, "dash count");
                Eq(Normalizer.NormalizeText("2020–2025", StandardId.General).Text, "2020-2025", "range general");
                Eq(Normalizer.NormalizeText("mức −5", StandardId.General).Text, "mức -5", "minus sign");
                Eq(Normalizer.NormalizeText("A-B", StandardId.General).Text, "A-B", "hyphen unchanged");
            });

            Test("V02 — nháy kép thẳng thành nháy kép cong", delegate
            {
                Eq(Quote("Anh ấy nói \"xin chào\"."), "Anh ấy nói “xin chào”.", "basic double quotes");
                Eq(Quote("\"Đừng đi\", anh nói."), "“Đừng đi”, anh nói.", "closing before comma");
                Eq(Quote("Anh ấy nói: \"Đừng đi\"."), "Anh ấy nói: “Đừng đi”.", "opening after colon");
            });

            Test("V05 — trích lồng dùng nháy đơn cong; nháy đơn cấp ngoài thành nháy kép cong", delegate
            {
                Eq(Quote("\"Nó bảo 'đi đi'.\""), "“Nó bảo ‘đi đi’.”", "nested single");
                Eq(Quote("'Xin chào'"), "“Xin chào”", "outer single");
                Eq(Quote("‘Xin chào’"), "“Xin chào”", "outer curly single");
                Eq(Quote("\"Ông ấy nói 'xin chào', rồi đi.\""), "“Ông ấy nói ‘xin chào’, rồi đi.”", "nested with comma");
                Eq(Quote("'Nó bảo \"đi đi\".'"), "“Nó bảo ‘đi đi’.”", "double nested in single");
                Eq(Quote("Anh ấy nói 'Đừng đi'."), "Anh ấy nói “Đừng đi”.", "top-level single");
                Eq(Quote("\"outer \"inner\" outer\""), "“outer ‘inner’ outer”", "double nested");
            });

            Test("Apostrophe tiếng Anh được giữ nguyên", delegate
            {
                int n;
                string text = "client's don't students' rock 'n' roll";
                Eq(Quote(text, out n), text, "apostrophes");
                Eq(n, 0, "apostrophe quote count");
                Eq(Quote("\"client's file\""), "“client's file”", "apostrophe in double quote");
                Eq(Quote("\"students' rights\""), "“students' rights”", "trailing possessive");
                Eq(Quote("Ông ấy viết \"client's file\" trong báo cáo."), "Ông ấy viết “client's file” trong báo cáo.", "English in Vietnamese");
            });

            Test("Nháy cong đã đúng là idempotent", delegate
            {
                string[] samples =
                {
                    "“Xin chào”", "“Nó bảo ‘đi đi’.”", "“Ông ấy nói ‘xin chào’, rồi đi.”",
                    "Anh ấy nói “xin chào”.", "“client's file”"
                };
                foreach (string sample in samples)
                {
                    int n;
                    string once = Quote(sample, out n);
                    Eq(once, sample, "idempotent text");
                    Eq(n, 0, "idempotent count");
                }
            });

            Test("V03 — thay & bằng và trong phần tiếng Việt", delegate
            {
                Eq(Amp("Sở Kế hoạch & Đầu tư"), "Sở Kế hoạch và Đầu tư", "Vietnamese agencies");
                Eq(Amp("Nguyễn Văn A & Trần Thị B"), "Nguyễn Văn A và Trần Thị B", "Vietnamese names");
                Eq(Amp("Nghiên cứu & phát triển"), "Nghiên cứu và phát triển", "lowercase Vietnamese");
                Eq(Amp("Bộ NN & PTNT"), "Bộ NN và PTNT", "all-caps abbreviations");
                Eq(Amp("A & B"), "A và B", "single-letter names");
                Eq(Amp("Sở&Đầu tư"), "Sở và Đầu tư", "no spaces");
                Eq(Amp("& Đầu tư"), "Và Đầu tư", "sentence start");
            });

            Test("V03 — giữ & trong tên riêng, từ viết tắt và token tiếng Anh", delegate
            {
                string[] samples =
                {
                    "Johnson & Johnson", "Apple & Google", "Research & Development", "R&D", "AT&T",
                    "P&G", "M&A", "Q&A", "A&B", "https://example.com/?a=1&b=2", "Samsung & LG"
                };
                foreach (string sample in samples)
                {
                    int n;
                    string result = Normalizer.NormalizeAmpersands(sample, out n);
                    Eq(result, sample, "keep & in " + sample);
                    Eq(n, 0, "amp count " + sample);
                }
            });

            Test("V04 — bỏ dấu phẩy trước và", delegate
            {
                int n;
                Eq(Normalizer.NormalizeCommaBeforeVa("A, B, và C", out n), "A, B và C", "basic comma");
                Eq(n, 1, "comma count");
                Eq(Normalizer.NormalizeCommaBeforeVa("A, B,và C", out n), "A, B và C", "no space after comma");
                Eq(Normalizer.NormalizeCommaBeforeVa("A,   Và B", out n), "A và B", "capitalized và");
                Eq(Normalizer.NormalizeCommaBeforeVa("A, vàng B", out n), "A, vàng B", "vàng untouched");
                Eq(Normalizer.NormalizeCommaBeforeVa("A, và B, và C", out n), "A và B và C", "multiple");
                Eq(Normalizer.NormalizeCommaBeforeVa("A, B và C", out n), "A, B và C", "already correct");
            });

            Test("Quy định chung — phối hợp V01–V05", delegate
            {
                NormalizeResult result = Normalizer.NormalizeText(
                    "Sở Kế hoạch & Đầu tư nói: \"Chúng tôi chọn A, B, và C – không phải D\".", StandardId.General);
                Eq(result.Text, "Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.", "combined");
                Eq(result.Counts.Dash, 1, "dash");
                Eq(result.Counts.Quote, 2, "quote");
                Eq(result.Counts.Ampersand, 1, "amp");
                Eq(result.Counts.CommaBeforeVa, 1, "comma");
                Eq(result.Counts.Total, 5, "total");
                NormalizeResult again = Normalizer.NormalizeText(result.Text, StandardId.General);
                Eq(again.Text, result.Text, "idempotent");
                Eq(again.Counts.Total, 0, "idempotent counts");
            });

            Test("Hành chính — dùng cùng quy tắc ký tự, dấu câu với Quy định chung", delegate
            {
                NormalizeResult result = Normalizer.NormalizeText(
                    "Công văn số 05/UBND-VP & \"Kính gửi: A, B, và C\" — năm 2025.", StandardId.Admin);
                Eq(result.Text, "Công văn số 05/UBND-VP và “Kính gửi: A, B và C” - năm 2025.", "admin text");
                Eq(result.Counts.Ampersand, 1, "admin amp");
            });

            Test("APA 7 — giữ &, không bỏ phẩy trước và, đổi khoảng số sang en dash", delegate
            {
                NormalizeResult result = Normalizer.NormalizeText(
                    "Tỷ lệ (Nguyễn & Trần, 2020) đạt 45-67% trong giai đoạn 2020 - 2025; Sở Kế hoạch & Đầu tư, A, B, và C.",
                    StandardId.Apa);
                Eq(result.Text,
                    "Tỷ lệ (Nguyễn & Trần, 2020) đạt 45–67% trong giai đoạn 2020–2025; Sở Kế hoạch & Đầu tư, A, B, và C.",
                    "APA text");
                Eq(result.Counts.Dash, 0, "APA no dash change");
                Eq(result.Counts.Ampersand, 0, "APA keeps &");
                Eq(result.Counts.CommaBeforeVa, 0, "APA keeps comma");
                Eq(result.Counts.PageRange, 2, "APA ranges");
            });

            Test("APA 7 — nháy cong, trích lồng, apostrophe; không đụng số điện thoại", delegate
            {
                NormalizeResult result = Normalizer.NormalizeText(
                    "Tác giả viết \"kết quả 'rất tốt'\" (client's view), liên hệ 0901-234-567, trang 45–67.", StandardId.Apa);
                Eq(result.Text,
                    "Tác giả viết “kết quả ‘rất tốt’” (client's view), liên hệ 0901-234-567, trang 45–67.",
                    "APA quotes");
                Eq(result.Counts.Quote, 4, "quote count");
                Eq(result.Counts.PageRange, 0, "existing en dash not counted");
            });

            Test("APA 7 — khoảng số có sẵn en dash và khoảng trắng", delegate
            {
                int n;
                Eq(Normalizer.NormalizeNumericRanges("tr. 45 – 67", out n), "tr. 45–67", "spaced en dash");
                Eq(Normalizer.NormalizeNumericRanges("tr. 45 - 67", out n), "tr. 45–67", "spaced hyphen");
                Eq(Normalizer.NormalizeNumericRanges("COVID-19", out n), "COVID-19", "COVID-19 untouched");
                Eq(Normalizer.NormalizeNumericRanges("-12", out n), "-12", "negative untouched");
                Eq(Normalizer.NormalizeNumericRanges("ĐT: 024-3123-4567", out n), "ĐT: 024-3123-4567", "phone protected");
                Eq(Normalizer.NormalizeNumericRanges("(2019-2024)", out n), "(2019–2024)", "year range");
            });

            Test("V03 + V04 — kết hợp khi & đứng sau dấu phẩy", delegate
            {
                NormalizeResult result = Normalizer.NormalizeText("A, & B", StandardId.General);
                Eq(result.Text, "A và B", "comma + amp");
                Eq(result.Counts.Ampersand, 1, "amp");
                Eq(result.Counts.CommaBeforeVa, 1, "comma");
            });

            Test("normalizeBlock — mỗi dòng độc lập, giữ dòng trống, xuống dòng chuẩn hóa", delegate
            {
                NormalizeResult result = Normalizer.NormalizeBlock("Anh nói \"a\".\r\nChị nói \"b\".\n", StandardId.General);
                Eq(result.Text, "Anh nói “a”.\nChị nói “b”.\n", "block text");
                Eq(result.Counts.Quote, 4, "block quote count");
                Eq(Normalizer.NormalizeBlock("", StandardId.General).Text, "", "empty");
                Eq(Normalizer.NormalizeBlock("a\n\nb", StandardId.General).Text, "a\n\nb", "blank line");
                Eq(Normalizer.NormalizeBlock("\n", StandardId.General).Text, "\n", "single newline");
            });

            // ---------------- Detector ----------------
            Test("foldVietnamese — bỏ dấu và đ → d", delegate
            {
                Eq(Detector.FoldVietnamese("ĐỘC LẬP - Tự do"), "doc lap - tu do", "fold");
                Eq(Detector.FoldVietnamese("Nguyễn Văn Ánh"), "nguyen van anh", "fold name");
            });

            string adminDoc =
                "CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM\n" +
                "Độc lập - Tự do - Hạnh phúc\n\n" +
                "Số: 05/QĐ-UBND\n" +
                "Hà Nội, ngày 05 tháng 01 năm 2026\n\n" +
                "QUYẾT ĐỊNH\n" +
                "Về việc ban hành Kế hoạch chuyển đổi số\n\n" +
                "ỦY BAN NHÂN DÂN THÀNH PHỐ HÀ NỘI\n" +
                "Căn cứ Luật Tổ chức chính quyền địa phương;\n" +
                "QUYẾT ĐỊNH:\n" +
                "Điều 1. Ban hành kèm theo Quyết định này Kế hoạch chuyển đổi số.\n" +
                "Nơi nhận:\n- Như trên;\n- Lưu: VT, VP.";

            string academicDoc =
                "TÀI LIỆU THAM KHẢO\n\n" +
                "Nguyễn, V. A. (2020). Nghiên cứu về ngôn ngữ học. Nhà xuất bản Giáo dục.\n\n" +
                "Smith, J., & Jones, M. (2021). A study of writing. Journal of Writing, 12(3), 45–67.\n" +
                "https://doi.org/10.1234/abcd\n\n" +
                "Trong nghiên cứu gần đây (Nguyễn, 2020; Smith & Jones, 2021), các tác giả cho thấy...";

            Test("nhận diện văn bản hành chính", delegate
            {
                DetectionResult r = Detector.Detect(adminDoc);
                Eq((int)r.Standard, (int)StandardId.Admin, "admin standard");
                True(r.Confidence != "low", "admin confidence");
                True(r.AdminReasons.Contains("Quốc hiệu Việt Nam"), "admin reason");
                True(r.AdminScore >= 8, "admin score");
            });

            Test("nhận diện văn bản học thuật theo Tài liệu tham khảo và trích dẫn", delegate
            {
                DetectionResult r = Detector.Detect(academicDoc);
                Eq((int)r.Standard, (int)StandardId.Apa, "apa standard");
                True(r.Confidence != "low", "apa confidence");
                True(r.AcademicReasons.Any(x => x.Contains("Tài liệu tham khảo")), "academic reason");
                True(r.AcademicScore >= 7, "academic score");
            });

            Test("nhận diện References tiếng Anh + DOI", delegate
            {
                string text = "References\n\nSmith, J. (2020). Writing well. https://doi.org/10.1000/xyz\nBrown, A. (2019). Another source.";
                Eq((int)Detector.Detect(text).Standard, (int)StandardId.Apa, "references");
            });

            Test("văn bản thông thường và rỗng → quy định chung", delegate
            {
                string general = "Ghi chú họp nhóm\n\nMinh nói: \"Tuần này mình làm phần giao diện – còn phần kiểm thử để sau\".\nMọi người đồng ý, và chốt lịch vào thứ Sáu.";
                Eq((int)Detector.Detect(general).Standard, (int)StandardId.General, "general");
                Eq((int)Detector.Detect("").Standard, (int)StandardId.General, "empty");
                Eq((int)Detector.Detect("   ").Standard, (int)StandardId.General, "spaces");
            });

            Test("hồ sơ dự án có Quốc hiệu/Kính gửi → hành chính", delegate
            {
                string text = "CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM\nĐộc lập - Tự do - Hạnh phúc\n\nTỜ TRÌNH\nVề việc phê duyệt chủ trương đầu tư dự án\n\nKính gửi: Ủy ban nhân dân tỉnh\n\nNội dung tờ trình...";
                Eq((int)Detector.Detect(text).Standard, (int)StandardId.Admin, "project dossier");
            });

            Test("bản trích hành chính không có Quốc hiệu nhưng có Số + Kính gửi", delegate
            {
                string text = "Số: 12/UBND-VX\nV/v tổ chức họp\n\nKính gửi: Sở Tài chính";
                Eq((int)Detector.Detect(text).Standard, (int)StandardId.Admin, "truncated admin");
            });

            // ---------------- Diff ----------------
            Test("diff — chuỗi giống nhau không có hunk", delegate
            {
                Eq(Diff.Hunk("xin chào", "xin chào").Count, 0, "equal");
                Eq(Diff.Hunk("", "").Count, 0, "empty");
            });

            Test("diff — thay một ký tự", delegate
            {
                List<Hunk> hunks = Diff.Hunk("xin chao", "xin chào");
                Eq(hunks.Count, 1, "one hunk");
                Eq(hunks[0].Start, 6, "start");
                Eq(hunks[0].End, 7, "end");
                Eq(hunks[0].Text, "à", "text");
            });

            Test("diff — nhiều thay đổi rời nhau", delegate
            {
                List<Hunk> hunks = Diff.Hunk("A – \"B\" – C", "A - “B” - C");
                Eq(hunks.Count, 4, "four hunks");
                AssertHunksValid("A – \"B\" – C", "A - “B” - C");
            });

            Test("diff — thêm, xóa, thay thế", delegate
            {
                string[][] pairs =
                {
                    new[] { "abc", "abXc" }, new[] { "abXc", "abc" }, new[] { "abc", "XYZ" },
                    new[] { "", "xin chào" }, new[] { "xin chào", "" }, new[] { "aaaa", "aa" }, new[] { "aa", "aaaa" }
                };
                foreach (string[] pair in pairs) AssertHunksValid(pair[0], pair[1]);
            });

            Test("diff — chuỗi ngẫu nhiên (250 cặp, kiểm tra ghép lại)", delegate
            {
                Random rand = new Random(123456789);
                const string alphabet = "abcde “”\"–-&, và";
                for (int i = 0; i < 250; i++)
                {
                    string a = RandomString(rand, alphabet, 40);
                    string b = RandomString(rand, alphabet, 40);
                    AssertHunksValid(a, b);
                }
            });

            Test("diff — văn bản thật sau khi chuẩn hóa", delegate
            {
                string oldText = "Sở Kế hoạch & Đầu tư nói: \"Chúng tôi chọn A, B, và C – không phải D\".";
                string newText = Normalizer.NormalizeText(oldText, StandardId.General).Text;
                AssertHunksValid(oldText, newText);
                AssertHunksValid("Sở Kế hoạch & Đầu tư", Normalizer.NormalizeText("Sở Kế hoạch & Đầu tư", StandardId.General).Text);
            });

            // ---------------- FormatPlanner ----------------
            Test("hằng số trang A4 và lề mặc định", delegate
            {
                PageLayoutSpec admin = PageLayoutSpec.For(StandardId.Admin);
                PageLayoutSpec apa = PageLayoutSpec.For(StandardId.Apa);
                True(Math.Abs(admin.PageWidth - 595.28f) < 0.1f, "A4 width");
                True(Math.Abs(admin.PageHeight - 841.89f) < 0.1f, "A4 height");
                True(Math.Abs(admin.TopMargin - 2f * PageLayoutSpec.Cm) < 0.01f, "top margin");
                True(Math.Abs(admin.LeftMargin - 3f * PageLayoutSpec.Cm) < 0.01f, "left margin");
                True(Math.Abs(admin.RightMargin - 1.6f * PageLayoutSpec.Cm) < 0.01f, "right margin");
                True(Math.Abs(apa.TopMargin - 2.54f * PageLayoutSpec.Cm) < 0.01f, "APA margin");
                True(admin.PageNumber.HideFirstPage, "admin hide first page");
                True(apa.PageNumber.Align == PlanAlign.Right, "APA page number right");
            });

            Test("matchKey — bỏ dấu, gộp khoảng trắng, bỏ dấu hai chấm cuối", delegate
            {
                Eq(FormatPlanner.MatchKey("  CỘNG HÒA   XÃ HỘI CHỦ NGHĨA VIỆT NAM \r"), "cong hoa xa hoi chu nghia viet nam", "match 1");
                Eq(FormatPlanner.MatchKey("Nơi nhận:"), "noi nhan", "match 2");
                Eq(FormatPlanner.MatchKey("Độc lập – Tự do – Hạnh phúc"), "doc lap - tu do - hanh phuc", "match 3");
            });

            Test("Nghị định 30 — nhận diện các khối chính", delegate
            {
                LayoutPlan plan = PlanAdmin(
                    "CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM", "Độc lập - Tự do - Hạnh phúc", "Số: 05/QĐ-UBND",
                    "Hà Nội, ngày 05 tháng 01 năm 2026", "QUYẾT ĐỊNH", "Về việc ban hành Kế hoạch chuyển đổi số",
                    "Kính gửi: Ủy ban nhân dân thành phố", "Nội dung đoạn thân bài.", "TM. ỦY BAN NHÂN DÂN",
                    "Nơi nhận:", "- Như trên;", "- Lưu: VT, VP.");
                Eq(JoinKinds(plan), "quoc-hieu,tieu-ngu,so-ky-hieu,ngay-thang,ten-loai,trich-yeu,kinh-gui,body,quyen-han,noi-nhan,noi-nhan-item,noi-nhan-item", "admin kinds");
                ParagraphStyle quocHieu = plan.Styles[0];
                True(quocHieu.Align == PlanAlign.Center, "quoc hieu center");
                True(quocHieu.Font.Bold == true && quocHieu.Font.Size == 13, "quoc hieu font");
                ParagraphStyle ngay = plan.Styles[3];
                True(ngay.Align == PlanAlign.Center && ngay.Font.Italic == true && ngay.Font.Size == 14, "date style");
                ParagraphStyle body = plan.Styles[7];
                True(body.Align == PlanAlign.Justify, "body justify");
                True(Math.Abs(body.FirstLineIndent.Value - PageLayoutSpec.Cm) < 0.01f, "body indent");
                True(body.LineSpacingRule == 1 && body.SpaceAfter == 6 && body.LeftIndent == 0, "body spacing");
                True(plan.Styles[9].Font.Size == 12 && plan.Styles[9].Font.Bold == true && plan.Styles[9].Font.Italic == true, "noi nhan font");
                True(plan.Styles[10].Font.Size == 11 && plan.Styles[10].Font.Bold == false, "noi nhan item font");
            });

            Test("Nghị định 30 — Số, V/v, ngày tháng, tiêu đề không nhầm với thân bài", delegate
            {
                LayoutPlan plan = PlanAdmin(
                    "Số: 12/UBND-VX", "V/v tổ chức hội nghị", "Thành phố Hồ Chí Minh, ngày 29 tháng 6 năm 2019",
                    "Tờ trình", "Về việc xin chủ trương", "Nội dung nói về ngày 05 tháng 01 năm 2026 trong câu.", "Kết thúc.");
                Eq(JoinKinds(plan), "so-ky-hieu,v-v,ngay-thang,body,body,body,body", "mixed admin kinds");
            });

            Test("Nghị định 30 — Kính gửi nhiều nơi và Nơi nhận danh sách", delegate
            {
                LayoutPlan plan = PlanAdmin(
                    "Kính gửi:", "- Bộ Tài chính;", "- Bộ Kế hoạch và Đầu tư.", "Nội dung công văn.",
                    "Nơi nhận:", "- Như trên;", "- Lưu: VT, VP.");
                Eq(JoinKinds(plan), "kinh-gui,kinh-gui-item,kinh-gui-item,body,noi-nhan,noi-nhan-item,noi-nhan-item", "recipient lists");
            });

            Test("Nghị định 30 — phụ lục và ghi chú kèm theo", delegate
            {
                LayoutPlan plan = PlanAdmin(
                    "PHỤ LỤC I", "DANH MỤC DỰ ÁN ĐẦU TƯ",
                    "(Kèm theo Tờ trình số 05/TTr-UBND ngày 05 tháng 01 năm 2026)",
                    "Nội dung phụ lục.", "Phụ lục kèm theo hồ sơ gồm nhiều tài liệu.",
                    "Phụ lục II", "(Kèm theo Tờ trình số 05/TTr-UBND)");
                Eq(JoinKinds(plan), "phu-luc,phu-luc-tieu-de,phu-luc-ghi-chu,body,body,phu-luc,phu-luc-ghi-chu", "appendix");
            });

            Test("Nghị định 30 — giữ canh giữa cho đoạn đã canh giữa; bỏ qua bảng", delegate
            {
                List<ParagraphInfo> paras = new List<ParagraphInfo>
                {
                    new ParagraphInfo("DỰ ÁN ĐẦU TƯ XÂY DỰNG\r", false, true, false),
                    new ParagraphInfo("Một đoạn trong bảng\r", true, false, false),
                    new ParagraphInfo("Nội dung thường\r", false, false, false)
                };
                LayoutPlan plan = FormatPlanner.PlanAdmin(paras);
                Eq(plan.Styles[0].Kind, "centered", "centered kind");
                True(IsNull(plan.Styles[0].Align) && plan.Styles[0].FirstLineIndent == 0, "keep centered");
                True(IsNull(plan.Styles[1]), "table skipped");
                Eq(plan.Styles[2].Kind, "body", "body after table");
                True(!plan.Counts.ContainsKey("ten-loai"), "not title");
            });

            Test("Nghị định 30 — quyền hạn ký các loại", delegate
            {
                string[] texts = { "TM. ỦY BAN NHÂN DÂN", "KT. CHỦ TỊCH", "TL. GIÁM ĐỐC", "TƯQ. GIÁM ĐỐC", "Q. GIÁM ĐỐC" };
                foreach (string text in texts)
                {
                    Eq(FormatPlanner.PlanAdmin(Paras(text)).Styles[0].Kind, "quyen-han", text);
                }
            });

            Test("Nghị định 30 — bỏ qua đoạn rỗng khi nhận diện trích yếu sau tên loại", delegate
            {
                LayoutPlan plan = PlanAdmin("TỜ TRÌNH", "", "Về việc phê duyệt dự án");
                Eq(JoinKinds(plan), "ten-loai,body,trich-yeu", "blank between title and summary");
            });

            Test("APA 7 — thân bài, tiêu đề giữ canh lề, mục tài liệu tham khảo thụt treo", delegate
            {
                List<ParagraphInfo> paras = new List<ParagraphInfo>
                {
                    new ParagraphInfo("Tên đề tài\r", false, true, true),
                    new ParagraphInfo("Đoạn mở đầu.\r", false, false, false),
                    new ParagraphInfo("Đoạn trong bảng.\r", true, false, false),
                    new ParagraphInfo("Tiêu đề cấp 2\r", false, false, true),
                    new ParagraphInfo("TÀI LIỆU THAM KHẢO\r", false, false, false),
                    new ParagraphInfo("Nguyễn, V. A. (2020). Tên sách. Nhà xuất bản.\r", false, false, false),
                    new ParagraphInfo("Smith, J. (2021). Article title. Journal, 12(3), 45–67.\r", false, false, false),
                    new ParagraphInfo("PHỤ LỤC\r", false, false, false),
                    new ParagraphInfo("Nội dung sau phụ lục.\r", false, false, false)
                };
                LayoutPlan plan = FormatPlanner.PlanApa(paras);
                Eq(JoinKinds(plan), "apa-heading,apa-body,NULL,apa-heading,apa-ref-heading,apa-ref-entry,apa-ref-entry,apa-heading,apa-body", "APA kinds");
                ParagraphStyle body = plan.Styles[1];
                True(body.Align == PlanAlign.Left, "APA body left");
                True(Math.Abs(body.FirstLineIndent.Value - 36f) < 0.01f && body.LineSpacingRule == 2 && body.SpaceAfter == 0, "APA body spacing");
                True(IsNull(plan.Styles[0].Align) && IsNull(plan.Styles[0].FirstLineIndent), "APA heading keeps alignment/indent");
                True(plan.Styles[4].Align == PlanAlign.Center && plan.Styles[4].Font.Bold == true, "ref heading");
                True(plan.Styles[5].Align == PlanAlign.Left && plan.Styles[5].FirstLineIndent == -36f && plan.Styles[5].LeftIndent == 36f, "ref entry hanging");
            });

            Test("APA 7 — các biến thể tên mục tài liệu tham khảo", delegate
            {
                string[] headings = { "Tài liệu tham khảo", "DANH MỤC TÀI LIỆU THAM KHẢO", "Danh mục tham khảo", "References", "REFERENCE LIST" };
                foreach (string heading in headings)
                {
                    LayoutPlan plan = FormatPlanner.PlanApa(Paras(heading, "Một mục tham khảo."));
                    Eq(plan.Styles[0].Kind, "apa-ref-heading", heading);
                    Eq(plan.Styles[1].Kind, "apa-ref-entry", heading);
                }
            });

            Test("Nhãn hiển thị cho mọi kind được tạo ra", delegate
            {
                LayoutPlan admin = PlanAdmin(
                    "CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM", "Độc lập - Tự do - Hạnh phúc", "Số: 01/QĐ-UBND",
                    "Hà Nội, ngày 01 tháng 01 năm 2026", "V/v thông báo", "QUYẾT ĐỊNH", "Về việc thông báo",
                    "Kính gửi: Các đơn vị", "- Đơn vị A;", "Nội dung", "TM. ỦY BAN NHÂN DÂN", "Nơi nhận:",
                    "- Như trên;", "PHỤ LỤC I", "TÊN PHỤ LỤC", "(Kèm theo văn bản)");
                LayoutPlan apa = FormatPlanner.PlanApa(new List<ParagraphInfo>
                {
                    new ParagraphInfo("Tiêu đề", false, true, false), new ParagraphInfo("Nội dung", false, false, false),
                    new ParagraphInfo("TÀI LIỆU THAM KHẢO", false, false, false), new ParagraphInfo("Một mục", false, false, false)
                });
                foreach (ParagraphStyle style in admin.Styles.Concat(apa.Styles))
                {
                    if (style == null) continue;
                    string label = Labels.StyleKind(style.Kind);
                    True(label != style.Kind || style.Kind == "body" || style.Kind == "centered", "missing label for " + style.Kind);
                }
            });

            Console.WriteLine();
            Console.WriteLine("Kết quả: " + passed + " đạt, " + failed + " lỗi.");
            Environment.ExitCode = failed > 0 ? 1 : 0;
        }

        private static void AssertHunksValid(string oldText, string newText)
        {
            List<Hunk> hunks = Diff.Hunk(oldText, newText);
            StringBuilder sb = new StringBuilder();
            int pos = 0;
            foreach (Hunk hunk in hunks)
            {
                True(hunk.Start >= pos, "hunks tăng dần, không chồng nhau");
                True(hunk.End >= hunk.Start, "end >= start");
                sb.Append(oldText, pos, hunk.Start - pos);
                sb.Append(hunk.Text);
                pos = hunk.End;
            }
            sb.Append(oldText, pos, oldText.Length - pos);
            Eq(sb.ToString(), newText, "ghép hunk phải ra newText");
        }

        private static string RandomString(Random rand, string alphabet, int maxLen)
        {
            int len = rand.Next(maxLen + 1);
            StringBuilder sb = new StringBuilder();
            for (int i = 0; i < len; i++) sb.Append(alphabet[rand.Next(alphabet.Length)]);
            return sb.ToString();
        }

        private static LayoutPlan PlanAdmin(params string[] texts)
        {
            return FormatPlanner.PlanAdmin(Paras(texts));
        }

        private static List<ParagraphInfo> Paras(params string[] texts)
        {
            List<ParagraphInfo> list = new List<ParagraphInfo>();
            foreach (string text in texts) list.Add(new ParagraphInfo(text, false, false, false));
            return list;
        }

        private static string JoinKinds(LayoutPlan plan)
        {
            List<string> kinds = new List<string>();
            foreach (ParagraphStyle style in plan.Styles) kinds.Add(style == null ? "NULL" : style.Kind);
            return string.Join(",", kinds.ToArray());
        }
    }
}
