#include "update.h"
#include "setup_strings.h"
#include "tls_client.h"
#include "../version.h"
#include "../common/util.h"
#include "../core/text_util.h"

#include <winhttp.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <cwchar>

using namespace gotchu;

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")

namespace updater {

namespace {

// ---------------------------------------------------------------------------
// JSON tối giản (đủ để đọc GitHub Releases API)
// ---------------------------------------------------------------------------

struct JValue
{
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    std::wstring str;
    double num = 0;
    bool boolean = false;
    std::vector<JValue> arr;
    std::vector<std::pair<std::wstring, JValue>> obj;

    const JValue* get(const wchar_t* key) const
    {
        if (type != Object) return nullptr;
        for (const auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

class JsonParser
{
public:
    explicit JsonParser(const std::string& text) : s(text) {}

    bool parse(JValue& out)
    {
        ws();
        if (!value(out)) return false;
        ws();
        return pos == s.size();
    }

private:
    const std::string& s;
    size_t pos = 0;

    void ws()
    {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\r' || s[pos] == '\n')) pos++;
    }

    bool literal(const char* text)
    {
        size_t n = strlen(text);
        if (s.compare(pos, n, text) != 0) return false;
        pos += n;
        return true;
    }

    static void appendUtf8(unsigned int cp, std::wstring& out)
    {
        if (cp <= 0xFFFF) out.push_back((wchar_t)cp);
        else
        {
            cp -= 0x10000;
            out.push_back((wchar_t)(0xD800 + (cp >> 10)));
            out.push_back((wchar_t)(0xDC00 + (cp & 0x3FF)));
        }
    }

    bool parseHex4(unsigned& value)
    {
        if (pos + 4 > s.size()) return false;
        value = 0;
        for (int i = 0; i < 4; i++)
        {
            char c = s[pos++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') value |= (unsigned)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= (unsigned)(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool str(std::wstring& out)
    {
        if (pos >= s.size() || s[pos] != '"') return false;
        pos++;
        out.clear();
        while (pos < s.size())
        {
            unsigned char c = (unsigned char)s[pos++];
            if (c == '"') return true;
            if (c == '\\')
            {
                if (pos >= s.size()) return false;
                char e = s[pos++];
                switch (e)
                {
                case '"': out.push_back(L'"'); break;
                case '\\': out.push_back(L'\\'); break;
                case '/': out.push_back(L'/'); break;
                case 'b': out.push_back(L'\b'); break;
                case 'f': out.push_back(L'\f'); break;
                case 'n': out.push_back(L'\n'); break;
                case 'r': out.push_back(L'\r'); break;
                case 't': out.push_back(L'\t'); break;
                case 'u':
                {
                    unsigned u = 0;
                    if (!parseHex4(u)) return false;
                    if (u >= 0xD800 && u <= 0xDBFF && pos + 6 <= s.size() && s[pos] == '\\' && s[pos + 1] == 'u')
                    {
                        pos += 2;
                        unsigned low = 0;
                        if (!parseHex4(low)) return false;
                        if (low >= 0xDC00 && low <= 0xDFFF)
                        {
                            unsigned cp = 0x10000 + ((u - 0xD800) << 10) + (low - 0xDC00);
                            appendUtf8(cp, out);
                            break;
                        }
                    }
                    appendUtf8(u, out);
                    break;
                }
                default: return false;
                }
            }
            else if (c < 0x80)
            {
                out.push_back((wchar_t)c);
            }
            else
            {
                unsigned cp = 0;
                int extra = 0;
                if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
                else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
                else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
                else return false;
                for (int i = 0; i < extra; i++)
                {
                    if (pos >= s.size()) return false;
                    unsigned char cc = (unsigned char)s[pos++];
                    if ((cc & 0xC0) != 0x80) return false;
                    cp = (cp << 6) | (cc & 0x3F);
                }
                appendUtf8(cp, out);
            }
        }
        return false;
    }

    bool value(JValue& out, int depth = 0)
    {
        if (depth > 64) return false;
        ws();
        if (pos >= s.size()) return false;
        char c = s[pos];
        if (c == '"')
        {
            out.type = JValue::String;
            return str(out.str);
        }
        if (c == '{')
        {
            out.type = JValue::Object;
            pos++;
            ws();
            if (pos < s.size() && s[pos] == '}') { pos++; return true; }
            while (true)
            {
                ws();
                std::wstring key;
                if (!str(key)) return false;
                ws();
                if (pos >= s.size() || s[pos] != ':') return false;
                pos++;
                JValue v;
                if (!value(v, depth + 1)) return false;
                out.obj.emplace_back(key, std::move(v));
                ws();
                if (pos >= s.size()) return false;
                if (s[pos] == ',') { pos++; continue; }
                if (s[pos] == '}') { pos++; return true; }
                return false;
            }
        }
        if (c == '[')
        {
            out.type = JValue::Array;
            pos++;
            ws();
            if (pos < s.size() && s[pos] == ']') { pos++; return true; }
            while (true)
            {
                JValue v;
                if (!value(v, depth + 1)) return false;
                out.arr.push_back(std::move(v));
                ws();
                if (pos >= s.size()) return false;
                if (s[pos] == ',') { pos++; continue; }
                if (s[pos] == ']') { pos++; return true; }
                return false;
            }
        }
        if (literal("true")) { out.type = JValue::Bool; out.boolean = true; return true; }
        if (literal("false")) { out.type = JValue::Bool; out.boolean = false; return true; }
        if (literal("null")) { out.type = JValue::Null; return true; }
        if (c == '-' || (c >= '0' && c <= '9'))
        {
            char* end = nullptr;
            out.type = JValue::Number;
            out.num = strtod(s.c_str() + pos, &end);
            if (!end || end == s.c_str() + pos) return false;
            pos = (size_t)(end - s.c_str());
            return true;
        }
        return false;
    }
};

// ---------------------------------------------------------------------------
// HTTP qua WinHTTP (TLS 1.2, tự theo redirect)
// ---------------------------------------------------------------------------

void applyHttpOptions(HINTERNET session, HINTERNET request)
{
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
#endif
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
    WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
}

struct HttpHandle
{
    HINTERNET h = nullptr;
    ~HttpHandle() { if (h) WinHttpCloseHandle(h); }
};

// Mô tả lỗi kèm mã số (WinHTTP/Win32) để người dùng hiểu nội dung lỗi, không chỉ thấy mã.
std::wstring describeError(DWORD err)
{
    std::wstring content;
    switch (err)
    {
    case 12002: content = setup_loc::t(L"http.timeout"); break;
    case 12007: content = setup_loc::t(L"http.dns"); break;
    case 12029: content = setup_loc::t(L"http.connect"); break;
    case 12030:
    case 12031: content = setup_loc::t(L"http.connection"); break;
    case 12175: content = setup_loc::t(L"http.tls"); break;
    case 12037:
    case 12038:
    case 12039:
    case 12043:
    case 12044:
    case 12045:
    case 12046:
    case 12047:
    case 12057: content = setup_loc::t(L"http.cert"); break;
    case 12152: content = setup_loc::t(L"http.invalid_response"); break;
    case 12156: content = setup_loc::t(L"http.redirect"); break;
    case 12005: content = setup_loc::t(L"http.invalid_url"); break;
    case 12006: content = setup_loc::t(L"http.scheme"); break;
    case 12015: content = setup_loc::t(L"http.login"); break;
    default:
        if (err >= 12000 && err < 13000)
        {
            content = setup_loc::t(L"http.unknown");
        }
        else
        {
            std::wstring msg = util::win32ErrorText(err);
            if (!msg.empty() && msg[0] != L'#') content = msg;
            else content = setup_loc::t(L"http.unknown_os");
        }
        break;
    }
    return setup_loc::f(L"error.with_code", { content, std::to_wstring((unsigned long)err) });
}

std::wstring extractJsonMessage(const std::string& body)
{
    size_t pos = body.find("\"message\"");
    if (pos == std::string::npos) return L"";
    pos = body.find(':', pos + 9);
    if (pos == std::string::npos) return L"";
    pos++;
    while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t' || body[pos] == '\r' || body[pos] == '\n')) pos++;
    if (pos >= body.size() || body[pos] != '"') return L"";
    pos++;
    std::string raw;
    while (pos < body.size() && body[pos] != '"')
    {
        char c = body[pos++];
        if (c == '\\' && pos < body.size())
        {
            char e = body[pos++];
            switch (e)
            {
            case 'n': raw.push_back('\n'); break;
            case 'r': raw.push_back('\r'); break;
            case 't': raw.push_back('\t'); break;
            default: raw.push_back(e); break;
            }
        }
        else raw.push_back(c);
    }
    std::wstring msg = util::utf8ToWide(raw);
    // Giới hạn độ dài để thông báo gọn.
    if (msg.size() > 300) msg = msg.substr(0, 300) + L"…";
    return msg;
}

std::string readErrorBody(HINTERNET request)
{
    std::string body;
    for (;;)
    {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request, &available) || available == 0) break;
        if (body.size() + available > 8192) available = (DWORD)(8192 - body.size());
        if (available == 0) break;
        std::vector<char> buf(available);
        DWORD read = 0;
        if (!WinHttpReadData(request, buf.data(), available, &read) || read == 0) break;
        body.append(buf.data(), read);
        if (body.size() >= 8192) break;
    }
    return body;
}

bool httpOpen(const std::wstring& url, const wchar_t* accept, HttpHandle& session, HttpHandle& connect, HttpHandle& request, std::wstring& error)
{
    URL_COMPONENTS uc;
    ZeroMemory(&uc, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = L"";
    wchar_t path[4096] = L"";
    uc.lpszHostName = host;
    uc.dwHostNameLength = _countof(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = _countof(path);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc))
    {
        error = describeError(GetLastError());
        return false;
    }

    session.h = WinHttpOpen(L"Gotchu-Setup/" GOTCHU_VERSION_WSTR, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session.h) { error = describeError(GetLastError()); return false; }
    WinHttpSetTimeouts(session.h, 15000, 15000, 20000, 20000);

    connect.h = WinHttpConnect(session.h, host, uc.nPort, 0);
    if (!connect.h) { error = describeError(GetLastError()); return false; }

    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    request.h = WinHttpOpenRequest(connect.h, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request.h) { error = describeError(GetLastError()); return false; }
    applyHttpOptions(session.h, request.h);

    std::wstring headers = L"User-Agent: Gotchu-Setup/" GOTCHU_VERSION_WSTR L"\r\n";
    if (accept && accept[0])
    {
        headers += L"Accept: ";
        headers += accept;
        headers += L"\r\n";
    }
    if (!WinHttpSendRequest(request.h, headers.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.h, nullptr))
    {
        error = describeError(GetLastError());
        return false;
    }
    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
    {
        error = describeError(GetLastError());
        return false;
    }
    if (status < 200 || status >= 300)
    {
        std::wstring reason;
        wchar_t statusText[256] = L"";
        DWORD statusBytes = sizeof(statusText);
        if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_TEXT, WINHTTP_HEADER_NAME_BY_INDEX,
                                statusText, &statusBytes, WINHTTP_NO_HEADER_INDEX))
        {
            reason = statusText;
            while (!reason.empty() && (reason.back() == L'\0' || reason.back() == L' ')) reason.pop_back();
        }
        error = L"HTTP " + std::to_wstring(status);
        if (!reason.empty()) error += L" " + reason;
        std::string body = readErrorBody(request.h);
        std::wstring apiMessage = extractJsonMessage(body);
        if (!apiMessage.empty()) error += L" — " + apiMessage;
        return false;
    }
    return true;
}

bool httpGetWinHttp(const std::wstring& url, const wchar_t* accept, std::vector<unsigned char>& body, std::wstring& error)
{
    body.clear();
    HttpHandle session, connect, request;
    if (!httpOpen(url, accept, session, connect, request, error)) return false;

    for (;;)
    {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.h, &available))
        {
            error = describeError(GetLastError());
            return false;
        }
        if (available == 0) break;
        size_t oldSize = body.size();
        if (available > 32 * 1024 * 1024 || oldSize + available > 64 * 1024 * 1024)
        {
            error = L"Response too large";
            return false;
        }
        body.resize(oldSize + available);
        DWORD read = 0;
        if (!WinHttpReadData(request.h, body.data() + oldSize, available, &read))
        {
            error = describeError(GetLastError());
            body.clear();
            return false;
        }
        if (read == 0) { body.resize(oldSize); break; }
        body.resize(oldSize + read);
    }
    return true;
}

bool httpDownloadWinHttp(const std::wstring& url, const std::wstring& targetPath, const std::function<void(int)>& progress, std::wstring& error)
{
    HttpHandle session, connect, request;
    if (!httpOpen(url, nullptr, session, connect, request, error)) return false;

    ULONGLONG total = 0;
    {
        wchar_t lenBuf[64] = L"";
        DWORD lenSize = sizeof(lenBuf);
        if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX,
                                lenBuf, &lenSize, WINHTTP_NO_HEADER_INDEX))
            total = _wtoi64(lenBuf);
    }

    HANDLE file = CreateFileW(targetPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        error = describeError(GetLastError());
        return false;
    }

    ULONGLONG received = 0;
    bool ok = true;
    for (;;)
    {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.h, &available)) { error = describeError(GetLastError()); ok = false; break; }
        if (available == 0) break;
        std::vector<unsigned char> buf(available);
        DWORD read = 0;
        if (!WinHttpReadData(request.h, buf.data(), available, &read)) { error = describeError(GetLastError()); ok = false; break; }
        if (read == 0) break;
        DWORD written = 0;
        if (!WriteFile(file, buf.data(), read, &written, nullptr) || written != read)
        {
            error = describeError(GetLastError());
            ok = false;
            break;
        }
        received += read;
        if (progress)
        {
            int pct = total > 0 ? (int)(received * 100 / total) : 0;
            if (pct > 100) pct = 100;
            progress(pct);
        }
    }
    CloseHandle(file);
    if (ok && progress) progress(100);
    return ok;
}

// HTTPS dùng WinHTTP trước; nếu thất bại ở tầng TLS/kết nối (ví dụ Windows 7 thiếu TLS 1.2),
// tự động thử lại bằng TLS nội bộ (mbedTLS + CA bundle nhúng) để không phụ thuộc TLS của Windows.
// Biến môi trường GOTCHU_FORCE_TLS_FALLBACK=1 ép dùng TLS nội bộ (dùng để kiểm thử).
bool isForceFallback()
{
    return util::getEnv(L"GOTCHU_FORCE_TLS_FALLBACK") == L"1";
}

bool isHttpsUrl(const std::wstring& url)
{
    return url.compare(0, 8, L"https://") == 0;
}

bool httpGet(const std::wstring& url, const wchar_t* accept, std::vector<unsigned char>& body, std::wstring& error)
{
    error.clear();
    bool https = isHttpsUrl(url);
    bool force = https && isForceFallback();
    std::wstring winError;
    if (!force)
    {
        if (httpGetWinHttp(url, accept, body, winError)) return true;
        // Lỗi HTTP có nội dung rõ ràng (403/404/…) thì không cần thử lại bằng TLS nội bộ.
        if (!https || winError.compare(0, 5, L"HTTP ") == 0)
        {
            error = winError;
            return false;
        }
    }
    std::wstring fbError;
    if (tlsclient::httpsGet(url, accept, body, fbError)) { error.clear(); return true; }
    error = force ? fbError : (winError + L" | " + fbError);
    return false;
}

bool httpDownload(const std::wstring& url, const std::wstring& targetPath, const std::function<void(int)>& progress, std::wstring& error)
{
    error.clear();
    bool https = isHttpsUrl(url);
    bool force = https && isForceFallback();
    std::wstring winError;
    if (!force)
    {
        if (httpDownloadWinHttp(url, targetPath, progress, winError)) return true;
        if (!https || winError.compare(0, 5, L"HTTP ") == 0)
        {
            error = winError;
            return false;
        }
    }
    std::wstring fbError;
    if (tlsclient::httpsDownload(url, targetPath, progress, fbError)) { error.clear(); return true; }
    error = force ? fbError : (winError + L" | " + fbError);
    return false;
}

// ---------------------------------------------------------------------------
// SHA-256 (BCrypt, có sẵn từ Windows Vista/7)
// ---------------------------------------------------------------------------

bool sha256File(const std::wstring& path, std::string& hex)
{
    hex.clear();
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    DWORD objLen = 0, cb = 0;
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objLen, sizeof(objLen), &cb, 0);
    std::vector<unsigned char> obj(objLen);
    if (BCryptCreateHash(alg, &hash, obj.data(), objLen, nullptr, 0, 0) < 0)
    {
        BCryptCloseAlgorithmProvider(alg, 0);
        return false;
    }
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    bool ok = file != INVALID_HANDLE_VALUE;
    std::vector<unsigned char> buf(64 * 1024);
    while (ok)
    {
        DWORD read = 0;
        if (!ReadFile(file, buf.data(), (DWORD)buf.size(), &read, nullptr)) { ok = false; break; }
        if (read == 0) break;
        if (BCryptHashData(hash, buf.data(), read, 0) < 0) { ok = false; break; }
    }
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    unsigned char digest[32] = {};
    if (ok && BCryptFinishHash(hash, digest, 32, 0) < 0) ok = false;
    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok) return false;

    static const char* digits = "0123456789abcdef";
    hex.reserve(64);
    for (int i = 0; i < 32; i++)
    {
        hex.push_back(digits[digest[i] >> 4]);
        hex.push_back(digits[digest[i] & 0x0F]);
    }
    return true;
}

std::wstring normalizeVersion(const std::wstring& tag)
{
    size_t i = 0;
    while (i < tag.size() && !(tag[i] >= L'0' && tag[i] <= L'9')) i++;
    int parts[4] = { 0, 0, 0, 0 };
    int idx = 0, value = 0;
    bool any = false;
    for (; i < tag.size() && idx < 4; i++)
    {
        wchar_t c = tag[i];
        if (c >= L'0' && c <= L'9') { value = value * 10 + (c - L'0'); any = true; }
        else if (c == L'.')
        {
            parts[idx++] = any ? value : 0;
            value = 0;
            any = false;
        }
        else break;
    }
    if (idx < 4) parts[idx] = any ? value : 0;
    wchar_t out[64];
    swprintf(out, 64, L"%d.%d.%d", parts[0], parts[1], parts[2]);
    return out;
}

std::wstring lowerCopy(const std::wstring& s) { return toLower(s); }

bool canWriteDir(const std::wstring& dir)
{
    if (!util::ensureDir(dir)) return false;
    std::wstring probe = util::pathJoin(dir, L".gotchu-write-" + std::to_wstring(GetCurrentProcessId()) + L".tmp");
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

std::wstring targetPathFor(const std::wstring& latestVersion)
{
    std::wstring fileName = L"Gotchu-Setup-" + latestVersion + L".exe";
    std::wstring exe = util::modulePath(nullptr);
    std::wstring dir = util::parentDir(exe);
    if (canWriteDir(dir))
    {
        std::wstring candidate = util::pathJoin(dir, fileName);
        if (_wcsicmp(candidate.c_str(), exe.c_str()) != 0) return candidate;
    }
    std::wstring fallback = util::pathJoin(util::pathJoin(util::getTempDir(), L"Gotchu"), L"Updates");
    util::ensureDir(fallback);
    return util::pathJoin(fallback, fileName);
}

} // namespace

bool check(UpdateInfo& info, std::wstring& error)
{
    error.clear();
    info = UpdateInfo();

    std::wstring feed = util::getEnv(L"GOTCHU_UPDATE_FEED");
    if (feed.empty()) feed = L"https://api.github.com/repos/BeSuaIT/gotchu/releases/latest";

    std::vector<unsigned char> body;
    if (!httpGet(feed, L"application/vnd.github+json", body, error)) return false;

    std::string json((const char*)body.data(), body.size());
    JValue root;
    JsonParser parser(json);
    if (!parser.parse(root) || root.type != JValue::Object)
    {
        error = L"Invalid response from update feed.";
        return false;
    }
    const JValue* tagValue = root.get(L"tag_name");
    if (!tagValue || tagValue->type != JValue::String)
    {
        error = L"Missing tag_name in update feed.";
        return false;
    }
    const std::wstring& tag = tagValue->str;
    // Luôn trả về thông tin bản mới nhất (kể cả khi không có bản mới hơn) để bộ cài hiển thị
    // phiên bản mới nhất & changelog; hasInstallerUpdate cho biết bộ cài có cần cập nhật hay không.
    std::wstring latest = normalizeVersion(tag);
    if (latest.empty()) latest = tag;
    if (!latest.empty() && (latest[0] == L'v' || latest[0] == L'V')) latest.erase(latest.begin());
    std::wstring preferred = L"Gotchu-Setup-" + latest + L".exe";
    const JValue* assets = root.get(L"assets");
    std::wstring chosenName, chosenUrl, fallbackName, fallbackUrl;

    if (assets && assets->type == JValue::Array)
    {
        for (const JValue& item : assets->arr)
        {
            if (item.type != JValue::Object) continue;
            const JValue* n = item.get(L"name");
            const JValue* u = item.get(L"browser_download_url");
            if (!n || !u || n->type != JValue::String || u->type != JValue::String) continue;
            if (!endsWith(lowerCopy(n->str), L".exe")) continue;
            if (_wcsnicmp(n->str.c_str(), L"Gotchu-Setup", 12) != 0) continue;
            if (_wcsicmp(n->str.c_str(), preferred.c_str()) == 0)
            {
                chosenName = n->str;
                chosenUrl = u->str;
                break;
            }
            if (fallbackName.empty() && n->str.find(L"Setup") != std::wstring::npos)
            {
                fallbackName = n->str;
                fallbackUrl = u->str;
            }
        }
    }
    if (chosenName.empty())
    {
        chosenName = fallbackName;
        chosenUrl = fallbackUrl;
    }
    bool newerInstaller = !latest.empty() && util::compareVersions(latest, GOTCHU_VERSION_WSTR) > 0;
    if (chosenName.empty())
    {
        if (newerInstaller)
        {
            error = setup_loc::t(L"update.no_asset");
            return false;
        }
        chosenName.clear();
        chosenUrl.clear();
    }

    std::wstring checksumUrl;
    if (assets && assets->type == JValue::Array)
    {
        std::wstring wanted = chosenName + L".sha256";
        for (const JValue& item : assets->arr)
        {
            if (item.type != JValue::Object) continue;
            const JValue* n = item.get(L"name");
            const JValue* u = item.get(L"browser_download_url");
            if (n && u && n->type == JValue::String && u->type == JValue::String &&
                _wcsicmp(n->str.c_str(), wanted.c_str()) == 0)
            {
                checksumUrl = u->str;
                break;
            }
        }
    }

    info.latestVersion = latest;
    info.tag = tag;
    info.assetName = chosenName;
    info.assetUrl = chosenUrl;
    info.checksumUrl = checksumUrl;
    if (const JValue* bodyValue = root.get(L"body"))
    {
        if (bodyValue->type == JValue::String) info.notes = bodyValue->str;
    }
    info.hasInstallerUpdate = !latest.empty() && util::compareVersions(latest, GOTCHU_VERSION_WSTR) > 0;
    if (info.hasInstallerUpdate && chosenName.empty())
    {
        // Có bản mới nhưng thiếu tệp cài đặt: vẫn báo để người dùng mở trang Releases thủ công.
        info.assetName.clear();
        info.assetUrl.clear();
        info.checksumUrl.clear();
    }
    return true;
}

std::wstring download(const UpdateInfo& info, std::function<void(int)> progress, std::wstring& error)
{
    error.clear();
    std::wstring target = targetPathFor(info.latestVersion);
    std::wstring temp = target + L".download";
    util::deleteFileForce(temp);

    if (!httpDownload(info.assetUrl, temp, progress, error))
    {
        util::deleteFileForce(temp);
        return L"";
    }

    if (!info.checksumUrl.empty())
    {
        std::vector<unsigned char> body;
        std::wstring checkError;
        if (!httpGet(info.checksumUrl, nullptr, body, checkError))
        {
            util::deleteFileForce(temp);
            error = checkError;
            return L"";
        }
        std::string text((const char*)body.data(), body.size());
        std::string expected;
        size_t i = 0;
        while (i < text.size())
        {
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) i++;
            size_t start = i;
            while (i < text.size() && !(text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) i++;
            if (i - start == 64)
            {
                expected = text.substr(start, 64);
                break;
            }
        }
        std::string actual;
        if (expected.empty() || !sha256File(temp, actual) || _stricmp(expected.c_str(), actual.c_str()) != 0)
        {
            util::deleteFileForce(temp);
            error = setup_loc::t(L"update.failed_checksum");
            return L"";
        }
    }

    if (util::fileExists(target)) util::deleteFileForce(target);
    if (!MoveFileExW(temp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING))
    {
        error = describeError(GetLastError());
        util::deleteFileForce(temp);
        return L"";
    }
    if (progress) progress(100);
    return target;
}

bool launchReplacement(const std::wstring& newExePath, std::wstring& error)
{
    error.clear();
    std::wstring oldExe = util::modulePath(nullptr);
    std::wstring helperDir = util::pathJoin(util::getTempDir(), L"Gotchu");
    util::ensureDir(helperDir);
    std::wstring helper = util::pathJoin(helperDir, L"Gotchu-Update-Helper-" + std::to_wstring(GetCurrentProcessId()) + L".exe");
    if (!CopyFileW(oldExe.c_str(), helper.c_str(), FALSE))
    {
        error = describeError(GetLastError());
        return false;
    }
    std::wstring cmd = L"\"" + helper + L"\" --apply-update " + std::to_wstring(GetCurrentProcessId()) +
                       L" \"" + oldExe + L"\" \"" + newExePath + L"\"";
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(0);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(helper.c_str(), cmdBuf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
    {
        error = describeError(GetLastError());
        util::deleteFileForce(helper);
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool handleApplyUpdateArgs()
{
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return false;
    bool handled = false;
    if (argc >= 5 && wcscmp(argv[1], L"--apply-update") == 0)
    {
        handled = true;
        DWORD pid = (DWORD)_wtoi(argv[2]);
        std::wstring oldExe = argv[3];
        std::wstring newExe = argv[4];

        HANDLE proc = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (proc)
        {
            WaitForSingleObject(proc, 25000);
            CloseHandle(proc);
        }
        for (int i = 0; i < 80; i++)
        {
            if (oldExe.empty() || DeleteFileW(oldExe.c_str())) break;
            Sleep(250);
        }
        ShellExecuteW(nullptr, L"open", newExe.c_str(), nullptr, util::parentDir(newExe).c_str(), SW_SHOWNORMAL);

        // Tự xóa tệp helper sau khi thoát bằng một batch ẩn.
        std::wstring self = util::modulePath(nullptr);
        std::wstring bat = util::pathJoin(util::parentDir(self), L"del-helper-" + std::to_wstring(GetCurrentProcessId()) + L".bat");
        std::string content = "@echo off\r\nping -n 2 127.0.0.1 >nul\r\ndel /f /q \"" + util::wideToUtf8(self) + "\"\r\ndel /f /q \"%~f0\"\r\n";
        if (util::writeFileBytes(bat, content.data(), content.size()))
        {
            std::wstring cmd = L"cmd.exe /d /c \"\"" + bat + L"\"\"";
            std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
            cmdBuf.push_back(0);
            STARTUPINFOW si;
            ZeroMemory(&si, sizeof(si));
            si.cb = sizeof(si);
            PROCESS_INFORMATION pi;
            ZeroMemory(&pi, sizeof(pi));
            if (CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
            {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        }
    }
    LocalFree(argv);
    return handled;
}

} // namespace updater
