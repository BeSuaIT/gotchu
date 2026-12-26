using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text.RegularExpressions;

namespace Gotchu.Core
{
    /// <summary>
    /// Lập kế hoạch thể thức cho Nghị định 30/2020/NĐ-CP và APA 7.
    /// Không phụ thuộc Word — WordAdapter chỉ thi hành kế hoạch.
    /// </summary>
    public static class FormatPlanner
    {
        private const float AdminBodyIndent = 1f * PageLayoutSpec.Cm;
        private const float ApaIndent = 1.27f * PageLayoutSpec.Cm;

        private const int Single = 0;
        private const int OneAndHalf = 1;
        private const int Double = 2;

        private static readonly ParagraphStyle AdminBody = new ParagraphStyle
        {
            Kind = "body", Align = PlanAlign.Justify, FirstLineIndent = AdminBodyIndent,
            LeftIndent = 0, RightIndent = 0, LineSpacingRule = OneAndHalf, SpaceBefore = 0, SpaceAfter = 6
        };
        private static readonly ParagraphStyle AdminCentered = new ParagraphStyle
        {
            Kind = "centered", Align = null, FirstLineIndent = 0, LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 6
        };
        private static readonly ParagraphStyle QuocHieu = new ParagraphStyle
        {
            Kind = "quoc-hieu", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 13, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle TieuNgu = new ParagraphStyle
        {
            Kind = "tieu-ngu", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle NgayThang = new ParagraphStyle
        {
            Kind = "ngay-thang", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 14, Bold = false, Italic = true }
        };
        private static readonly ParagraphStyle SoKyHieu = new ParagraphStyle
        {
            Kind = "so-ky-hieu", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 13, Bold = false, Italic = false }
        };
        private static readonly ParagraphStyle TrichYeuVV = new ParagraphStyle
        {
            Kind = "v-v", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 13, Bold = false, Italic = false }
        };
        private static readonly ParagraphStyle TenLoai = new ParagraphStyle
        {
            Kind = "ten-loai", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 6, SpaceAfter = 0,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle TrichYeu = new ParagraphStyle
        {
            Kind = "trich-yeu", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle KinhGui = new ParagraphStyle
        {
            Kind = "kinh-gui", Align = PlanAlign.Left, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = OneAndHalf, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 14, Bold = false, Italic = false }
        };
        private static readonly ParagraphStyle KinhGuiItem = new ParagraphStyle
        {
            Kind = "kinh-gui-item", Align = PlanAlign.Left, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = OneAndHalf, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 14, Bold = false, Italic = false }
        };
        private static readonly ParagraphStyle NoiNhan = new ParagraphStyle
        {
            Kind = "noi-nhan", Align = PlanAlign.Left, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 12, Bold = true, Italic = true }
        };
        private static readonly ParagraphStyle NoiNhanItem = new ParagraphStyle
        {
            Kind = "noi-nhan-item", Align = PlanAlign.Left, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 11, Bold = false, Italic = false }
        };
        private static readonly ParagraphStyle NoiNhanEmpty = new ParagraphStyle
        {
            Kind = "noi-nhan-item", Align = PlanAlign.Left, FirstLineIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0
        };
        private static readonly ParagraphStyle QuyenHan = new ParagraphStyle
        {
            Kind = "quyen-han", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 6, SpaceAfter = 0,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle PhuLuc = new ParagraphStyle
        {
            Kind = "phu-luc", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 6, SpaceAfter = 0,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle PhuLucTieuDe = new ParagraphStyle
        {
            Kind = "phu-luc-tieu-de", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = 14, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle PhuLucGhiChu = new ParagraphStyle
        {
            Kind = "phu-luc-ghi-chu", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Single, SpaceBefore = 0, SpaceAfter = 6,
            Font = new FontPlan { Size = 14, Bold = false, Italic = true }
        };

        private static readonly ParagraphStyle ApaBody = new ParagraphStyle
        {
            Kind = "apa-body", Align = PlanAlign.Left, FirstLineIndent = ApaIndent, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Double, SpaceBefore = 0, SpaceAfter = 0
        };
        private static readonly ParagraphStyle ApaHeadingKeep = new ParagraphStyle
        {
            Kind = "apa-heading", Align = null, LineSpacingRule = Double, SpaceBefore = 0, SpaceAfter = 0
        };
        private static readonly ParagraphStyle ApaRefHeading = new ParagraphStyle
        {
            Kind = "apa-ref-heading", Align = PlanAlign.Center, FirstLineIndent = 0, LeftIndent = 0, RightIndent = 0,
            LineSpacingRule = Double, SpaceBefore = 0, SpaceAfter = 0,
            Font = new FontPlan { Size = null, Bold = true, Italic = false }
        };
        private static readonly ParagraphStyle ApaRefEntry = new ParagraphStyle
        {
            Kind = "apa-ref-entry", Align = PlanAlign.Left, FirstLineIndent = -ApaIndent, LeftIndent = ApaIndent,
            RightIndent = 0, LineSpacingRule = Double, SpaceBefore = 0, SpaceAfter = 0
        };

        private static readonly HashSet<string> AdminTitleKeys = new HashSet<string>
        {
            "nghi quyet", "quyet dinh", "chi thi", "quy che", "quy dinh", "thong cao", "thong bao",
            "huong dan", "chuong trinh", "ke hoach", "phuong an", "de an", "du an", "bao cao",
            "bien ban", "to trinh", "cong van", "cong dien", "ban ghi nho", "ban thoa thuan",
            "hop dong", "giay uy quyen", "giay moi", "giay gioi thieu", "giay nghi phep",
            "phieu gui", "phieu chuyen", "phieu bao", "thu cong", "thuyet minh", "sao y",
            "trich sao", "sao luc"
        };

        private static readonly HashSet<string> ApaRefHeadingKeys = new HashSet<string>
        {
            "tai lieu tham khao", "danh muc tai lieu tham khao", "danh muc tham khao", "references", "reference list"
        };

        private static readonly HashSet<string> ApaAppendixKeys = new HashSet<string>
        {
            "phu luc", "appendix", "appendices"
        };

        private static readonly Regex AdminDateRegex = new Regex(
            @"^(?:[^,.;:\n]{1,60},\s*)?ngày\s+\d{1,2}\s+tháng\s+\d{1,2}\s+năm\s+\d{4}\.?\s*$",
            RegexOptions.Compiled | RegexOptions.IgnoreCase);

        private static readonly Regex AdminKinhGuiRegex = new Regex(@"^Kính gửi\s*:", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminNoiNhanRegex = new Regex(@"^Nơi nhận\s*:", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminSoRegex = new Regex(@"^Số\s*:", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminVVRegex = new Regex(@"^V/v\s+\S", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminPhuLucRegex = new Regex(@"^Phụ lục(?:\s+[IVXLCDM]+)?\s*[:.]?\s*$", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminQuyenHanRegex = new Regex(@"^(?:TM\.|KT\.|TL\.|TƯQ\.|Q\.)\s*", RegexOptions.Compiled);
        private static readonly Regex AdminVeViecRegex = new Regex(@"^Về việc\b", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex AdminListDashRegex = new Regex(@"^[-–—]", RegexOptions.Compiled);
        private static readonly Regex AdminLuuRegex = new Regex(@"^Lưu\s*:", RegexOptions.Compiled | RegexOptions.IgnoreCase);
        private static readonly Regex WhitespaceRegex = new Regex(@"\s+", RegexOptions.Compiled);
        private static readonly Regex TrailingColonRegex = new Regex(@"\s*:$", RegexOptions.Compiled);

        public static string CleanText(string text)
        {
            if (text == null) return "";
            return Regex.Replace(text, @"[\r\n\u0007]+$", "");
        }

        public static string MatchKey(string text)
        {
            string folded = Detector.FoldVietnamese(CleanText(text));
            folded = folded.Replace('–', '-').Replace('—', '-').Replace('−', '-');
            folded = WhitespaceRegex.Replace(folded, " ").Trim();
            return TrailingColonRegex.Replace(folded, "");
        }

        private static bool IsAllUppercase(string text)
        {
            string trimmed = text.Trim();
            if (trimmed.Length == 0) return false;
            string letters = Regex.Replace(trimmed, @"[^\p{L}]", "");
            if (letters.Length == 0) return false;
            return letters == letters.ToUpper(new CultureInfo("vi-VN"));
        }

        private static void Bump(Dictionary<string, int> counts, string key)
        {
            int current;
            counts.TryGetValue(key, out current);
            counts[key] = current + 1;
        }

        public static LayoutPlan PlanAdmin(IList<ParagraphInfo> paragraphs)
        {
            LayoutPlan plan = new LayoutPlan();
            bool prevWasTitle = false;
            bool kinhGuiList = false;
            bool inNoiNhan = false;
            string phuLucPending = "none";

            for (int idx = 0; idx < paragraphs.Count; idx++)
            {
                ParagraphInfo info = paragraphs[idx];
                string text = CleanText(info.Text);
                string trimmed = text.Trim();

                if (info.InTable)
                {
                    plan.Styles.Add(null);
                    prevWasTitle = false;
                    continue;
                }

                if (inNoiNhan)
                {
                    if (trimmed.Length == 0)
                    {
                        plan.Styles.Add(NoiNhanEmpty);
                        continue;
                    }
                    if (AdminListDashRegex.IsMatch(trimmed) || AdminLuuRegex.IsMatch(trimmed))
                    {
                        plan.Styles.Add(NoiNhanItem);
                        Bump(plan.Counts, "noi-nhan-item");
                        continue;
                    }
                    inNoiNhan = false;
                }

                if (kinhGuiList)
                {
                    if (trimmed.Length == 0)
                    {
                        plan.Styles.Add(AdminBody);
                        continue;
                    }
                    if (AdminListDashRegex.IsMatch(trimmed))
                    {
                        plan.Styles.Add(KinhGuiItem);
                        Bump(plan.Counts, "kinh-gui-item");
                        continue;
                    }
                    kinhGuiList = false;
                }

                if (phuLucPending != "none" && trimmed.Length > 0)
                {
                    if (trimmed.StartsWith("(", StringComparison.Ordinal))
                    {
                        plan.Styles.Add(PhuLucGhiChu);
                        Bump(plan.Counts, "phu-luc-ghi-chu");
                        phuLucPending = "none";
                        prevWasTitle = false;
                        continue;
                    }
                    if (phuLucPending == "after-heading")
                    {
                        plan.Styles.Add(PhuLucTieuDe);
                        Bump(plan.Counts, "phu-luc-tieu-de");
                        phuLucPending = "after-title";
                        prevWasTitle = false;
                        continue;
                    }
                    phuLucPending = "none";
                }

                string key = MatchKey(trimmed);

                if (key == "cong hoa xa hoi chu nghia viet nam")
                {
                    plan.Styles.Add(QuocHieu);
                    Bump(plan.Counts, "quoc-hieu");
                    prevWasTitle = false;
                    continue;
                }
                if (key == "doc lap - tu do - hanh phuc")
                {
                    plan.Styles.Add(TieuNgu);
                    Bump(plan.Counts, "tieu-ngu");
                    prevWasTitle = false;
                    continue;
                }

                if (AdminDateRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(NgayThang);
                    Bump(plan.Counts, "ngay-thang");
                    prevWasTitle = false;
                    continue;
                }

                if (AdminSoRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(SoKyHieu);
                    Bump(plan.Counts, "so-ky-hieu");
                    prevWasTitle = false;
                    continue;
                }
                if (AdminVVRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(TrichYeuVV);
                    Bump(plan.Counts, "v-v");
                    prevWasTitle = false;
                    continue;
                }
                if (AdminKinhGuiRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(KinhGui);
                    Bump(plan.Counts, "kinh-gui");
                    prevWasTitle = false;
                    kinhGuiList = true;
                    continue;
                }
                if (AdminNoiNhanRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(NoiNhan);
                    Bump(plan.Counts, "noi-nhan");
                    prevWasTitle = false;
                    inNoiNhan = true;
                    continue;
                }

                if (AdminTitleKeys.Contains(key) && IsAllUppercase(trimmed))
                {
                    plan.Styles.Add(TenLoai);
                    Bump(plan.Counts, "ten-loai");
                    prevWasTitle = true;
                    continue;
                }
                if (prevWasTitle && AdminVeViecRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(TrichYeu);
                    Bump(plan.Counts, "trich-yeu");
                    prevWasTitle = false;
                    continue;
                }

                if (AdminQuyenHanRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(QuyenHan);
                    Bump(plan.Counts, "quyen-han");
                    prevWasTitle = false;
                    continue;
                }

                if (AdminPhuLucRegex.IsMatch(trimmed))
                {
                    plan.Styles.Add(PhuLuc);
                    Bump(plan.Counts, "phu-luc");
                    phuLucPending = "after-heading";
                    prevWasTitle = false;
                    continue;
                }

                if (info.IsCentered)
                {
                    plan.Styles.Add(AdminCentered);
                    Bump(plan.Counts, "centered");
                    prevWasTitle = false;
                    continue;
                }

                plan.Styles.Add(AdminBody);
                Bump(plan.Counts, "body");
                if (trimmed.Length > 0) prevWasTitle = false;
            }

            plan.Notes.Add("Không tự vẽ đường kẻ ngang dưới Quốc hiệu, Tiêu ngữ, tên cơ quan, trích yếu.");
            plan.Notes.Add("Không tự tạo khung độ mật / mức độ khẩn và không sắp xếp lại bảng, biểu.");
            plan.Notes.Add("Các khối không nhận diện được (ví dụ trích yếu không bắt đầu bằng “Về việc”) giữ kiểu thân bài.");
            return plan;
        }

        public static LayoutPlan PlanApa(IList<ParagraphInfo> paragraphs)
        {
            LayoutPlan plan = new LayoutPlan();
            bool inReferences = false;

            for (int idx = 0; idx < paragraphs.Count; idx++)
            {
                ParagraphInfo info = paragraphs[idx];

                if (info.InTable)
                {
                    plan.Styles.Add(null);
                    continue;
                }

                string trimmed = CleanText(info.Text).Trim();
                string key = MatchKey(trimmed);

                if (ApaRefHeadingKeys.Contains(key))
                {
                    plan.Styles.Add(ApaRefHeading);
                    Bump(plan.Counts, "apa-ref-heading");
                    inReferences = true;
                    continue;
                }

                if (inReferences)
                {
                    if (ApaAppendixKeys.Contains(key))
                    {
                        inReferences = false;
                        plan.Styles.Add(ApaHeadingKeep);
                        Bump(plan.Counts, "apa-heading");
                        continue;
                    }
                    plan.Styles.Add(ApaRefEntry);
                    Bump(plan.Counts, "apa-ref-entry");
                    continue;
                }

                if (info.IsCentered || info.IsBold)
                {
                    plan.Styles.Add(ApaHeadingKeep);
                    Bump(plan.Counts, "apa-heading");
                    continue;
                }

                plan.Styles.Add(ApaBody);
                Bump(plan.Counts, "apa-body");
            }

            plan.Notes.Add("Trang bìa, phân cấp tiêu đề, bảng, hình và nội dung danh mục tài liệu tham khảo không được tự động dàn trang.");
            plan.Notes.Add("Đoạn đã canh giữa hoặc in đậm được coi là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có.");
            plan.Notes.Add("Mục “Tài liệu tham khảo” / “References” được nhận diện theo đúng tên mục; các mục sau đó được thụt treo đến khi gặp “Phụ lục” / “Appendix”.");
            return plan;
        }
    }
}
