using System;
using System.Collections.Generic;

namespace Gotchu.Core
{
    public enum StandardId
    {
        General,
        Admin,
        Apa
    }

    public enum PlanAlign
    {
        Left,
        Center,
        Right,
        Justify
    }

    public sealed class Counts
    {
        public int Dash;
        public int Quote;
        public int Ampersand;
        public int CommaBeforeVa;
        public int PageRange;

        public int Total
        {
            get { return Dash + Quote + Ampersand + CommaBeforeVa + PageRange; }
        }

        public void Add(Counts other)
        {
            if (other == null) return;
            Dash += other.Dash;
            Quote += other.Quote;
            Ampersand += other.Ampersand;
            CommaBeforeVa += other.CommaBeforeVa;
            PageRange += other.PageRange;
        }

        public Counts Clone()
        {
            Counts copy = new Counts();
            copy.Add(this);
            return copy;
        }
    }

    public sealed class Hunk
    {
        public int Start;
        public int End;
        public string Text;

        public Hunk(int start, int end, string text)
        {
            Start = start;
            End = end;
            Text = text;
        }
    }

    public sealed class FontPlan
    {
        public float? Size;
        public bool? Bold;
        public bool? Italic;
    }

    public sealed class ParagraphStyle
    {
        public string Kind;
        public PlanAlign? Align;
        public float? FirstLineIndent;
        public float? LeftIndent;
        public float? RightIndent;
        /// <summary>0 = single, 1 = 1.5 lines, 2 = double (WdLineSpacing).</summary>
        public int? LineSpacingRule;
        public float? SpaceBefore;
        public float? SpaceAfter;
        public FontPlan Font;
    }

    public sealed class ParagraphInfo
    {
        public string Text;
        public bool InTable;
        public bool IsCentered;
        public bool IsBold;

        public ParagraphInfo() { }

        public ParagraphInfo(string text, bool inTable, bool isCentered, bool isBold)
        {
            Text = text;
            InTable = inTable;
            IsCentered = isCentered;
            IsBold = isBold;
        }
    }

    public sealed class LayoutPlan
    {
        public List<ParagraphStyle> Styles = new List<ParagraphStyle>();
        public Dictionary<string, int> Counts = new Dictionary<string, int>();
        public List<string> Notes = new List<string>();
    }

    public sealed class NormalizeResult
    {
        public string Text;
        public Counts Counts = new Counts();
    }

    public sealed class DetectionResult
    {
        public StandardId Standard;
        public string Confidence;
        public double AdminScore;
        public double AcademicScore;
        public List<string> AdminReasons = new List<string>();
        public List<string> AcademicReasons = new List<string>();
    }

    public sealed class PageNumberSpec
    {
        public bool Enabled;
        public PlanAlign Align;
        public float FontSize;
        public bool HideFirstPage;
    }

    public sealed class PageLayoutSpec
    {
        public float PageWidth;
        public float PageHeight;
        public float TopMargin;
        public float BottomMargin;
        public float LeftMargin;
        public float RightMargin;
        public float HeaderDistance;
        public float FooterDistance;
        public string FontName;
        public float FontSize;
        public int Color;
        public PageNumberSpec PageNumber;

        public const float Cm = 72f / 2.54f;

        public static PageLayoutSpec For(StandardId standard)
        {
            if (standard == StandardId.Apa)
            {
                return new PageLayoutSpec
                {
                    PageWidth = 21f * Cm,
                    PageHeight = 29.7f * Cm,
                    TopMargin = 2.54f * Cm,
                    BottomMargin = 2.54f * Cm,
                    LeftMargin = 2.54f * Cm,
                    RightMargin = 2.54f * Cm,
                    HeaderDistance = 1.27f * Cm,
                    FooterDistance = 1.27f * Cm,
                    FontName = "Times New Roman",
                    FontSize = 12f,
                    Color = 0,
                    PageNumber = new PageNumberSpec
                    {
                        Enabled = true,
                        Align = PlanAlign.Right,
                        FontSize = 12f,
                        HideFirstPage = false
                    }
                };
            }

            return new PageLayoutSpec
            {
                PageWidth = 21f * Cm,
                PageHeight = 29.7f * Cm,
                TopMargin = 2f * Cm,
                BottomMargin = 2f * Cm,
                LeftMargin = 3f * Cm,
                RightMargin = 1.6f * Cm,
                HeaderDistance = 1f * Cm,
                FooterDistance = 1f * Cm,
                FontName = "Times New Roman",
                FontSize = 14f,
                Color = 0,
                PageNumber = new PageNumberSpec
                {
                    Enabled = true,
                    Align = PlanAlign.Center,
                    FontSize = 13f,
                    HideFirstPage = true
                }
            };
        }
    }

    public static class Labels
    {
        public static string Standard(StandardId standard)
        {
            switch (standard)
            {
                case StandardId.Admin: return "Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)";
                case StandardId.Apa: return "Học thuật (APA 7)";
                default: return "Quy định chung (V01–V05)";
            }
        }

        public static string Short(StandardId standard)
        {
            switch (standard)
            {
                case StandardId.Admin: return "NĐ 30/2020/NĐ-CP";
                case StandardId.Apa: return "APA 7";
                default: return "Quy định chung";
            }
        }

        public static string Count(string key)
        {
            switch (key)
            {
                case "dash": return "gạch dài → gạch ngắn";
                case "quote": return "nháy thẳng → nháy cong";
                case "ampersand": return "“&” → “và”";
                case "commaBeforeVa": return "bỏ phẩy trước “và”";
                case "pageRange": return "khoảng số → gạch en dash";
                default: return key;
            }
        }

        public static string StyleKind(string key)
        {
            switch (key)
            {
                case "body": return "thân bài";
                case "centered": return "đoạn canh giữa";
                case "quoc-hieu": return "Quốc hiệu";
                case "tieu-ngu": return "Tiêu ngữ";
                case "ngay-thang": return "địa danh, ngày tháng";
                case "so-ky-hieu": return "Số, ký hiệu";
                case "v-v": return "trích yếu V/v";
                case "ten-loai": return "tên loại văn bản";
                case "trich-yeu": return "trích yếu “Về việc…”";
                case "kinh-gui": return "Kính gửi";
                case "kinh-gui-item": return "dòng nơi nhận của Kính gửi";
                case "noi-nhan": return "Nơi nhận";
                case "noi-nhan-item": return "dòng danh sách Nơi nhận";
                case "quyen-han": return "quyền hạn người ký";
                case "phu-luc": return "Phụ lục";
                case "phu-luc-tieu-de": return "tên phụ lục";
                case "phu-luc-ghi-chu": return "ghi chú phụ lục";
                case "apa-body": return "đoạn thân bài APA";
                case "apa-heading": return "tiêu đề (giữ canh lề)";
                case "apa-ref-heading": return "tiêu đề danh mục tham khảo";
                case "apa-ref-entry": return "mục tài liệu tham khảo";
                default: return key;
            }
        }

        public static string GuideShort(StandardId standard)
        {
            if (standard == StandardId.Apa)
                return "A4 · lề 2,54 cm · Times New Roman 12 · giãn dòng đôi · thụt đầu dòng 1,27 cm · canh trái";
            if (standard == StandardId.Admin)
                return "A4 · lề T/D 2 cm, trái 3 cm, phải 1,6 cm · Times New Roman 14 · giãn dòng 1,5 · thụt đầu dòng 1 cm";
            return "Gạch dài → “-” · nháy thẳng → nháy cong · “&” → “và” · bỏ phẩy trước “và” · nháy đơn cong khi trích lồng";
        }

        public static string[] GuideBullets(StandardId standard)
        {
            if (standard == StandardId.Apa)
            {
                return new[]
                {
                    "Khổ A4, lề đều 2,54 cm (1 inch); Times New Roman 12, màu đen.",
                    "Thân bài canh trái (không canh đều), giãn dòng đôi, không thêm khoảng cách trước/sau đoạn, thụt đầu dòng 1,27 cm (0,5 inch).",
                    "Đoạn đã canh giữa hoặc in đậm toàn đoạn được xem là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có (chỉ chuẩn hóa phông, giãn dòng, khoảng cách đoạn).",
                    "Mục “Tài liệu tham khảo” / “References”: canh giữa, in đậm; các mục sau đó thụt treo 1,27 cm (hanging indent), canh trái, giãn dòng đôi.",
                    "Số trang ở góc trên bên phải, cỡ 12, có ở mọi trang — chỉ thêm khi header/footer đang trống và tài liệu có một section.",
                    "Không tự dựng trang bìa, không tự phân cấp tiêu đề, không tự đánh số bảng/hình, không tự sửa nội dung danh mục tài liệu tham khảo."
                };
            }
            if (standard == StandardId.Admin)
            {
                return new[]
                {
                    "Khổ A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm (mặc định trong khoảng Nghị định cho phép).",
                    "Times New Roman, màu đen, cỡ 14; thân bài canh đều hai lề, giãn dòng 1,5, cách đoạn 6 pt, thụt đầu dòng 1 cm.",
                    "Nhận diện và định dạng: Quốc hiệu (13 đậm), Tiêu ngữ (14 đậm), địa danh ngày tháng (14 nghiêng), Số/Ký hiệu (13), V/v (13), tên loại + trích yếu “Về việc…” (14 đậm), Kính gửi, Nơi nhận (12 đậm nghiêng; danh sách 11), quyền hạn ký (TM./KT./TL./TƯQ./Q. — 14 đậm), Phụ lục.",
                    "Số trang: canh giữa lề trên, cỡ 13, bắt đầu từ 1 và ẩn ở trang đầu — chỉ thêm khi header/footer đang trống và tài liệu có một section.",
                    "Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không tự sắp xếp lại bảng/biểu, không tự tạo chỗ ký."
                };
            }
            return new[]
            {
                "V01 — gạch dài (—, –), dấu trừ (−) và biến thể gạch ngang → gạch nối ngắn -.",
                "V02 — nháy kép thẳng \"…\" → nháy kép cong “…”.",
                "V03 — “&” → “và” trong phần tiếng Việt; giữ trong tên/viết tắt tiếng Anh như R&D, Johnson & Johnson.",
                "V04 — bỏ phẩy trước “và”: “A, B, và C” → “A, B và C”.",
                "V05 — trích lồng dùng nháy đơn cong ‘…’ bên trong nháy kép.",
                "Không sửa nội dung trích nguyên văn, code, URL hay tiếng Anh; một số tên riêng tiếng Anh được giữ “&” theo quy tắc nhận diện."
            };
        }
    }
}
