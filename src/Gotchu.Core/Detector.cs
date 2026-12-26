using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;
using System.Text.RegularExpressions;

namespace Gotchu.Core
{
    /// <summary>Nhận diện loại văn bản theo dấu hiệu từ khóa (heuristic, có thể chọn tay).</summary>
    public static class Detector
    {
        private sealed class Signal
        {
            public Regex Pattern;
            public double Weight;
            public string Label;
            public bool Repeatable;
        }

        private sealed class SignalScore
        {
            public double Score;
            public int Hits;
            public List<string> Labels = new List<string>();
        }

        private static readonly Signal[] AdminSignals =
        {
            new Signal { Pattern = new Regex(@"cong hoa xa hoi chu nghia viet nam", RegexOptions.Compiled), Weight = 6, Label = "Quốc hiệu Việt Nam" },
            new Signal { Pattern = new Regex(@"doc lap\s*-\s*tu do\s*-\s*hanh phuc", RegexOptions.Compiled), Weight = 5, Label = "Tiêu ngữ \"Độc lập - Tự do - Hạnh phúc\"" },
            new Signal { Pattern = new Regex(@"(^|\n)\s*so\s*:", RegexOptions.Compiled), Weight = 2, Label = "dòng \"Số:\"" },
            new Signal { Pattern = new Regex(@"\bkinh gui\s*:", RegexOptions.Compiled), Weight = 2, Label = "\"Kính gửi:\"" },
            new Signal { Pattern = new Regex(@"\bnoi nhan\s*:", RegexOptions.Compiled), Weight = 2, Label = "\"Nơi nhận:\"" },
            new Signal { Pattern = new Regex(@"\b(quyet dinh|to trinh|cong van|bao cao|ke hoach|thong bao|bien ban|giay moi|du an|thuyet minh|de an|phuong an|chuong trinh|quy che|quy dinh|chi thi|nghi quyet)\b", RegexOptions.Compiled), Weight = 1.5, Label = "tên loại văn bản hành chính" },
            new Signal { Pattern = new Regex(@"\b(uy ban nhan dan|hoi dong nhan dan|bo truong|thu tuong|co quan|don vi|can cu)\b", RegexOptions.Compiled), Weight = 0.75, Label = "cụm từ hành chính" }
        };

        private static readonly Signal[] AcademicSignals =
        {
            new Signal { Pattern = new Regex(@"\btai lieu tham khao\b", RegexOptions.Compiled), Weight = 5, Label = "mục \"Tài liệu tham khảo\"" },
            new Signal { Pattern = new Regex(@"(^|\n)\s*(references|reference list|bibliography)\s*(\n|$)", RegexOptions.Compiled), Weight = 4, Label = "mục \"References\"" },
            new Signal { Pattern = new Regex(@"\bdoi\s*:|\bhttps?://(dx\.)?doi\.org/", RegexOptions.Compiled), Weight = 2, Label = "DOI" },
            new Signal { Pattern = new Regex(@"\bet al\.?", RegexOptions.Compiled), Weight = 1.5, Label = "\"et al.\"" },
            new Signal { Pattern = new Regex(@"\(\s*[^()\n]{1,80},\s*(19|20)\d{2}[a-z]?\s*(,\s*(tr\.|p\.|pp\.)\s*[\d–-]+)?\s*\)", RegexOptions.Compiled), Weight = 2, Label = "trích dẫn (Tác giả, năm)", Repeatable = true },
            new Signal { Pattern = new Regex(@"\b(luan van|luan an|khoa luan|bai bao|nghien cuu|tap chi|hoc thuat|phuong phap nghien cuu|apa)\b", RegexOptions.Compiled), Weight = 0.75, Label = "từ khóa học thuật" },
            new Signal { Pattern = new Regex(@"(^|\n)\s*pp\.\s*\d+", RegexOptions.Compiled), Weight = 1, Label = "\"pp.\" + số trang" }
        };

        public static string FoldVietnamese(string input)
        {
            if (string.IsNullOrEmpty(input)) return "";
            string decomposed = input.Normalize(NormalizationForm.FormD);
            StringBuilder sb = new StringBuilder(decomposed.Length);
            for (int i = 0; i < decomposed.Length; i++)
            {
                char c = decomposed[i];
                if (c == 'đ' || c == 'Đ')
                {
                    sb.Append('d');
                    continue;
                }
                UnicodeCategory cat = CharUnicodeInfo.GetUnicodeCategory(c);
                if (cat == UnicodeCategory.NonSpacingMark) continue;
                sb.Append(c);
            }
            return sb.ToString().ToLowerInvariant();
        }

        private static SignalScore Score(string folded, Signal[] signals)
        {
            SignalScore result = new SignalScore();
            for (int i = 0; i < signals.Length; i++)
            {
                Signal signal = signals[i];
                int matches = signal.Pattern.Matches(folded).Count;
                if (matches == 0) continue;
                result.Hits++;
                int repeat = signal.Repeatable ? Math.Min(matches, 3) : 1;
                result.Score += signal.Weight * repeat;
                result.Labels.Add(signal.Label);
            }
            return result;
        }

        public static DetectionResult Detect(string rawText)
        {
            string sample = rawText ?? "";
            if (sample.Length > 60000) sample = sample.Substring(0, 60000);
            string folded = FoldVietnamese(sample);
            StringBuilder dashFixed = new StringBuilder(folded.Length);
            for (int i = 0; i < folded.Length; i++)
            {
                char c = folded[i];
                dashFixed.Append(c == '–' || c == '—' || c == '−' ? '-' : c);
            }
            folded = dashFixed.ToString();

            SignalScore admin = Score(folded, AdminSignals);
            SignalScore academic = Score(folded, AcademicSignals);

            StandardId standard = StandardId.General;
            if (admin.Score >= 5.5 && admin.Score >= academic.Score)
            {
                standard = StandardId.Admin;
            }
            else if (academic.Score >= 5 && academic.Score > admin.Score)
            {
                standard = StandardId.Apa;
            }
            else if (admin.Score >= 4 && admin.Hits >= 2 && academic.Score < 5)
            {
                standard = StandardId.Admin;
            }

            double winningScore = standard == StandardId.Admin ? admin.Score : (standard == StandardId.Apa ? academic.Score : 0);
            string confidence = standard == StandardId.General ? "low" : (winningScore >= 8 ? "high" : "medium");

            DetectionResult result = new DetectionResult();
            result.Standard = standard;
            result.Confidence = confidence;
            result.AdminScore = Math.Round(admin.Score, 2);
            result.AcademicScore = Math.Round(academic.Score, 2);
            result.AdminReasons = admin.Labels;
            result.AcademicReasons = academic.Labels;
            return result;
        }

        public static List<string> ReasonsFor(DetectionResult detection)
        {
            if (detection == null) return new List<string>();
            if (detection.Standard == StandardId.Admin) return detection.AdminReasons;
            if (detection.Standard == StandardId.Apa) return detection.AcademicReasons;
            return new List<string>();
        }
    }
}
