using System;
using System.Collections.Generic;

namespace Gotchu.Core
{
    /// <summary>
    /// Myers diff theo ký tự, trả về các hunk tối thiểu cần thay đổi.
    /// Dùng để chỉ sửa đúng đoạn ký tự đích trong tài liệu Word.
    /// </summary>
    public static class Diff
    {
        private struct Op
        {
            public char Kind; // '=' equal, '-' delete, '+' insert
            public char Ch;
        }

        public static List<Hunk> Hunk(string oldText, string newText)
        {
            if (oldText == null) oldText = "";
            if (newText == null) newText = "";
            List<Hunk> hunks = new List<Hunk>();
            if (oldText == newText) return hunks;

            // Cắt tiền tố / hậu tố chung để giảm kích thước bài toán.
            int prefix = 0;
            int minLen = Math.Min(oldText.Length, newText.Length);
            while (prefix < minLen && oldText[prefix] == newText[prefix]) prefix++;

            int oldEnd = oldText.Length;
            int newEnd = newText.Length;
            while (oldEnd > prefix && newEnd > prefix && oldText[oldEnd - 1] == newText[newEnd - 1])
            {
                oldEnd--;
                newEnd--;
            }

            string a = oldText.Substring(prefix, oldEnd - prefix);
            string b = newText.Substring(prefix, newEnd - prefix);
            List<Op> ops = MyersOps(a, b);

            Hunk current = null;
            int oldIndex = prefix;

            for (int i = 0; i < ops.Count; i++)
            {
                Op op = ops[i];
                if (op.Kind == '=')
                {
                    if (current != null)
                    {
                        hunks.Add(current);
                        current = null;
                    }
                    oldIndex++;
                }
                else if (op.Kind == '-')
                {
                    if (current == null) current = new Hunk(oldIndex, oldIndex, "");
                    oldIndex++;
                    current.End = oldIndex;
                }
                else
                {
                    if (current == null) current = new Hunk(oldIndex, oldIndex, "");
                    current.Text += op.Ch;
                }
            }
            if (current != null) hunks.Add(current);
            return hunks;
        }

        private static List<Op> MyersOps(string a, string b)
        {
            int n = a.Length;
            int m = b.Length;
            List<Op> result = new List<Op>();
            if (n == 0)
            {
                for (int i = 0; i < m; i++) result.Add(new Op { Kind = '+', Ch = b[i] });
                return result;
            }
            if (m == 0)
            {
                for (int i = 0; i < n; i++) result.Add(new Op { Kind = '-', Ch = a[i] });
                return result;
            }

            int max = n + m;
            int offset = max + 1;
            int size = 2 * max + 3;
            int[] v = new int[size];
            v[offset + 1] = 0;
            List<int[]> trace = new List<int[]>();

            for (int d = 0; d <= max; d++)
            {
                trace.Add((int[])v.Clone());
                for (int k = -d; k <= d; k += 2)
                {
                    int x;
                    if (k == -d || (k != d && v[offset + k - 1] < v[offset + k + 1]))
                    {
                        x = v[offset + k + 1];
                    }
                    else
                    {
                        x = v[offset + k - 1] + 1;
                    }
                    int y = x - k;
                    while (x < n && y < m && a[x] == b[y])
                    {
                        x++;
                        y++;
                    }
                    v[offset + k] = x;
                    if (x >= n && y >= m)
                    {
                        return Backtrack(trace, a, b, n, m, offset);
                    }
                }
            }
            return result;
        }

        private static List<Op> Backtrack(List<int[]> trace, string a, string b, int n, int m, int offset)
        {
            int x = n;
            int y = m;
            List<Op> reversed = new List<Op>();

            for (int d = trace.Count - 1; d > 0; d--)
            {
                int[] v = trace[d];
                int k = x - y;
                int prevK;
                if (k == -d || (k != d && v[offset + k - 1] < v[offset + k + 1]))
                    prevK = k + 1;
                else
                    prevK = k - 1;

                int prevX = v[offset + prevK];
                int prevY = prevX - prevK;

                while (x > prevX && y > prevY)
                {
                    reversed.Add(new Op { Kind = '=', Ch = a[x - 1] });
                    x--;
                    y--;
                }

                if (x == prevX)
                {
                    reversed.Add(new Op { Kind = '+', Ch = b[y - 1] });
                    y--;
                }
                else
                {
                    reversed.Add(new Op { Kind = '-', Ch = a[x - 1] });
                    x--;
                }
            }

            while (x > 0 && y > 0)
            {
                reversed.Add(new Op { Kind = '=', Ch = a[x - 1] });
                x--;
                y--;
            }
            while (x > 0)
            {
                reversed.Add(new Op { Kind = '-', Ch = a[x - 1] });
                x--;
            }
            while (y > 0)
            {
                reversed.Add(new Op { Kind = '+', Ch = b[y - 1] });
                y--;
            }

            reversed.Reverse();
            return reversed;
        }
    }
}
