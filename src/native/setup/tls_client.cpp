#include "tls_client.h"
#include "resource.h"
#include "setup_strings.h"
#include "../version.h"
#include "../common/util.h"
#include "../core/text_util.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <winhttp.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/error.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winhttp.lib")

namespace tlsclient {

namespace {

std::wstring mbedErrorText(int ret)
{
    char buf[256] = "";
    mbedtls_strerror(ret, buf, sizeof(buf));
    if (buf[0] == '\0') snprintf(buf, sizeof(buf), "mbedTLS error");
    return util::utf8ToWide(buf);
}

std::wstring tlsInternalError(int ret)
{
    std::wstring content = std::wstring(setup_loc::t(L"tls.internal")) + L": " + mbedErrorText(ret);
    return setup_loc::f(L"error.with_code", { content, std::to_wstring(ret) });
}

std::wstring netErrorText(int ret)
{
    if (ret == MBEDTLS_ERR_NET_UNKNOWN_HOST)
        return setup_loc::f(L"error.with_code", { setup_loc::t(L"http.dns"), std::to_wstring(ret) });
    if (ret == MBEDTLS_ERR_NET_CONNECT_FAILED)
        return setup_loc::f(L"error.with_code", { setup_loc::t(L"http.connect"), std::to_wstring(ret) });
    return tlsInternalError(ret);
}

std::wstring certErrorText(int ret)
{
    return setup_loc::f(L"error.with_code", { setup_loc::t(L"http.cert"), std::to_wstring(ret) });
}

std::wstring systemErrorText(DWORD err)
{
    std::wstring msg = util::win32ErrorText(err);
    if (msg.empty() || msg[0] == L'#') msg = setup_loc::t(L"http.unknown_os");
    return setup_loc::f(L"error.with_code", { msg, std::to_wstring((unsigned long)err) });
}

struct CaStore
{
    bool initialized = false;
    bool loaded = false;
    mbedtls_x509_crt cacert;
};

CaStore g_ca;

bool ensureCa(std::wstring& error)
{
    if (!g_ca.initialized)
    {
        mbedtls_x509_crt_init(&g_ca.cacert);
        g_ca.initialized = true;
    }
    if (g_ca.loaded) return true;

    HMODULE self = GetModuleHandleW(nullptr);
    HRSRC res = FindResourceW(self, MAKEINTRESOURCEW(IDR_CACERT), RT_RCDATA);
    if (!res) { error = tlsInternalError(MBEDTLS_ERR_X509_BAD_INPUT_DATA); return false; }
    DWORD size = SizeofResource(self, res);
    HGLOBAL handle = LoadResource(self, res);
    const unsigned char* data = handle ? (const unsigned char*)LockResource(handle) : nullptr;
    if (!data || size == 0) { error = tlsInternalError(MBEDTLS_ERR_X509_BAD_INPUT_DATA); return false; }

    std::vector<unsigned char> pem(data, data + size);
    pem.push_back(0);
    int ret = mbedtls_x509_crt_parse(&g_ca.cacert, pem.data(), pem.size());
    if (ret < 0) { error = tlsInternalError(ret); return false; }
    g_ca.loaded = true;
    return true;
}

struct ParsedUrl
{
    bool https = false;
    std::wstring host;
    INTERNET_PORT port = 0;
    std::wstring path;
};

bool parseUrl(const std::wstring& url, ParsedUrl& out)
{
    URL_COMPONENTS uc;
    ZeroMemory(&uc, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = L"";
    wchar_t path[4096] = L"";
    wchar_t extra[2048] = L"";
    uc.lpszHostName = host;
    uc.dwHostNameLength = _countof(host);
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = _countof(path);
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = _countof(extra);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return false;
    out.https = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    out.host = host;
    out.port = uc.nPort;
    out.path = path;
    out.path += extra;
    if (out.path.empty()) out.path = L"/";
    return !out.host.empty();
}

std::wstring resolveRedirect(const ParsedUrl& base, const std::wstring& location)
{
    if (location.compare(0, 8, L"https://") == 0 || location.compare(0, 7, L"http://") == 0) return location;
    std::wstring origin = L"https://" + base.host;
    if (base.port != 443) origin += L":" + std::to_wstring((unsigned)base.port);
    if (!location.empty() && location[0] == L'/') return origin + location;
    std::wstring path = base.path;
    size_t q = path.find(L'?');
    if (q != std::wstring::npos) path = path.substr(0, q);
    size_t slash = path.find_last_of(L'/');
    std::wstring dir = slash == std::wstring::npos ? L"/" : path.substr(0, slash + 1);
    return origin + dir + location;
}

struct TlsConnection
{
    mbedtls_net_context net;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_ctr_drbg_context drbg;
    mbedtls_entropy_context entropy;
    bool netInit = false, sslInit = false, confInit = false, drbgInit = false, entropyInit = false;

    ~TlsConnection() { close(); }

    void close()
    {
        if (sslInit) { mbedtls_ssl_close_notify(&ssl); mbedtls_ssl_free(&ssl); sslInit = false; }
        if (confInit) { mbedtls_ssl_config_free(&conf); confInit = false; }
        if (drbgInit) { mbedtls_ctr_drbg_free(&drbg); drbgInit = false; }
        if (entropyInit) { mbedtls_entropy_free(&entropy); entropyInit = false; }
        if (netInit) { mbedtls_net_free(&net); netInit = false; }
    }

    bool connect(const std::wstring& host, INTERNET_PORT port, std::wstring& error)
    {
        close();
        mbedtls_net_init(&net); netInit = true;
        mbedtls_ssl_init(&ssl); sslInit = true;
        mbedtls_ssl_config_init(&conf); confInit = true;
        mbedtls_ctr_drbg_init(&drbg); drbgInit = true;
        mbedtls_entropy_init(&entropy); entropyInit = true;

        static const char* personalization = "gotchu-setup-tls";
        int ret = mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy,
                                        (const unsigned char*)personalization, strlen(personalization));
        if (ret != 0) { error = tlsInternalError(ret); return false; }

        ret = mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
        if (ret != 0) { error = tlsInternalError(ret); return false; }
        mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_REQUIRED);
        mbedtls_ssl_conf_ca_chain(&conf, &g_ca.cacert, nullptr);
        mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &drbg);
        // Chỉ dùng TLS 1.2 (GitHub bắt buộc TLS 1.2+; mbedTLS 2.28 không có TLS 1.3).
        mbedtls_ssl_conf_min_version(&conf, MBEDTLS_SSL_MAJOR_VERSION_3, MBEDTLS_SSL_MINOR_VERSION_3);
        mbedtls_ssl_conf_max_version(&conf, MBEDTLS_SSL_MAJOR_VERSION_3, MBEDTLS_SSL_MINOR_VERSION_3);

        ret = mbedtls_ssl_setup(&ssl, &conf);
        if (ret != 0) { error = tlsInternalError(ret); return false; }

        std::string hostA = util::wideToUtf8(host);
        ret = mbedtls_ssl_set_hostname(&ssl, hostA.c_str());
        if (ret != 0) { error = tlsInternalError(ret); return false; }

        std::string portA = std::to_string((unsigned)port);
        ret = mbedtls_net_connect(&net, hostA.c_str(), portA.c_str(), MBEDTLS_NET_PROTO_TCP);
        if (ret != 0) { error = netErrorText(ret); return false; }

        DWORD timeout = 20000;
        setsockopt((SOCKET)net.fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));
        setsockopt((SOCKET)net.fd, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout));

        mbedtls_ssl_set_bio(&ssl, &net, mbedtls_net_send, mbedtls_net_recv, nullptr);
        for (;;)
        {
            ret = mbedtls_ssl_handshake(&ssl);
            if (ret == 0) break;
            if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
            if (ret == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED || ret == MBEDTLS_ERR_SSL_BAD_HS_CERTIFICATE ||
                ret == MBEDTLS_ERR_SSL_CA_CHAIN_REQUIRED)
                error = certErrorText(ret);
            else
                error = tlsInternalError(ret);
            return false;
        }

        uint32_t flags = mbedtls_ssl_get_verify_result(&ssl);
        if (flags != 0) { error = certErrorText((int)flags); return false; }
        return true;
    }

    bool writeAll(const char* data, size_t len, std::wstring& error)
    {
        size_t off = 0;
        while (off < len)
        {
            int chunk = (int)std::min<size_t>(len - off, 16384);
            int ret = mbedtls_ssl_write(&ssl, (const unsigned char*)data + off, chunk);
            if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
            if (ret <= 0) { error = tlsInternalError(ret); return false; }
            off += (size_t)ret;
        }
        return true;
    }
};

struct SslReader
{
    TlsConnection* conn = nullptr;
    std::string data;
    size_t pos = 0;
    bool eof = false;
    std::wstring err;

    bool readMore()
    {
        if (eof) return false;
        unsigned char tmp[16384];
        int ret;
        do { ret = mbedtls_ssl_read(&conn->ssl, tmp, sizeof(tmp)); }
        while (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE);
        if (ret > 0)
        {
            if (pos == data.size()) { data.clear(); pos = 0; }
            else if (pos > 4096) { data.erase(0, pos); pos = 0; }
            data.append((char*)tmp, (size_t)ret);
            return true;
        }
        if (ret == 0 || ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) { eof = true; return false; }
        err = tlsInternalError(ret);
        eof = true;
        return false;
    }

    bool readHeaders(std::string& headerBlock)
    {
        for (;;)
        {
            size_t idx = data.find("\r\n\r\n", pos);
            if (idx != std::string::npos)
            {
                headerBlock = data.substr(pos, idx + 4 - pos);
                pos = idx + 4;
                return true;
            }
            if (data.size() - pos > 128 * 1024) { err = setup_loc::t(L"http.invalid_response"); return false; }
            if (!readMore())
            {
                if (err.empty()) err = setup_loc::t(L"http.invalid_response");
                return false;
            }
        }
    }

    bool readLine(std::string& line)
    {
        for (;;)
        {
            size_t idx = data.find("\r\n", pos);
            if (idx != std::string::npos)
            {
                line = data.substr(pos, idx - pos);
                pos = idx + 2;
                return true;
            }
            if (!readMore())
            {
                if (err.empty()) err = setup_loc::t(L"http.invalid_response");
                return false;
            }
        }
    }

    bool readExact(size_t n, const std::function<bool(const unsigned char*, size_t)>& sink)
    {
        size_t remaining = n;
        while (remaining > 0)
        {
            if (pos >= data.size())
            {
                if (!readMore())
                {
                    if (err.empty()) err = setup_loc::t(L"http.invalid_response");
                    return false;
                }
                continue;
            }
            size_t avail = data.size() - pos;
            size_t take = std::min(avail, remaining);
            if (!sink((const unsigned char*)data.data() + pos, take)) return false;
            pos += take;
            remaining -= take;
        }
        return true;
    }

    bool readAll(const std::function<bool(const unsigned char*, size_t)>& sink)
    {
        for (;;)
        {
            if (pos < data.size())
            {
                size_t n = data.size() - pos;
                if (!sink((const unsigned char*)data.data() + pos, n)) return false;
                pos = data.size();
            }
            if (!readMore()) return err.empty();
        }
    }

    bool readChunked(const std::function<bool(const unsigned char*, size_t)>& sink)
    {
        for (;;)
        {
            std::string line;
            if (!readLine(line)) return false;
            while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) line.pop_back();
            if (line.empty()) continue;
            size_t semi = line.find(';');
            if (semi != std::string::npos) line = line.substr(0, semi);
            char* end = nullptr;
            unsigned long long size = strtoull(line.c_str(), &end, 16);
            if (end == line.c_str()) { err = setup_loc::t(L"http.invalid_response"); return false; }
            if (size == 0)
            {
                for (;;)
                {
                    std::string trailer;
                    if (!readLine(trailer)) return err.empty();
                    if (trailer.empty()) return true;
                }
            }
            if (!readExact((size_t)size, sink)) return false;
            std::string crlf;
            if (!readLine(crlf)) return false;
        }
    }
};

std::string lowerAscii(std::string s)
{
    for (size_t i = 0; i < s.size(); i++) if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
    return s;
}

std::string trimAscii(std::string s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    return s.substr(a, b - a);
}

struct Response
{
    int status = 0;
    std::wstring reason;
    std::map<std::string, std::string> headers;
};

bool parseHead(const std::string& head, Response& resp)
{
    size_t lineEnd = head.find("\r\n");
    if (lineEnd == std::string::npos) return false;
    std::string statusLine = head.substr(0, lineEnd);
    if (statusLine.compare(0, 5, "HTTP/") != 0) return false;
    size_t sp = statusLine.find(' ');
    if (sp == std::string::npos) return false;
    resp.status = atoi(statusLine.c_str() + sp + 1);
    if (resp.status <= 0) return false;
    size_t sp2 = statusLine.find(' ', sp + 1);
    if (sp2 != std::string::npos) resp.reason = util::utf8ToWide(statusLine.substr(sp2 + 1));

    size_t p = lineEnd + 2;
    while (p < head.size())
    {
        size_t e = head.find("\r\n", p);
        if (e == std::string::npos) break;
        std::string line = head.substr(p, e - p);
        p = e + 2;
        if (line.empty()) break;
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        resp.headers[lowerAscii(trimAscii(line.substr(0, colon)))] = trimAscii(line.substr(colon + 1));
    }
    return true;
}

std::wstring extractApiMessage(const std::string& body)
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
    if (msg.size() > 300) msg = msg.substr(0, 300) + L"…";
    return msg;
}

bool readBody(SslReader& reader, const Response& resp, const std::function<bool(const unsigned char*, size_t)>& sink)
{
    auto te = resp.headers.find("transfer-encoding");
    if (te != resp.headers.end() && lowerAscii(te->second).find("chunked") != std::string::npos)
        return reader.readChunked(sink);
    auto cl = resp.headers.find("content-length");
    if (cl != resp.headers.end())
    {
        unsigned long long len = _strtoui64(trimAscii(cl->second).c_str(), nullptr, 10);
        return reader.readExact((size_t)len, sink);
    }
    return reader.readAll(sink);
}

bool performRequest(const std::wstring& initialUrl, const wchar_t* accept, bool toFile, const std::wstring& filePath,
                    std::vector<unsigned char>& memBody, const std::function<void(int)>& progress, std::wstring& error)
{
    error.clear();
    if (!ensureCa(error)) return false;

    std::wstring url = initialUrl;
    for (int redirects = 0; redirects <= 5; redirects++)
    {
        ParsedUrl pu;
        if (!parseUrl(url, pu) || !pu.https || pu.port == 0)
        {
            error = setup_loc::t(L"http.invalid_url");
            return false;
        }
        TlsConnection conn;
        if (!conn.connect(pu.host, pu.port, error)) return false;

        std::string req = "GET " + util::wideToUtf8(pu.path) + " HTTP/1.1\r\nHost: " + util::wideToUtf8(pu.host);
        if (pu.port != 443) req += ":" + std::to_string((unsigned)pu.port);
        req += "\r\nUser-Agent: Gotchu-Setup/" GOTCHU_VERSION_STRING "\r\n";
        if (accept && accept[0]) req += "Accept: " + util::wideToUtf8(accept) + "\r\n";
        req += "Connection: close\r\n\r\n";
        if (!conn.writeAll(req.data(), req.size(), error)) return false;

        SslReader reader;
        reader.conn = &conn;
        std::string head;
        if (!reader.readHeaders(head)) { error = reader.err.empty() ? setup_loc::t(L"http.invalid_response") : reader.err; return false; }
        Response resp;
        if (!parseHead(head, resp)) { error = setup_loc::t(L"http.invalid_response"); return false; }

        if (resp.status == 301 || resp.status == 302 || resp.status == 303 || resp.status == 307 || resp.status == 308)
        {
            auto loc = resp.headers.find("location");
            if (loc == resp.headers.end() || loc->second.empty())
            {
                error = L"HTTP " + std::to_wstring(resp.status) + L" " + resp.reason;
                return false;
            }
            if (redirects == 5) { error = setup_loc::t(L"http.redirect"); return false; }
            url = resolveRedirect(pu, util::utf8ToWide(loc->second));
            continue;
        }

        if (resp.status < 200 || resp.status >= 300)
        {
            std::string snippet;
            auto capture = [&snippet](const unsigned char* d, size_t n) -> bool {
                if (snippet.size() < 8192)
                {
                    size_t take = std::min(n, (size_t)8192 - snippet.size());
                    snippet.append((const char*)d, take);
                }
                return true;
            };
            readBody(reader, resp, capture);
            error = L"HTTP " + std::to_wstring(resp.status);
            if (!resp.reason.empty()) error += L" " + resp.reason;
            std::wstring api = extractApiMessage(snippet);
            if (!api.empty()) error += L" — " + api;
            return false;
        }

        if (toFile)
        {
            HANDLE file = CreateFileW(filePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE)
            {
                error = systemErrorText(GetLastError());
                return false;
            }
            unsigned long long total = 0;
            auto cl = resp.headers.find("content-length");
            if (cl != resp.headers.end()) total = _strtoui64(trimAscii(cl->second).c_str(), nullptr, 10);
            unsigned long long received = 0;
            int lastPct = -1;
            bool writeOk = true;
            auto sink = [&](const unsigned char* d, size_t n) -> bool {
                DWORD written = 0;
                for (size_t off = 0; off < n; )
                {
                    DWORD chunk = (DWORD)std::min<size_t>(n - off, 1024 * 1024);
                    if (!WriteFile(file, d + off, chunk, &written, nullptr) || written != chunk)
                    {
                        error = systemErrorText(GetLastError());
                        writeOk = false;
                        return false;
                    }
                    off += written;
                }
                received += n;
                if (progress)
                {
                    int pct = total > 0 ? (int)(received * 100 / total) : 0;
                    if (pct > 100) pct = 100;
                    if (pct != lastPct) { lastPct = pct; progress(pct); }
                }
                return true;
            };
            bool ok = readBody(reader, resp, sink);
            CloseHandle(file);
            if (!writeOk) return false;
            if (!ok)
            {
                if (error.empty()) error = reader.err.empty() ? setup_loc::t(L"http.invalid_response") : reader.err;
                return false;
            }
            if (progress) progress(100);
            return true;
        }

        memBody.clear();
        auto sink = [&memBody, &error](const unsigned char* d, size_t n) -> bool {
            if (memBody.size() + n > 16 * 1024 * 1024)
            {
                error = setup_loc::t(L"http.invalid_response");
                return false;
            }
            memBody.insert(memBody.end(), d, d + n);
            return true;
        };
        if (!readBody(reader, resp, sink))
        {
            if (error.empty()) error = reader.err.empty() ? setup_loc::t(L"http.invalid_response") : reader.err;
            return false;
        }
        return true;
    }
    error = setup_loc::t(L"http.redirect");
    return false;
}

} // namespace

bool httpsGet(const std::wstring& url, const wchar_t* accept, std::vector<unsigned char>& body, std::wstring& error)
{
    std::vector<unsigned char> unused;
    return performRequest(url, accept, false, L"", body, nullptr, error);
}

bool httpsDownload(const std::wstring& url, const std::wstring& filePath, const std::function<void(int)>& progress, std::wstring& error)
{
    std::vector<unsigned char> unused;
    return performRequest(url, nullptr, true, filePath, unused, progress, error);
}

} // namespace tlsclient
