using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;
using System.Text.RegularExpressions;

namespace Gotchu.Core
{
    /// <summary>
    /// Quy tắc ký tự và dấu câu: V01–V05 (Quy định chung, Hành chính) và APA 7.
    /// Bản C# port 1-1 từ bộ quy tắc đã kiểm thử của Gọt Chữ.
    /// </summary>
    public static class Normalizer
    {
        private static readonly Regex CommaBeforeVaRegex =
            new Regex(@",\s*[vV]à(?![\p{L}\p{N}])", RegexOptions.Compiled);

        private static readonly Regex LeftWordRegex =
            new Regex(@"(?<![\p{L}\p{N}])([A-Za-z][A-Za-z.'’\-]*)\s*$", RegexOptions.Compiled);

        private static readonly Regex RightWordRegex =
            new Regex(@"^\s*([A-Za-z][A-Za-z.'’\-]*)(?![\p{L}\p{N}])", RegexOptions.Compiled);

        private static readonly Regex NumericRangeRegex =
            new Regex(@"(\p{N})[ \t]*[-\u2013][ \t]*(\p{N})", RegexOptions.Compiled);

        private static readonly Regex PhoneRegex =
            new Regex(@"\b0\d{1,4}[- ]\d{3,4}[- ]\d{3,4}\b", RegexOptions.Compiled);

        private const string OpenBeforeChars = "([{“‘-–—/";
        private const string CloseAfterChars = ".,;:!?…)]}”’";
        private const string AmpRightBoundaryChars = ")]},.;:!?”’";

        private static bool IsLongDash(char c)
        {
            return (c >= '\u2010' && c <= '\u2015') || c == '\u2212' || c == '\uFE58' || c == '\uFE63' || c == '\uFF0D';
        }

        private static bool IsWordChar(char c)
        {
            if (c == '\0') return false;
            return char.IsLetterOrDigit(c) || CharUnicodeInfo.GetUnicodeCategory(c) == UnicodeCategory.NonSpacingMark;
        }

        private static bool IsSpaceChar(char c)
        {
            return c != '\0' && char.IsWhiteSpace(c);
        }

        private static bool IsOpenBefore(char prev)
        {
            return prev == '\0' || IsSpaceChar(prev) || OpenBeforeChars.IndexOf(prev) >= 0;
        }

        private static bool IsCloseAfter(char next)
        {
            return next == '\0' || IsSpaceChar(next) || CloseAfterChars.IndexOf(next) >= 0;
        }

        private static bool IsAsciiDigit(char c)
        {
            return c >= '0' && c <= '9';
        }

        private static bool IsAsciiAlnum(char c)
        {
            return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        }

        public static string NormalizeDashes(string input, out int count)
        {
            count = 0;
            if (string.IsNullOrEmpty(input)) return input ?? "";
            StringBuilder sb = new StringBuilder(input.Length);
            for (int i = 0; i < input.Length; i++)
            {
                char c = input[i];
                if (IsLongDash(c))
                {
                    sb.Append('-');
                    count++;
                }
                else
                {
                    sb.Append(c);
                }
            }
            return sb.ToString();
        }

        /// <summary>V02 + V05: nháy thẳng → nháy cong, xử lý trích lồng.</summary>
        public static string NormalizeQuotes(string input, out int count)
        {
            count = 0;
            if (string.IsNullOrEmpty(input)) return input ?? "";

            StringBuilder sb = new StringBuilder(input.Length + 8);
            bool doubleOpen = false;
            bool nestedSingleOpen = false;
            bool topSingle = false;

            for (int i = 0; i < input.Length; i++)
            {
                char ch = input[i];
                char prev = i > 0 ? input[i - 1] : '\0';
                char next = i + 1 < input.Length ? input[i + 1] : '\0';

                if (ch == '"')
                {
                    bool openBefore = IsOpenBefore(prev);
                    bool closeAfter = IsCloseAfter(next);
                    bool looksOpen = openBefore && !closeAfter;
                    bool looksClose = prev != '\0' && !IsSpaceChar(prev) && closeAfter;

                    if (!doubleOpen)
                    {
                        if (looksClose && !openBefore)
                        {
                            sb.Append('”');
                        }
                        else
                        {
                            sb.Append('“');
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
                        sb.Append(nestedOpenAgain ? '‘' : '’');
                        nestedSingleOpen = nestedOpenAgain;
                        count++;
                        continue;
                    }

                    if (looksOpen && !looksClose)
                    {
                        sb.Append('‘');
                        nestedSingleOpen = true;
                        count++;
                        continue;
                    }

                    sb.Append('”');
                    doubleOpen = false;
                    topSingle = false;
                    count++;
                    continue;
                }

                if (ch == '\'')
                {
                    // Apostrophe trong từ tiếng Anh: giữ nguyên ký tự thẳng.
                    if (IsWordChar(prev) && IsWordChar(next))
                    {
                        sb.Append('\'');
                        continue;
                    }

                    // '90s… : apostrophe đầu từ.
                    if (next != '\0' && IsAsciiDigit(next) && IsOpenBefore(prev))
                    {
                        sb.Append('\'');
                        continue;
                    }

                    // 'n' trong "rock 'n' roll".
                    if ((next == 'n' || next == 'N') && i + 2 < input.Length && input[i + 2] == '\'' &&
                        (i + 3 >= input.Length || !IsWordChar(input[i + 3])))
                    {
                        sb.Append('\'');
                        continue;
                    }

                    bool openBefore = IsOpenBefore(prev);
                    bool closeAfter = IsCloseAfter(next);
                    bool looksOpen = openBefore && next != '\0' && !IsSpaceChar(next);
                    bool looksClose = prev != '\0' && !IsSpaceChar(prev) && closeAfter;

                    if (nestedSingleOpen)
                    {
                        if (looksClose || !looksOpen)
                        {
                            sb.Append('’');
                            nestedSingleOpen = false;
                        }
                        else
                        {
                            sb.Append('‘');
                        }
                        count++;
                        continue;
                    }

                    if (topSingle && doubleOpen)
                    {
                        if (looksClose || !looksOpen)
                        {
                            sb.Append('”');
                            doubleOpen = false;
                            topSingle = false;
                        }
                        else
                        {
                            sb.Append('‘');
                            nestedSingleOpen = true;
                        }
                        count++;
                        continue;
                    }

                    if (IsWordChar(prev) && !looksOpen)
                    {
                        sb.Append('\'');
                        continue;
                    }

                    if (!doubleOpen)
                    {
                        if (looksClose && !looksOpen)
                        {
                            sb.Append('\'');
                            continue;
                        }
                        sb.Append('“');
                        doubleOpen = true;
                        topSingle = true;
                        nestedSingleOpen = false;
                        count++;
                        continue;
                    }

                    if (looksOpen)
                    {
                        sb.Append('‘');
                        nestedSingleOpen = true;
                        count++;
                        continue;
                    }

                    sb.Append('\'');
                    continue;
                }

                if (ch == '“')
                {
                    if (!doubleOpen)
                    {
                        sb.Append('“');
                        doubleOpen = true;
                        topSingle = false;
                        nestedSingleOpen = false;
                    }
                    else if (!nestedSingleOpen)
                    {
                        sb.Append('‘');
                        nestedSingleOpen = true;
                        count++;
                    }
                    else
                    {
                        sb.Append('‘');
                    }
                    continue;
                }

                if (ch == '”')
                {
                    if (nestedSingleOpen)
                    {
                        sb.Append('’');
                        nestedSingleOpen = false;
                        count++;
                    }
                    else
                    {
                        sb.Append('”');
                        doubleOpen = false;
                        topSingle = false;
                    }
                    continue;
                }

                if (ch == '‘')
                {
                    if (!doubleOpen)
                    {
                        sb.Append('“');
                        doubleOpen = true;
                        topSingle = true;
                        nestedSingleOpen = false;
                        count++;
                    }
                    else
                    {
                        sb.Append('‘');
                        nestedSingleOpen = true;
                    }
                    continue;
                }

                if (ch == '’')
                {
                    if (nestedSingleOpen)
                    {
                        sb.Append('’');
                        nestedSingleOpen = false;
                    }
                    else if (topSingle && doubleOpen)
                    {
                        sb.Append('”');
                        doubleOpen = false;
                        topSingle = false;
                    }
                    else
                    {
                        sb.Append('’');
                    }
                    continue;
                }

                sb.Append(ch);
            }

            return sb.ToString();
        }

        private static bool ShouldKeepAmpersand(string text, int index)
        {
            char prev = index > 0 ? text[index - 1] : '\0';
            char next = index + 1 < text.Length ? text[index + 1] : '\0';

            // Token dính liền kiểu R&D, P&G, AT&T, M&A, Q&A, URL ?a=1&b=2.
            if (IsAsciiAlnum(prev) && IsAsciiAlnum(next)) return true;

            Match left = LeftWordRegex.Match(text.Substring(0, index));
            Match right = RightWordRegex.Match(text.Substring(index + 1));
            if (!left.Success || !right.Success) return false;

            string leftWord = left.Groups[1].Value;
            string rightWord = right.Groups[1].Value;
            bool leftCap = leftWord.Length > 0 && leftWord[0] >= 'A' && leftWord[0] <= 'Z';
            bool rightCap = rightWord.Length > 0 && rightWord[0] >= 'A' && rightWord[0] <= 'Z';
            bool leftLower = leftWord.IndexOfAny("abcdefghijklmnopqrstuvwxyz".ToCharArray()) >= 0;
            bool rightLower = rightWord.IndexOfAny("abcdefghijklmnopqrstuvwxyz".ToCharArray()) >= 0;

            return leftCap && rightCap && (leftLower || rightLower);
        }

        /// <summary>V03: thay & bằng "và" trong phần tiếng Việt, giữ & trong tên/viết tắt tiếng Anh.</summary>
        public static string NormalizeAmpersands(string input, out int count)
        {
            count = 0;
            if (string.IsNullOrEmpty(input) || input.IndexOf('&') < 0) return input ?? "";

            StringBuilder sb = new StringBuilder(input.Length + 8);
            for (int i = 0; i < input.Length; i++)
            {
                char ch = input[i];
                if (ch != '&' || ShouldKeepAmpersand(input, i))
                {
                    sb.Append(ch);
                    continue;
                }

                char prev = i > 0 ? input[i - 1] : '\0';
                char next = i + 1 < input.Length ? input[i + 1] : '\0';
                bool leftBoundary = IsOpenBefore(prev);
                bool rightBoundary = next == '\0' || char.IsWhiteSpace(next) ||
                                     AmpRightBoundaryChars.IndexOf(next) >= 0 || next == ',';
                bool atStart = input.Substring(0, i).Trim().Length == 0;

                if (!leftBoundary) sb.Append(' ');
                sb.Append(atStart ? "Và" : "và");
                if (!rightBoundary) sb.Append(' ');
                count++;
            }
            return sb.ToString();
        }

        /// <summary>V04: bỏ dấu phẩy trước "và".</summary>
        public static string NormalizeCommaBeforeVa(string input, out int count)
        {
            count = 0;
            if (string.IsNullOrEmpty(input)) return input ?? "";
            int local = 0;
            string result = CommaBeforeVaRegex.Replace(input, delegate(Match match)
            {
                local++;
                return " và";
            });
            count = local;
            return result;
        }

        /// <summary>APA 7: khoảng số / khoảng trang dùng en dash, bỏ qua số điện thoại.</summary>
        public static string NormalizeNumericRanges(string input, out int count)
        {
            count = 0;
            if (string.IsNullOrEmpty(input)) return input ?? "";

            List<int[]> protectedRanges = new List<int[]>();
            foreach (Match phone in PhoneRegex.Matches(input))
            {
                protectedRanges.Add(new[] { phone.Index, phone.Index + phone.Length });
            }

            StringBuilder sb = new StringBuilder(input.Length + 4);
            int lastIndex = 0;
            foreach (Match match in NumericRangeRegex.Matches(input))
            {
                int start = match.Index;
                int end = start + match.Length;
                bool insideProtected = false;
                for (int i = 0; i < protectedRanges.Count; i++)
                {
                    if (start >= protectedRanges[i][0] && end <= protectedRanges[i][1])
                    {
                        insideProtected = true;
                        break;
                    }
                }
                if (insideProtected) continue;

                string replacement = match.Groups[1].Value + "–" + match.Groups[2].Value;
                if (match.Value == replacement) continue;

                sb.Append(input, lastIndex, start - lastIndex);
                sb.Append(replacement);
                lastIndex = end;
                count++;
            }
            sb.Append(input, lastIndex, input.Length - lastIndex);
            return sb.ToString();
        }

        public static NormalizeResult NormalizeText(string input, StandardId standard)
        {
            NormalizeResult result = new NormalizeResult();
            if (string.IsNullOrEmpty(input))
            {
                result.Text = input ?? "";
                return result;
            }

            string text = input;
            int n;

            if (standard == StandardId.Apa)
            {
                text = NormalizeQuotes(text, out n);
                result.Counts.Quote = n;
                text = NormalizeNumericRanges(text, out n);
                result.Counts.PageRange = n;
                result.Text = text;
                return result;
            }

            text = NormalizeDashes(text, out n);
            result.Counts.Dash = n;
            text = NormalizeAmpersands(text, out n);
            result.Counts.Ampersand = n;
            // V04 chạy sau V03 để "A, & B" cũng thành "A và B".
            text = NormalizeCommaBeforeVa(text, out n);
            result.Counts.CommaBeforeVa = n;
            text = NormalizeQuotes(text, out n);
            result.Counts.Quote = n;
            result.Text = text;
            return result;
        }

        /// <summary>Chuẩn hóa văn bản nhiều dòng; mỗi dòng độc lập, xuống dòng chuẩn hóa thành \n.</summary>
        public static NormalizeResult NormalizeBlock(string input, StandardId standard)
        {
            NormalizeResult total = new NormalizeResult();
            if (string.IsNullOrEmpty(input))
            {
                total.Text = input ?? "";
                return total;
            }

            StringBuilder sb = new StringBuilder(input.Length + 8);
            int i = 0;
            while (i <= input.Length)
            {
                int lineStart = i;
                while (i < input.Length && input[i] != '\r' && input[i] != '\n') i++;
                string line = input.Substring(lineStart, i - lineStart);
                NormalizeResult one = NormalizeText(line, standard);
                total.Counts.Add(one.Counts);
                sb.Append(one.Text);

                if (i >= input.Length) break;
                if (input[i] == '\r' && i + 1 < input.Length && input[i + 1] == '\n') i += 2;
                else i += 1;
                sb.Append('\n');
                if (i == input.Length) break;
            }

            total.Text = sb.ToString();
            return total;
        }
    }
}
