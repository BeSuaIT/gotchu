#include "gotchu_core.h"
#include "text_util.h"

namespace gotchu {

namespace {

struct Op
{
    wchar_t kind; // '=' equal, '-' delete, '+' insert
    wchar_t ch;
};

static std::vector<Op> backtrack(const std::vector<std::vector<int>>& trace, const std::wstring& a,
                                 const std::wstring& b, int n, int m, int offset)
{
    int x = n;
    int y = m;
    std::vector<Op> reversed;

    for (int d = (int)trace.size() - 1; d > 0; d--)
    {
        const std::vector<int>& v = trace[(size_t)d];
        int k = x - y;
        int prevK;
        if (k == -d || (k != d && v[(size_t)(offset + k - 1)] < v[(size_t)(offset + k + 1)]))
            prevK = k + 1;
        else
            prevK = k - 1;

        int prevX = v[(size_t)(offset + prevK)];
        int prevY = prevX - prevK;

        while (x > prevX && y > prevY)
        {
            Op op = { L'=', a[(size_t)(x - 1)] };
            reversed.push_back(op);
            x--;
            y--;
        }

        if (x == prevX)
        {
            Op op = { L'+', b[(size_t)(y - 1)] };
            reversed.push_back(op);
            y--;
        }
        else
        {
            Op op = { L'-', a[(size_t)(x - 1)] };
            reversed.push_back(op);
            x--;
        }
    }

    while (x > 0 && y > 0)
    {
        Op op = { L'=', a[(size_t)(x - 1)] };
        reversed.push_back(op);
        x--;
        y--;
    }
    while (x > 0)
    {
        Op op = { L'-', a[(size_t)(x - 1)] };
        reversed.push_back(op);
        x--;
    }
    while (y > 0)
    {
        Op op = { L'+', b[(size_t)(y - 1)] };
        reversed.push_back(op);
        y--;
    }

    std::reverse(reversed.begin(), reversed.end());
    return reversed;
}

static std::vector<Op> myersOps(const std::wstring& a, const std::wstring& b)
{
    int n = (int)a.size();
    int m = (int)b.size();
    std::vector<Op> result;
    if (n == 0)
    {
        for (int i = 0; i < m; i++) { Op op = { L'+', b[(size_t)i] }; result.push_back(op); }
        return result;
    }
    if (m == 0)
    {
        for (int i = 0; i < n; i++) { Op op = { L'-', a[(size_t)i] }; result.push_back(op); }
        return result;
    }

    int max = n + m;
    int offset = max + 1;
    int size = 2 * max + 3;
    std::vector<int> v((size_t)size, 0);
    v[(size_t)(offset + 1)] = 0;
    std::vector<std::vector<int>> trace;

    for (int d = 0; d <= max; d++)
    {
        trace.push_back(v);
        for (int k = -d; k <= d; k += 2)
        {
            int x;
            if (k == -d || (k != d && v[(size_t)(offset + k - 1)] < v[(size_t)(offset + k + 1)]))
                x = v[(size_t)(offset + k + 1)];
            else
                x = v[(size_t)(offset + k - 1)] + 1;
            int y = x - k;
            while (x < n && y < m && a[(size_t)x] == b[(size_t)y])
            {
                x++;
                y++;
            }
            v[(size_t)(offset + k)] = x;
            if (x >= n && y >= m)
                return backtrack(trace, a, b, n, m, offset);
        }
    }
    return result;
}

} // namespace

std::vector<Hunk> hunkDiff(const std::wstring& oldText, const std::wstring& newText)
{
    std::vector<Hunk> hunks;
    if (oldText == newText) return hunks;

    // Cắt tiền tố / hậu tố chung để giảm kích thước bài toán.
    int prefix = 0;
    int minLen = (int)std::min(oldText.size(), newText.size());
    while (prefix < minLen && oldText[(size_t)prefix] == newText[(size_t)prefix]) prefix++;

    int oldEnd = (int)oldText.size();
    int newEnd = (int)newText.size();
    while (oldEnd > prefix && newEnd > prefix &&
           oldText[(size_t)oldEnd - 1] == newText[(size_t)newEnd - 1])
    {
        oldEnd--;
        newEnd--;
    }

    std::wstring a = oldText.substr((size_t)prefix, (size_t)(oldEnd - prefix));
    std::wstring b = newText.substr((size_t)prefix, (size_t)(newEnd - prefix));
    std::vector<Op> ops = myersOps(a, b);

    bool hasCurrent = false;
    Hunk current;
    int oldIndex = prefix;

    for (size_t i = 0; i < ops.size(); i++)
    {
        const Op& op = ops[i];
        if (op.kind == L'=')
        {
            if (hasCurrent)
            {
                hunks.push_back(current);
                hasCurrent = false;
            }
            oldIndex++;
        }
        else if (op.kind == L'-')
        {
            if (!hasCurrent) { current = Hunk(oldIndex, oldIndex, L""); hasCurrent = true; }
            oldIndex++;
            current.end = oldIndex;
        }
        else
        {
            if (!hasCurrent) { current = Hunk(oldIndex, oldIndex, L""); hasCurrent = true; }
            current.text.push_back(op.ch);
        }
    }
    if (hasCurrent) hunks.push_back(current);
    return hunks;
}

} // namespace gotchu
