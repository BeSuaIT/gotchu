#include "util.h"
#include "../core/text_util.h"
#include <shlobj.h>
#include <bcrypt.h>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

using namespace gotchu;

namespace util {

std::wstring utf8ToWide(const std::string& s)
{
    if (s.empty()) return L"";
    int need = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (need <= 0) return L"";
    std::wstring out((size_t)need, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], need);
    return out;
}

std::string wideToUtf8(const std::wstring& s)
{
    if (s.empty()) return "";
    int need = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    if (need <= 0) return "";
    std::string out((size_t)need, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], need, nullptr, nullptr);
    return out;
}

std::wstring getEnv(const wchar_t* name)
{
    DWORD need = GetEnvironmentVariableW(name, nullptr, 0);
    if (need == 0) return L"";
    std::wstring buf((size_t)need, L'\0');
    DWORD got = GetEnvironmentVariableW(name, &buf[0], need);
    if (got == 0) return L"";
    buf.resize((size_t)got);
    return buf;
}

std::wstring getLocalAppData()
{
    wchar_t buf[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, buf)))
        return buf;
    std::wstring env = getEnv(L"LOCALAPPDATA");
    return env;
}

std::wstring getTempDir()
{
    wchar_t buf[MAX_PATH + 2];
    DWORD n = GetTempPathW(MAX_PATH + 2, buf);
    if (n == 0) return L".";
    std::wstring s(buf, (size_t)n);
    while (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
    return s;
}

std::wstring modulePath(HMODULE module)
{
    std::wstring buf(MAX_PATH, L'\0');
    for (;;)
    {
        DWORD n = GetModuleFileNameW(module, &buf[0], (DWORD)buf.size());
        if (n == 0) return L"";
        if (n < buf.size() - 1 || buf.size() >= 32768)
        {
            buf.resize((size_t)n);
            return buf;
        }
        buf.resize(buf.size() * 2);
    }
}

std::wstring parentDir(const std::wstring& path)
{
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return L"";
    return path.substr(0, pos);
}

std::wstring moduleDir(HMODULE module)
{
    return parentDir(modulePath(module));
}

std::wstring pathJoin(const std::wstring& a, const std::wstring& b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    wchar_t last = a.back();
    if (last == L'\\' || last == L'/') return a + b;
    return a + L"\\" + b;
}

std::wstring fileName(const std::wstring& path)
{
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return path;
    return path.substr(pos + 1);
}

std::wstring fileExt(const std::wstring& path)
{
    std::wstring name = fileName(path);
    size_t pos = name.find_last_of(L'.');
    if (pos == std::wstring::npos) return L"";
    return name.substr(pos);
}

bool fileExists(const std::wstring& path)
{
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

bool dirExists(const std::wstring& path)
{
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool ensureDir(const std::wstring& path)
{
    if (path.empty()) return false;
    if (dirExists(path)) return true;
    std::wstring current;
    size_t n = path.size();
    for (size_t i = 0; i < n; i++)
    {
        wchar_t c = path[i];
        current.push_back(c);
        if (c == L'\\' || c == L'/' || i + 1 == n)
        {
            // Bỏ qua ổ đĩa "C:\" và UNC "\\server\share\" ở bước đầu.
            if (current.size() <= 3 && current.size() >= 2 && current[1] == L':') continue;
            if (current == L"\\\\" || current == L"\\") continue;
            if (!dirExists(current))
            {
                if (!CreateDirectoryW(current.c_str(), nullptr))
                {
                    DWORD err = GetLastError();
                    if (err != ERROR_ALREADY_EXISTS) return false;
                }
            }
        }
    }
    return dirExists(path);
}

bool readFileBytes(const std::wstring& path, std::vector<unsigned char>& data)
{
    data.clear();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    if (!GetFileSizeEx(h, &size) || size.QuadPart < 0 || size.QuadPart > 1024LL * 1024LL * 1024LL)
    {
        CloseHandle(h);
        return false;
    }
    data.resize((size_t)size.QuadPart);
    size_t offset = 0;
    while (offset < data.size())
    {
        DWORD chunk = (DWORD)std::min<size_t>(data.size() - offset, 1024 * 1024);
        DWORD got = 0;
        if (!ReadFile(h, data.data() + offset, chunk, &got, nullptr) || got == 0)
        {
            CloseHandle(h);
            data.clear();
            return false;
        }
        offset += got;
    }
    CloseHandle(h);
    return true;
}

bool writeFileBytes(const std::wstring& path, const void* data, size_t size)
{
    std::wstring dir = parentDir(path);
    if (!dir.empty() && !ensureDir(dir)) return false;
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const unsigned char* p = (const unsigned char*)data;
    size_t offset = 0;
    while (offset < size)
    {
        DWORD chunk = (DWORD)std::min<size_t>(size - offset, 1024 * 1024);
        DWORD written = 0;
        if (!WriteFile(h, p + offset, chunk, &written, nullptr) || written != chunk)
        {
            CloseHandle(h);
            return false;
        }
        offset += chunk;
    }
    CloseHandle(h);
    return true;
}

bool deleteFileForce(const std::wstring& path)
{
    if (DeleteFileW(path.c_str())) return true;
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    return DeleteFileW(path.c_str()) != 0;
}

bool removeDirRecursive(const std::wstring& path)
{
    if (!dirExists(path)) return true;
    std::wstring pattern = pathJoin(path, L"*");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    bool ok = true;
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            std::wstring child = pathJoin(path, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                if (!removeDirRecursive(child)) ok = false;
            }
            else
            {
                if (!deleteFileForce(child)) ok = false;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (!RemoveDirectoryW(path.c_str())) ok = false;
    return ok;
}

bool regKeyExists(HKEY root, const std::wstring& subKey, REGSAM extraFlags)
{
    HKEY h = nullptr;
    LONG r = RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ | extraFlags, &h);
    if (r == ERROR_SUCCESS)
    {
        RegCloseKey(h);
        return true;
    }
    return false;
}

std::wstring getRegString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, REGSAM extraFlags, bool* found)
{
    if (found) *found = false;
    HKEY h = nullptr;
    LONG r = RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ | extraFlags, &h);
    if (r != ERROR_SUCCESS) return L"";
    DWORD type = 0;
    DWORD bytes = 0;
    r = RegQueryValueExW(h, valueName, nullptr, &type, nullptr, &bytes);
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || bytes < 2)
    {
        RegCloseKey(h);
        return L"";
    }
    std::wstring buf(bytes / sizeof(wchar_t), L'\0');
    r = RegQueryValueExW(h, valueName, nullptr, &type, (LPBYTE)&buf[0], &bytes);
    RegCloseKey(h);
    if (r != ERROR_SUCCESS) return L"";
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    if (found) *found = true;
    return buf;
}

bool setRegString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, const std::wstring& value, REGSAM extraFlags)
{
    HKEY h = nullptr;
    LONG r = RegCreateKeyExW(root, subKey.c_str(), 0, nullptr, 0, KEY_WRITE | extraFlags, nullptr, &h, nullptr);
    if (r != ERROR_SUCCESS) return false;
    r = RegSetValueExW(h, valueName, 0, REG_SZ, (const BYTE*)value.c_str(),
                       (DWORD)((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return r == ERROR_SUCCESS;
}

bool setRegDword(HKEY root, const std::wstring& subKey, const wchar_t* valueName, DWORD value, REGSAM extraFlags)
{
    HKEY h = nullptr;
    LONG r = RegCreateKeyExW(root, subKey.c_str(), 0, nullptr, 0, KEY_WRITE | extraFlags, nullptr, &h, nullptr);
    if (r != ERROR_SUCCESS) return false;
    r = RegSetValueExW(h, valueName, 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
    RegCloseKey(h);
    return r == ERROR_SUCCESS;
}

bool deleteRegTree(HKEY root, const std::wstring& subKey, REGSAM extraFlags)
{
    HKEY h = nullptr;
    LONG r = RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ | KEY_WRITE | extraFlags, &h);
    if (r != ERROR_SUCCESS) return false;
    // RegDeleteTreeW không nhận cờ WOW64 trực tiếp khi mở HKCU? Nó xóa cây con theo handle đã mở (đúng view).
    LONG del = RegDeleteTreeW(h, nullptr);
    RegCloseKey(h);
    if (del == ERROR_SUCCESS) RegDeleteKeyExW(root, subKey.c_str(), extraFlags, 0);
    return del == ERROR_SUCCESS;
}

std::wstring win32ErrorText(DWORD error)
{
    if (error == 0) return L"";
    wchar_t* buf = nullptr;
    DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                             nullptr, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&buf, 0, nullptr);
    std::wstring msg;
    if (n > 0 && buf)
    {
        msg.assign(buf, n);
        LocalFree(buf);
        while (!msg.empty() && (msg.back() == L'\r' || msg.back() == L'\n' || msg.back() == L' ')) msg.pop_back();
    }
    if (msg.empty()) msg = L"#" + std::to_wstring(error);
    return msg;
}

std::wstring hresultText(HRESULT hr)
{
    if (HRESULT_FACILITY(hr) == FACILITY_WIN32)
        return win32ErrorText((DWORD)HRESULT_CODE(hr));
    wchar_t* buf = nullptr;
    DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                             nullptr, (DWORD)hr, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&buf, 0, nullptr);
    std::wstring msg;
    if (n > 0 && buf)
    {
        msg.assign(buf, n);
        LocalFree(buf);
        while (!msg.empty() && (msg.back() == L'\r' || msg.back() == L'\n' || msg.back() == L' ')) msg.pop_back();
    }
    if (msg.empty())
    {
        wchar_t tmp[32];
        swprintf(tmp, 32, L"HRESULT 0x%08X", (unsigned)hr);
        msg = tmp;
    }
    return msg;
}

std::wstring timestampNow()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[32];
    swprintf(buf, 32, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

static void parseVersionParts(const std::wstring& text, int parts[4])
{
    parts[0] = parts[1] = parts[2] = parts[3] = 0;
    size_t i = 0;
    while (i < text.size() && (text[i] == L'v' || text[i] == L'V' || text[i] == L' ')) i++;
    int index = 0;
    int value = 0;
    bool any = false;
    for (; i < text.size() && index < 4; i++)
    {
        wchar_t c = text[i];
        if (c >= L'0' && c <= L'9') { value = value * 10 + (c - L'0'); any = true; }
        else if (c == L'.')
        {
            parts[index++] = any ? value : 0;
            value = 0;
            any = false;
        }
        else break;
    }
    if (index < 4) parts[index] = any ? value : 0;
}

int compareVersions(const std::wstring& a, const std::wstring& b)
{
    int pa[4], pb[4];
    parseVersionParts(a, pa);
    parseVersionParts(b, pb);
    for (int i = 0; i < 4; i++)
    {
        if (pa[i] < pb[i]) return -1;
        if (pa[i] > pb[i]) return 1;
    }
    return 0;
}

bool appendLogLine(const std::wstring& path, const std::wstring& line)
{
    std::wstring dir = parentDir(path);
    if (!dir.empty()) ensureDir(dir);
    std::string bytes = wideToUtf8(line + L"\r\n");
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, bytes.data(), (DWORD)bytes.size(), &written, nullptr);
    CloseHandle(h);
    return ok && written == bytes.size();
}

namespace {

std::wstring stripInlineMarkdown(std::wstring s)
{
    // Ảnh: bỏ
    for (;;)
    {
        size_t b = s.find(L"![");
        if (b == std::wstring::npos) break;
        size_t close = s.find(L']', b + 2);
        if (close == std::wstring::npos) break;
        size_t paren = (close + 1 < s.size() && s[close + 1] == L'(') ? s.find(L')', close + 2) : std::wstring::npos;
        if (paren == std::wstring::npos) { s.erase(b, 2); continue; }
        s.erase(b, paren - b + 1);
    }
    // Liên kết [nhãn](url) -> nhãn
    for (;;)
    {
        size_t b = s.find(L'[');
        if (b == std::wstring::npos) break;
        size_t close = s.find(L']', b + 1);
        if (close == std::wstring::npos) break;
        if (close + 1 >= s.size() || s[close + 1] != L'(') { s[b] = L' '; continue; }
        size_t paren = s.find(L')', close + 2);
        if (paren == std::wstring::npos) break;
        s = s.substr(0, b) + s.substr(b + 1, close - b - 1) + s.substr(paren + 1);
    }
    struct Pair { const wchar_t* from; const wchar_t* to; };
    static const Pair kPairs[] = {
        { L"**", L"" }, { L"__", L"" }, { L"~~", L"" }, { L"`", L"" },
        { L"&amp;", L"&" }, { L"&lt;", L"<" }, { L"&gt;", L">" }, { L"&quot;", L"\"" },
        { L"&#39;", L"'" }
    };
    for (const Pair& p : kPairs)
    {
        size_t pos = 0;
        while ((pos = s.find(p.from, pos)) != std::wstring::npos)
        {
            s.replace(pos, wcslen(p.from), p.to);
        }
    }
    // Bỏ emoji/italic markers ở đầu dòng
    size_t st = 0;
    while (st < s.size() && (s[st] == L' ' || s[st] == L'\t')) st++;
    s = s.substr(st);
    return trim(s);
}

} // namespace

std::wstring summarizeReleaseNotes(const std::wstring& markdown, size_t maxBullets, size_t maxChars)
{
    std::vector<std::wstring> lines;
    size_t total = 0;
    auto tryPush = [&](std::wstring text) -> bool {
        text = stripInlineMarkdown(text);
        if (text.empty() || text.size() < 2) return false;
        // Bỏ heading, bảng, đường kẻ, blockquote, ghi chú HTML
        if (text[0] == L'#' || text[0] == L'|' || text[0] == L'>') return false;
        if (text.rfind(L"---", 0) == 0 || text.rfind(L"===", 0) == 0) return false;
        if (text.rfind(L"<!--", 0) == 0 || text.rfind(L"-->", 0) == 0) return false;
        // Bỏ nhãn checkbox kiểu "- [ ]" / "- [x]"
        if (text.size() >= 3 && text[0] == L'[' && (text[1] == L' ' || text[1] == L'x' || text[1] == L'X') && text[2] == L']')
            text = trim(text.substr(3));
        if (text.empty()) return false;
        const size_t kMaxLine = 150;
        if (text.size() > kMaxLine)
        {
            text.resize(kMaxLine);
            while (!text.empty() && text.back() == L' ') text.pop_back();
            text += L"…";
        }
        for (const std::wstring& ex : lines) if (ex == text) return false;
        size_t add = text.size() + 3;
        if (!lines.empty() && total + add > maxChars) return false;
        lines.push_back(text);
        total += add;
        return lines.size() < maxBullets;
    };

    std::wstring current = markdown;
    for (wchar_t& c : current) if (c == L'\r') c = L'\n';
    size_t pos = 0;
    bool inFence = false;
    while (pos <= current.size())
    {
        size_t end = current.find(L'\n', pos);
        if (end == std::wstring::npos) end = current.size();
        std::wstring line = current.substr(pos, end - pos);
        pos = end + 1;
        size_t st = 0;
        while (st < line.size() && (line[st] == L' ' || line[st] == L'\t')) st++;
        std::wstring t = line.substr(st);
        if (t.rfind(L"```", 0) == 0 || t.rfind(L"~~~", 0) == 0) { inFence = !inFence; continue; }
        if (inFence || t.empty()) continue;
        // Dòng gạch đầu dòng?
        size_t mark = 0;
        if ((t[0] == L'-' || t[0] == L'*' || t[0] == L'+' || t[0] == L'•' || t[0] == L'·') && t.size() > 1 && t[1] == L' ')
        {
            mark = 2;
        }
        else
        {
            size_t d = 0;
            while (d < t.size() && t[d] >= L'0' && t[d] <= L'9' && d < 3) d++;
            if (d > 0 && d + 1 < t.size() && (t[d] == L'.' || t[d] == L')') && t[d + 1] == L' ') mark = d + 2;
        }
        if (mark == 0) continue;
        if (!tryPush(t.substr(mark))) break;
    }

    if (lines.empty())
    {
        // Không có bullet: lấy tối đa 3 dòng chữ đầu tiên (bỏ heading).
        pos = 0;
        while (pos <= current.size() && lines.size() < 3)
        {
            size_t end = current.find(L'\n', pos);
            if (end == std::wstring::npos) end = current.size();
            std::wstring line = current.substr(pos, end - pos);
            pos = end + 1;
            std::wstring t = trim(line);
            if (t.empty() || t[0] == L'#' || t.rfind(L"```", 0) == 0 || t.rfind(L"<!--", 0) == 0 || t.rfind(L"---", 0) == 0) continue;
            tryPush(t);
        }
    }

    std::wstring out;
    for (const std::wstring& l : lines)
    {
        if (!out.empty()) out += L"\r\n";
        out += L"• ";
        out += l;
    }
    return out;
}

bool sha256Bytes(const void* data, size_t size, std::string& hexLower)
{
    hexLower.clear();
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return false;
    DWORD objectLen = 0, hashLen = 0, cb = 0;
    bool ok = BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectLen, sizeof(objectLen), &cb, 0) == 0 &&
              BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&hashLen, sizeof(hashLen), &cb, 0) == 0 &&
              hashLen > 0 && hashLen <= 64;
    std::vector<UCHAR> obj(objectLen ? objectLen : 1);
    std::vector<UCHAR> digest(hashLen ? hashLen : 32);
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (ok) ok = BCryptCreateHash(alg, &hash, obj.data(), (ULONG)obj.size(), nullptr, 0, 0) == 0;
    if (ok) ok = BCryptHashData(hash, (PUCHAR)data, (ULONG)size, 0) == 0;
    if (ok) ok = BCryptFinishHash(hash, digest.data(), (ULONG)digest.size(), 0) == 0;
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok) return false;
    static const char* hex = "0123456789abcdef";
    for (DWORD i = 0; i < hashLen; i++)
    {
        hexLower.push_back(hex[digest[i] >> 4]);
        hexLower.push_back(hex[digest[i] & 0xF]);
    }
    return true;
}

bool sha256File(const std::wstring& path, std::string& hexLower)
{
    std::vector<unsigned char> data;
    if (!readFileBytes(path, data)) return false;
    return sha256Bytes(data.data(), data.size(), hexLower);
}

} // namespace util
