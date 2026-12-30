#include "addin_update.h"
#include "resource.h"
#include "localization.h"
#include "log.h"
#include "../common/ui.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include "../version.h"

#include <winhttp.h>
#include <shellapi.h>
#include <ctime>
#include <cstdlib>
#include <memory>
#include <vector>
#include <algorithm>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")

namespace addin_update {
namespace {

const wchar_t* const kSettingsPath = L"Software\\BeSuaIT\\Gotchu";
const wchar_t* const kReleasesUrl = L"https://github.com/BeSuaIT/gotchu/releases";
const wchar_t* const kNotifyClass = L"GotchuUpdateNotifyWindow";
const UINT WM_APP_UPDATE_SUCCESS = WM_APP + 0x50;
const UINT WM_APP_UPDATE_APPLIED = WM_APP + 0x51;
const UINT WM_APP_UPDATE_NONE = WM_APP + 0x52;
const UINT WM_APP_CHECK_DONE = WM_APP + 0x53;
const UINT WM_APP_DOWNLOAD_DONE = WM_APP + 0x54;
const long long kCheckIntervalSeconds = 24 * 60 * 60;

// Nhãn tài nguyên DLL nhúng trong bộ cài (xem src/native/setup/resource.h).
const int kSetupPayloadX64 = 202;
const int kSetupPayloadX86 = 201;

std::wstring escapeAmp(const std::wstring& s)
{
    std::wstring out;
    out.reserve(s.size() + 4);
    for (wchar_t c : s)
    {
        if (c == L'&') out += L"&&";
        else out.push_back(c);
    }
    return out;
}

// ---------------------------------------------------------------------------
// Đọc JSON tối giản cho GitHub Releases API (tag_name, html_url, body, assets)
// ---------------------------------------------------------------------------

void appendUtf8(unsigned cp, std::string& out)
{
    if (cp < 0x80) out.push_back((char)cp);
    else if (cp < 0x800)
    {
        out.push_back((char)(0xC0 | (cp >> 6)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        out.push_back((char)(0xE0 | (cp >> 12)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
    else
    {
        out.push_back((char)(0xF0 | (cp >> 18)));
        out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back((char)(0x80 | (cp & 0x3F)));
    }
}

bool readJsonStringFieldAt(const std::string& json, size_t startPos, const std::string& key, std::string& out, size_t* endPos = nullptr)
{
    out.clear();
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, startPos);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.size() || json[pos] != '"') return false;
    pos++;
    std::string value;
    while (pos < json.size())
    {
        char c = json[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < json.size())
        {
            char esc = json[pos++];
            switch (esc)
            {
            case 'n': value.push_back('\n'); break;
            case 'r': value.push_back('\r'); break;
            case 't': value.push_back('\t'); break;
            case 'b': value.push_back('\b'); break;
            case 'f': value.push_back('\f'); break;
            case 'u':
                if (pos + 4 <= json.size())
                {
                    unsigned code = 0;
                    for (int i = 0; i < 4; i++)
                    {
                        char h = json[pos++];
                        code <<= 4;
                        if (h >= '0' && h <= '9') code |= (unsigned)(h - '0');
                        else if (h >= 'a' && h <= 'f') code |= (unsigned)(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code |= (unsigned)(h - 'A' + 10);
                    }
                    if (code >= 0xD800 && code <= 0xDBFF && pos + 6 <= json.size() && json[pos] == '\\' && json[pos + 1] == 'u')
                    {
                        unsigned low = 0;
                        size_t save = pos;
                        pos += 2;
                        for (int i = 0; i < 4; i++)
                        {
                            char h = json[pos++];
                            low <<= 4;
                            if (h >= '0' && h <= '9') low |= (unsigned)(h - '0');
                            else if (h >= 'a' && h <= 'f') low |= (unsigned)(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') low |= (unsigned)(h - 'A' + 10);
                        }
                        if (low >= 0xDC00 && low <= 0xDFFF) code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                        else pos = save;
                    }
                    appendUtf8(code, value);
                }
                break;
            default: value.push_back(esc); break;
            }
        }
        else
        {
            value.push_back(c);
        }
    }
    out = value;
    if (endPos) *endPos = pos;
    return true;
}

bool readJsonStringField(const std::string& json, const std::string& key, std::string& out)
{
    return readJsonStringFieldAt(json, 0, key, out, nullptr);
}

struct AssetRef
{
    std::wstring name;
    std::wstring url;
};

std::vector<AssetRef> readAssets(const std::string& json)
{
    std::vector<AssetRef> out;
    size_t pos = json.find("\"assets\"");
    if (pos == std::string::npos) return out;
    pos = json.find('[', pos);
    if (pos == std::string::npos) return out;
    // Duyệt lần lượt các cặp "name" rồi "browser_download_url" trong mảng assets.
    size_t cur = pos + 1;
    for (;;)
    {
        size_t namePos = json.find("\"name\"", cur);
        if (namePos == std::string::npos) break;
        size_t afterName = 0;
        std::string name;
        if (!readJsonStringFieldAt(json, namePos, "name", name, &afterName)) break;
        size_t urlPos = json.find("\"browser_download_url\"", afterName);
        // Nếu gặp "name" khác trước khi thấy URL thì bỏ qua asset này.
        size_t nextName = json.find("\"name\"", afterName);
        if (urlPos == std::string::npos || (nextName != std::string::npos && nextName < urlPos)) { cur = afterName; continue; }
        size_t afterUrl = 0;
        std::string url;
        if (!readJsonStringFieldAt(json, urlPos, "browser_download_url", url, &afterUrl)) { cur = afterName; continue; }
        AssetRef a;
        a.name = util::utf8ToWide(name);
        a.url = util::utf8ToWide(url);
        out.push_back(a);
        cur = afterUrl;
    }
    return out;
}

// ---------------------------------------------------------------------------
// HTTP (WinHTTP)
// ---------------------------------------------------------------------------

bool winHttpGet(const std::wstring& url, const wchar_t* accept, std::string& body, std::wstring& error)
{
    body.clear();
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
        error = L"URL (" + std::to_wstring(GetLastError()) + L")";
        return false;
    }
    HINTERNET session = WinHttpOpen(L"Gotchu/" GOTCHU_VERSION_WSTR, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { error = L"WinHttpOpen"; return false; }
    WinHttpSetTimeouts(session, 8000, 8000, 8000, 15000);
    HINTERNET connect = WinHttpConnect(session, host, uc.nPort, 0);
    if (!connect) { error = L"WinHttpConnect"; WinHttpCloseHandle(session); return false; }
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request) { error = L"WinHttpOpenRequest"; WinHttpCloseHandle(connect); WinHttpCloseHandle(session); return false; }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    std::wstring headers = L"User-Agent: Gotchu/" GOTCHU_VERSION_WSTR L"\r\n";
    if (accept && accept[0]) { headers += L"Accept: "; headers += accept; headers += L"\r\n"; }
    BOOL ok = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(request, nullptr);
    DWORD status = 0, statusSize = sizeof(status);
    if (ok)
    {
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
            status = 0;
        if (status < 200 || status >= 300) { error = L"HTTP " + std::to_wstring(status); ok = FALSE; }
    }
    else
    {
        error = L"WinHTTP " + std::to_wstring(GetLastError());
    }
    if (ok)
    {
        const size_t kMaxBody = 256 * 1024;
        for (;;)
        {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { error = L"WinHttpQueryDataAvailable"; break; }
            if (available == 0) break;
            if (body.size() + available > kMaxBody) available = (DWORD)(kMaxBody - body.size());
            if (available == 0) break;
            std::vector<char> chunk(available);
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read)) { error = L"WinHttpReadData"; break; }
            if (read == 0) break;
            body.append(chunk.data(), read);
        }
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return ok && !body.empty();
}

bool winHttpDownload(const std::wstring& url, const std::wstring& destPath, std::wstring& error)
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
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { error = L"URL (" + std::to_wstring(GetLastError()) + L")"; return false; }
    HINTERNET session = WinHttpOpen(L"Gotchu/" GOTCHU_VERSION_WSTR, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { error = L"WinHttpOpen"; return false; }
    WinHttpSetTimeouts(session, 15000, 15000, 30000, 30000);
    HINTERNET connect = WinHttpConnect(session, host, uc.nPort, 0);
    if (!connect) { error = L"WinHttpConnect"; WinHttpCloseHandle(session); return false; }
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request) { error = L"WinHttpOpenRequest"; WinHttpCloseHandle(connect); WinHttpCloseHandle(session); return false; }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    std::wstring headers = L"User-Agent: Gotchu/" GOTCHU_VERSION_WSTR L"\r\nAccept: application/octet-stream\r\n";
    BOOL ok = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(request, nullptr);
    DWORD status = 0, statusSize = sizeof(status);
    if (ok)
    {
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX))
            status = 0;
        if (status < 200 || status >= 300) { error = L"HTTP " + std::to_wstring(status); ok = FALSE; }
    }
    else
    {
        error = L"WinHTTP " + std::to_wstring(GetLastError());
    }
    HANDLE file = INVALID_HANDLE_VALUE;
    if (ok)
    {
        util::deleteFileForce(destPath);
        file = CreateFileW(destPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) { error = L"CreateFile (" + std::to_wstring(GetLastError()) + L")"; ok = FALSE; }
    }
    while (ok)
    {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request, &available)) { error = L"WinHttpQueryDataAvailable"; ok = FALSE; break; }
        if (available == 0) break;
        std::vector<char> chunk(std::min<DWORD>(available, 64 * 1024));
        DWORD read = 0;
        if (!WinHttpReadData(request, chunk.data(), (DWORD)chunk.size(), &read)) { error = L"WinHttpReadData"; ok = FALSE; break; }
        if (read == 0) break;
        DWORD written = 0;
        if (!WriteFile(file, chunk.data(), read, &written, nullptr) || written != read) { error = L"WriteFile"; ok = FALSE; break; }
    }
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    if (!ok) util::deleteFileForce(destPath);
    return ok;
}

// ---------------------------------------------------------------------------
// Thông tin bản phát hành mới nhất
// ---------------------------------------------------------------------------

struct ReleaseInfo
{
    std::wstring version;      // "3.2.1"
    std::wstring tag;          // "v3.2.1"
    std::wstring releaseUrl;
    std::wstring notesRaw;     // body (Markdown)
    std::wstring assetName;
    std::wstring assetUrl;
    std::wstring checksumUrl;
};

bool fetchReleaseInfo(ReleaseInfo& out, std::wstring& error)
{
    out = ReleaseInfo();
    error.clear();
    std::wstring feed = trim(util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"UpdateFeed"));
    if (feed.empty()) feed = util::getEnv(L"GOTCHU_UPDATE_FEED");
    if (feed.empty()) feed = L"https://api.github.com/repos/BeSuaIT/gotchu/releases/latest";
    std::string body;
    if (!winHttpGet(feed, L"application/vnd.github+json", body, error)) return false;

    std::string tag, url, notes;
    if (!readJsonStringField(body, "tag_name", tag) || tag.empty()) { error = L"tag_name"; return false; }
    std::wstring tagW = trim(util::utf8ToWide(tag));
    if (!tagW.empty() && (tagW[0] == L'v' || tagW[0] == L'V')) tagW.erase(tagW.begin());
    if (tagW.empty()) { error = L"tag_name"; return false; }
    out.tag = tagW;
    out.version = tagW;
    if (readJsonStringField(body, "html_url", url) && !url.empty()) out.releaseUrl = util::utf8ToWide(url);
    else out.releaseUrl = kReleasesUrl;
    if (readJsonStringField(body, "body", notes)) out.notesRaw = util::utf8ToWide(notes);

    std::wstring preferred = L"Gotchu-Setup-" + out.version + L".exe";
    std::vector<AssetRef> assets = readAssets(body);
    std::wstring fallbackName, fallbackUrl;
    for (const AssetRef& a : assets)
    {
        std::wstring lower = toLower(a.name);
        if (lower.size() < 4 || lower.compare(lower.size() - 4, 4, L".exe") != 0) continue;
        if (a.name.compare(0, 12, L"Gotchu-Setup") != 0) continue;
        if (_wcsicmp(a.name.c_str(), preferred.c_str()) == 0) { out.assetName = a.name; out.assetUrl = a.url; break; }
        if (fallbackName.empty() && a.name.find(L"Setup") != std::wstring::npos) { fallbackName = a.name; fallbackUrl = a.url; }
    }
    if (out.assetName.empty()) { out.assetName = fallbackName; out.assetUrl = fallbackUrl; }
    if (!out.assetName.empty())
    {
        std::wstring wanted = out.assetName + L".sha256";
        for (const AssetRef& a : assets)
        {
            if (_wcsicmp(a.name.c_str(), wanted.c_str()) == 0) { out.checksumUrl = a.url; break; }
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Cài bản mới: tải bộ cài mới → xác minh SHA-256 → rút DLL nhúng → thay DLL đang cài
// ---------------------------------------------------------------------------

std::wstring installDirPath() { return util::pathJoin(util::getLocalAppData(), L"Gotchu"); }
std::wstring installedDllPath(bool x64) { return util::pathJoin(installDirPath(), x64 ? L"Gotchu.AddIn.x64.dll" : L"Gotchu.AddIn.x86.dll"); }

void cleanupOldFiles()
{
    std::wstring dir = installDirPath();
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\Gotchu.AddIn.*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do
    {
        std::wstring name = fd.cFileName;
        std::wstring lower = toLower(name);
        if (lower.find(L".old") != std::wstring::npos || lower.find(L".new") != std::wstring::npos)
            util::deleteFileForce(util::pathJoin(dir, name));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

bool loadSelfResourceFromModule(HMODULE mod, int id, std::vector<unsigned char>& out)
{
    out.clear();
    HRSRC res = FindResourceW(mod, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return false;
    DWORD size = SizeofResource(mod, res);
    HGLOBAL handle = LoadResource(mod, res);
    if (!handle || size == 0) return false;
    const void* ptr = LockResource(handle);
    if (!ptr) return false;
    const unsigned char* bytes = (const unsigned char*)ptr;
    out.assign(bytes, bytes + size);
    return true;
}

bool replaceOneDll(const std::wstring& target, const std::vector<unsigned char>& data, std::wstring& error)
{
    std::wstring tmp = target + L".new";
    std::wstring backup = target + L".old." + std::to_wstring(GetCurrentProcessId());
    util::deleteFileForce(tmp);
    util::deleteFileForce(backup);
    if (!util::writeFileBytes(tmp, data.data(), data.size()))
    {
        error = L"write " + util::fileName(target) + L" (" + std::to_wstring(GetLastError()) + L")";
        util::deleteFileForce(tmp);
        return false;
    }
    bool hadOld = util::fileExists(target);
    if (hadOld && !MoveFileExW(target.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING))
    {
        error = L"rename " + util::fileName(target) + L" (" + std::to_wstring(GetLastError()) + L")";
        util::deleteFileForce(tmp);
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        error = L"replace " + util::fileName(target) + L" (" + std::to_wstring(GetLastError()) + L")";
        util::deleteFileForce(tmp);
        if (hadOld) MoveFileExW(backup.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING);
        return false;
    }
    util::deleteFileForce(backup);
    return true;
}

// Trả về true nếu đã cài xong DLL mới vào %LOCALAPPDATA%\Gotchu. notesOut = changelog ngắn gọn.
bool downloadInstallerAndApply(const ReleaseInfo& info, std::wstring& notesOut, std::wstring& error)
{
    error.clear();
    notesOut = util::summarizeReleaseNotes(info.notesRaw);
    if (notesOut.empty()) notesOut = loc::t(L"update.no_notes");
    if (info.assetUrl.empty() || info.assetName.empty()) { error = loc::t(L"update.err_no_asset"); return false; }

    std::wstring updatesDir = util::pathJoin(util::pathJoin(util::getLocalAppData(), L"Gotchu"), L"updates");
    util::ensureDir(updatesDir);
    std::wstring setupPath = util::pathJoin(updatesDir, info.assetName);
    std::wstring partPath = setupPath + L".part";

    if (!winHttpDownload(info.assetUrl, partPath, error))
    {
        util::deleteFileForce(partPath);
        return false;
    }

    if (!info.checksumUrl.empty())
    {
        std::string text;
        std::wstring checkErr;
        if (!winHttpGet(info.checksumUrl, nullptr, text, checkErr))
        {
            util::deleteFileForce(partPath);
            error = checkErr;
            return false;
        }
        std::string expected;
        size_t i = 0;
        while (i < text.size())
        {
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) i++;
            size_t start = i;
            while (i < text.size() && !(text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) i++;
            if (i - start == 64) { expected = text.substr(start, 64); break; }
        }
        std::string actual;
        if (expected.empty() || !util::sha256File(partPath, actual) || _stricmp(expected.c_str(), actual.c_str()) != 0)
        {
            util::deleteFileForce(partPath);
            error = loc::t(L"update.err_checksum");
            return false;
        }
    }

    util::deleteFileForce(setupPath);
    if (!MoveFileExW(partPath.c_str(), setupPath.c_str(), MOVEFILE_REPLACE_EXISTING))
    {
        error = L"move (" + std::to_wstring(GetLastError()) + L")";
        util::deleteFileForce(partPath);
        return false;
    }

    std::vector<unsigned char> dllX64, dllX86;
    HMODULE setupMod = LoadLibraryExW(setupPath.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);
    if (!setupMod)
    {
        util::deleteFileForce(setupPath);
        error = loc::t(L"update.err_extract");
        return false;
    }
    bool gotX64 = loadSelfResourceFromModule(setupMod, kSetupPayloadX64, dllX64);
    bool gotX86 = loadSelfResourceFromModule(setupMod, kSetupPayloadX86, dllX86);
    FreeLibrary(setupMod);
    util::deleteFileForce(setupPath);
    if (!gotX64 || !gotX86)
    {
        error = loc::t(L"update.err_extract");
        return false;
    }

    if (!replaceOneDll(installedDllPath(true), dllX64, error)) return false;
    if (!replaceOneDll(installedDllPath(false), dllX86, error))
    {
        // Không rollback được DLL x64 cũ đã bị đổi tên; báo lỗi để lần kiểm tra sau thử lại.
        return false;
    }
    cleanupOldFiles();

    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"InstalledVersion", info.version);
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotice", info.version);
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotes", notesOut);
    return true;
}

// ---------------------------------------------------------------------------
// Cấu hình & thời điểm kiểm tra
// ---------------------------------------------------------------------------

long long lastCheckTime()
{
    std::wstring value = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"LastUpdateCheck");
    if (value.empty()) return 0;
    return _wtoi64(value.c_str());
}

bool shouldAutoCheckNow()
{
    long long last = lastCheckTime();
    if (last <= 0) return true;
    long long now = (long long)std::time(nullptr);
    if (now < last) return true;
    return now - last >= kCheckIntervalSeconds;
}

void markCheckedNow()
{
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"LastUpdateCheck", std::to_wstring((long long)std::time(nullptr)));
}

// ---------------------------------------------------------------------------
// Cửa sổ message-only để báo kết quả lên luồng UI của Word
// ---------------------------------------------------------------------------

struct NoticeData
{
    std::wstring version;
    std::wstring notes;
};

void showNoticeBox(HWND owner, const wchar_t* titleKey, const wchar_t* textKey, const NoticeData& data)
{
    std::wstring text = loc::f(textKey, { data.version, data.notes });
    MessageBoxW(owner, text.c_str(), loc::t(titleKey), MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK notifyWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)wParam;
    switch (msg)
    {
    case WM_APP_UPDATE_SUCCESS:
    case WM_APP_UPDATE_APPLIED:
    {
        std::unique_ptr<NoticeData> data((NoticeData*)lParam);
        if (data)
        {
            const wchar_t* titleKey = msg == WM_APP_UPDATE_SUCCESS ? L"update.done_title" : L"update.auto_done_title";
            const wchar_t* textKey = msg == WM_APP_UPDATE_SUCCESS ? L"update.done_text" : L"update.auto_done_text";
            showNoticeBox(nullptr, titleKey, textKey, *data);
        }
        DestroyWindow(hwnd);
        return 0;
    }
    case WM_APP_UPDATE_NONE:
        DestroyWindow(hwnd);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool ensureNotifyClass()
{
    static bool registered = false;
    if (registered) return true;
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = notifyWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kNotifyClass;
    if (RegisterClassW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
    {
        registered = true;
        return true;
    }
    return false;
}

HWND createNotifyWindow()
{
    if (!ensureNotifyClass()) return nullptr;
    return CreateWindowExW(0, kNotifyClass, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void postNotice(UINT msg, const std::wstring& version, const std::wstring& notes)
{
    HWND notify = createNotifyWindow();
    if (!notify) return;
    NoticeData* data = new NoticeData{ version, notes };
    if (!PostMessageW(notify, msg, 0, (LPARAM)data))
    {
        delete data;
        DestroyWindow(notify);
    }
}

struct AutoCheckContext
{
    HWND notify = nullptr;
};

DWORD WINAPI autoCheckThreadProc(LPVOID param)
{
    std::unique_ptr<AutoCheckContext> ctx((AutoCheckContext*)param);
    ReleaseInfo info;
    std::wstring error;
    if (fetchReleaseInfo(info, error) && util::compareVersions(info.version, GOTCHU_VERSION_WSTR) > 0)
    {
        std::wstring notes, applyError;
        if (downloadInstallerAndApply(info, notes, applyError))
        {
            NoticeData* data = new NoticeData{ info.version, notes };
            if (!PostMessageW(ctx->notify, WM_APP_UPDATE_APPLIED, 0, (LPARAM)data)) delete data;
            return 0;
        }
        logx::info(L"Auto update failed: " + applyError);
    }
    PostMessageW(ctx->notify, WM_APP_UPDATE_NONE, 0, 0);
    return 0;
}

// Hiện thông báo "cập nhật thành công" nếu lần chạy trước vừa thay DLL xong.
void showPendingSuccessNotice()
{
    bool found = false;
    std::wstring pending = trim(util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotice", 0, &found));
    if (!found || pending.empty()) return;
    std::wstring notes = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotes");
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotice", L"");
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"PendingUpdateNotes", L"");
    if (util::compareVersions(pending, GOTCHU_VERSION_WSTR) != 0) return;
    if (notes.empty()) notes = loc::t(L"update.no_notes");
    postNotice(WM_APP_UPDATE_SUCCESS, pending, notes);
}

// ---------------------------------------------------------------------------
// Hộp thoại Kiểm tra cập nhật (thủ công)
// ---------------------------------------------------------------------------

struct UpdateDialogState
{
    HINSTANCE hInst = nullptr;
    HWND dlg = nullptr;
    bool busy = false;
    bool newer = false;
    bool hasInfo = false;
    ReleaseInfo pending;
    std::wstring notes;

    HBRUSH brCream = nullptr;
    HBRUSH brHeader = nullptr;
    HBRUSH brWhite = nullptr;
    HFONT fTitle = nullptr;
    HFONT fSubtitle = nullptr;
    HFONT fBody = nullptr;
    HFONT fSmall = nullptr;
    HFONT fSmallBold = nullptr;
    HFONT fVersion = nullptr;
    HFONT fBtn = nullptr;
    HICON logo = nullptr;

    void initGfx()
    {
        brCream = CreateSolidBrush(ui::Cream);
        brHeader = CreateSolidBrush(ui::DarkGreen);
        brWhite = CreateSolidBrush(ui::White);
        fTitle = ui::createFont(15.0, true, false, false, L"Segoe UI");
        fSubtitle = ui::createFont(9.0, false, false, false, L"Segoe UI");
        fBody = ui::createFont(9.75, false, false, false, L"Segoe UI");
        fSmall = ui::createFont(8.75, false, false, false, L"Segoe UI");
        fSmallBold = ui::createFont(8.25, true, false, false, L"Segoe UI");
        fVersion = ui::createFont(10.0, true, false, false, L"Segoe UI");
        fBtn = ui::createFont(9.75, false, false, false, L"Segoe UI");
        logo = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_GOTCHU), IMAGE_ICON, ui::sx(40), ui::sy(40), LR_DEFAULTCOLOR);
    }

    void destroyGfx()
    {
        HBRUSH brushes[] = { brCream, brHeader, brWhite };
        for (HBRUSH b : brushes) if (b) DeleteObject(b);
        HFONT fonts[] = { fTitle, fSubtitle, fBody, fSmall, fSmallBold, fVersion, fBtn };
        ui::destroyFonts(fonts, _countof(fonts));
        if (logo) DestroyIcon(logo);
        brCream = brHeader = brWhite = nullptr;
        fTitle = fSubtitle = fBody = fSmall = fSmallBold = fVersion = fBtn = nullptr;
        logo = nullptr;
    }
};

UpdateDialogState* updateState(HWND hwnd) { return (UpdateDialogState*)GetWindowLongPtrW(hwnd, DWLP_USER); }

struct ManualCheckResult
{
    bool ok = false;
    ReleaseInfo info;
    std::wstring notes;
    std::wstring error;
};

struct ManualDownloadResult
{
    bool ok = false;
    std::wstring version;
    std::wstring notes;
    std::wstring error;
};

DWORD WINAPI manualCheckThread(LPVOID param)
{
    HWND hwnd = (HWND)param;
    ManualCheckResult* res = new ManualCheckResult();
    if (fetchReleaseInfo(res->info, res->error))
    {
        res->ok = true;
        res->notes = util::summarizeReleaseNotes(res->info.notesRaw);
    }
    if (!PostMessageW(hwnd, WM_APP_CHECK_DONE, 0, (LPARAM)res)) delete res;
    return 0;
}

struct ManualDownloadCtx
{
    HWND hwnd = nullptr;
    ReleaseInfo info;
};

DWORD WINAPI manualDownloadThread(LPVOID param)
{
    std::unique_ptr<ManualDownloadCtx> ctx((ManualDownloadCtx*)param);
    ManualDownloadResult* res = new ManualDownloadResult();
    res->version = ctx->info.version;
    res->ok = downloadInstallerAndApply(ctx->info, res->notes, res->error);
    if (!PostMessageW(ctx->hwnd, WM_APP_DOWNLOAD_DONE, 0, (LPARAM)res)) delete res;
    return 0;
}

void setUpdateButtons(HWND hwnd, UpdateDialogState* st)
{
    bool canUpdate = st->hasInfo && st->newer && !st->busy;
    EnableWindow(GetDlgItem(hwnd, IDC_UPD_BTN_UPDATE), canUpdate ? TRUE : FALSE);
    EnableWindow(GetDlgItem(hwnd, IDC_UPD_CHK_AUTO), st->busy ? FALSE : TRUE);
    EnableWindow(GetDlgItem(hwnd, IDC_UPD_BTN_CLOSE), st->busy ? FALSE : TRUE);
    EnableWindow(GetDlgItem(hwnd, IDC_UPD_BTN_RELEASES), st->busy ? FALSE : TRUE);
}

void renderNotes(HWND hwnd, UpdateDialogState* st)
{
    std::wstring text = st->notes;
    if (text.empty() && !st->busy) text = loc::t(L"update.no_notes");
    SetDlgItemTextW(hwnd, IDC_UPD_NOTES, text.c_str());
}

INT_PTR CALLBACK UpdateDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UpdateDialogState* st = updateState(hwnd);
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        st = (UpdateDialogState*)lParam;
        st->dlg = hwnd;
        st->hInst = (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE);
        SetWindowLongPtrW(hwnd, DWLP_USER, (LONG_PTR)st);
        ui::setDialogIcon(hwnd, st->hInst, IDI_GOTCHU);
        ui::sizeDialogClient(hwnd, 640, 500);
        ui::centerWindow(hwnd, GetWindow(hwnd, GW_OWNER));
        SetWindowTextW(hwnd, loc::t(L"update.dialog_title"));
        st->initGfx();

        ui::label(hwnd, IDC_UPD_HEADING, loc::t(L"update.heading"), 70, 8, 550, 30, st->fTitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_SUBTITLE, loc::t(L"update.subtitle"), 72, 38, 550, 22, st->fSubtitle, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_VERSION, loc::f(L"update.current_version", { GOTCHU_VERSION_WSTR }), 24, 84, 592, 22, st->fVersion, SS_NOPREFIX);
        ui::label(hwnd, IDC_UPD_INFO, loc::t(L"update.checking"), 24, 110, 592, 44, st->fBody, SS_NOPREFIX);

        ui::label(hwnd, IDC_UPD_NOTES_LABEL, loc::t(L"update.notes_label"), 24, 158, 592, 18, st->fSmallBold, SS_NOPREFIX);
        HWND notes = ui::control(hwnd, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                                 WS_VSCROLL | ES_NOHIDESEL, WS_EX_CLIENTEDGE, IDC_UPD_NOTES, 24, 178, 592, 164, st->fBody);
        (void)notes;

        HWND chk = ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"update.auto_check")).c_str(),
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, IDC_UPD_CHK_AUTO,
                               24, 356, 592, 24, st->fBody);
        SendMessageW(chk, BM_SETCHECK, autoCheckEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"update.btn_update")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDC_UPD_BTN_UPDATE,
                    24, 412, 190, 38, st->fBtn);
        ui::label(hwnd, IDC_UPD_BTN_RELEASES, escapeAmp(loc::t(L"update.btn_releases")).c_str(), 232, 420, 260, 24, st->fSmall, SS_NOTIFY | SS_NOPREFIX);
        ui::control(hwnd, L"BUTTON", escapeAmp(loc::t(L"options.btn_close")).c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, IDC_UPD_BTN_CLOSE,
                    502, 412, 114, 38, st->fBtn);
        st->busy = false;
        st->hasInfo = false;
        st->newer = false;
        setUpdateButtons(hwnd, st);
        renderNotes(hwnd, st);
        HANDLE th = CreateThread(nullptr, 0, manualCheckThread, hwnd, 0, nullptr);
        if (th) CloseHandle(th);
        else SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::t(L"update.err_check"));
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_UPD_HEADING || id == IDC_UPD_SUBTITLE)
        {
            SetTextColor(hdc, id == IDC_UPD_HEADING ? ui::HeaderText : ui::HeaderSubText);
            SetBkColor(hdc, ui::DarkGreen);
            return (LRESULT)st->brHeader;
        }
        if (id == IDC_UPD_NOTES_LABEL)
        {
            SetTextColor(hdc, ui::Muted);
            SetBkColor(hdc, ui::Cream);
            return (LRESULT)st->brCream;
        }
        if (id == IDC_UPD_BTN_RELEASES)
        {
            SetTextColor(hdc, ui::LinkRed);
            SetBkColor(hdc, ui::Cream);
            return (LRESULT)st->brCream;
        }
        SetTextColor(hdc, id == IDC_UPD_VERSION ? ui::Green : ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->brCream;
    }
    case WM_CTLCOLOREDIT:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        int id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_UPD_NOTES)
        {
            SetTextColor(hdc, ui::Ink);
            SetBkColor(hdc, ui::White);
            return (LRESULT)st->brWhite;
        }
        break;
    }
    case WM_CTLCOLORBTN:
    {
        if (!st) break;
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, ui::Ink);
        SetBkColor(hdc, ui::Cream);
        return (LRESULT)st->brCream;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        if (!st) break;
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        ui::fillRectColor(hdc, rc, ui::Cream);
        RECT header = { 0, 0, rc.right, ui::sy(68) };
        ui::fillRectColor(hdc, header, ui::DarkGreen);
        RECT accent = { 0, header.bottom - ui::sy(3), rc.right, header.bottom };
        ui::fillRectColor(hdc, accent, ui::HeaderAccent);
        if (st->logo)
            DrawIconEx(hdc, ui::sx(18), ui::sy(14), st->logo, ui::sx(40), ui::sy(40), 0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &ps);
        return TRUE;
    }
    case WM_APP_CHECK_DONE:
    {
        if (!st) break;
        std::unique_ptr<ManualCheckResult> res((ManualCheckResult*)lParam);
        if (res->ok)
        {
            st->pending = res->info;
            st->hasInfo = true;
            st->notes = res->notes;
            st->newer = util::compareVersions(res->info.version, GOTCHU_VERSION_WSTR) > 0;
            if (st->newer)
                SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::f(L"update.found", { res->info.version, GOTCHU_VERSION_WSTR }).c_str());
            else
            {
                std::wstring shown = util::compareVersions(res->info.version, GOTCHU_VERSION_WSTR) < 0 ? std::wstring(GOTCHU_VERSION_WSTR) : res->info.version;
                SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::f(L"update.latest", { shown }).c_str());
                SetDlgItemTextW(hwnd, IDC_UPD_VERSION, loc::f(L"update.current_version", { GOTCHU_VERSION_WSTR }).c_str());
            }
            renderNotes(hwnd, st);
            setUpdateButtons(hwnd, st);
            if (st->newer) SetFocus(GetDlgItem(hwnd, IDC_UPD_BTN_UPDATE));
        }
        else
        {
            std::wstring text = loc::f(L"update.failed_check_manual", { res->error.empty() ? L"?" : res->error });
            SetDlgItemTextW(hwnd, IDC_UPD_INFO, text.c_str());
            setUpdateButtons(hwnd, st);
        }
        return TRUE;
    }
    case WM_APP_DOWNLOAD_DONE:
    {
        if (!st) break;
        std::unique_ptr<ManualDownloadResult> res((ManualDownloadResult*)lParam);
        st->busy = false;
        if (res->ok)
        {
            std::wstring text = loc::f(L"update.auto_done_text", { res->version, res->notes });
            MessageBoxW(hwnd, text.c_str(), loc::t(L"update.auto_done_title"), MB_OK | MB_ICONINFORMATION);
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::f(L"update.failed_download", { res->error.empty() ? L"?" : res->error }).c_str());
        setUpdateButtons(hwnd, st);
        return TRUE;
    }
    case WM_COMMAND:
    {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_UPD_CHK_AUTO && code == BN_CLICKED)
        {
            bool on = SendMessageW(GetDlgItem(hwnd, IDC_UPD_CHK_AUTO), BM_GETCHECK, 0, 0) == BST_CHECKED;
            setAutoCheckEnabled(on);
            return TRUE;
        }
        if (id == IDC_UPD_BTN_UPDATE && code == BN_CLICKED)
        {
            if (st->busy || !st->hasInfo || !st->newer) return TRUE;
            st->busy = true;
            setUpdateButtons(hwnd, st);
            SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::f(L"update.downloading", { st->pending.version }).c_str());
            ManualDownloadCtx* ctx = new ManualDownloadCtx{ hwnd, st->pending };
            HANDLE th = CreateThread(nullptr, 0, manualDownloadThread, ctx, 0, nullptr);
            if (th) CloseHandle(th);
            else
            {
                delete ctx;
                st->busy = false;
                SetDlgItemTextW(hwnd, IDC_UPD_INFO, loc::f(L"update.failed_download", { L"CreateThread" }).c_str());
                setUpdateButtons(hwnd, st);
            }
            return TRUE;
        }
        if (id == IDC_UPD_BTN_RELEASES && code == STN_CLICKED)
        {
            HINSTANCE result = ShellExecuteW(hwnd, L"open", kReleasesUrl, nullptr, nullptr, SW_SHOWNORMAL);
            if ((INT_PTR)result <= 32)
            {
                std::wstring message = loc::f(L"update.open_failed", { util::win32ErrorText(GetLastError()) });
                MessageBoxW(hwnd, message.c_str(), loc::t(L"update.dialog_title"), MB_OK | MB_ICONERROR);
            }
            return TRUE;
        }
        if ((id == IDC_UPD_BTN_CLOSE || id == IDCANCEL) && (code == BN_CLICKED || code == 0))
        {
            if (!st->busy) EndDialog(hwnd, IDOK);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        if (st && !st->busy) EndDialog(hwnd, IDOK);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

bool autoCheckEnabled()
{
    bool found = false;
    std::wstring value = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, L"AutoUpdateCheck", 0, &found);
    if (!found) return true;
    std::wstring v = toLower(trim(value));
    return !(v == L"0" || v == L"false" || v == L"off" || v == L"no");
}

void setAutoCheckEnabled(bool enabled)
{
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"AutoUpdateCheck", enabled ? L"1" : L"0");
}

void startAutoCheck()
{
    cleanupOldFiles();
    showPendingSuccessNotice();
    if (!autoCheckEnabled() || !shouldAutoCheckNow()) return;
    markCheckedNow();
    HWND notify = createNotifyWindow();
    if (!notify) return;
    AutoCheckContext* ctx = new AutoCheckContext{ notify };
    HANDLE th = CreateThread(nullptr, 0, autoCheckThreadProc, ctx, 0, nullptr);
    if (th) CloseHandle(th);
    else { delete ctx; DestroyWindow(notify); }
}

void showUpdateDialog(HINSTANCE hInst, HWND owner)
{
    UpdateDialogState state;
    DialogBoxParamW(hInst, MAKEINTRESOURCEW(IDD_UPDATE), owner, UpdateDlgProc, (LPARAM)&state);
    state.destroyGfx();
}

} // namespace addin_update
