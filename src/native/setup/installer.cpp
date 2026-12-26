#include "installer.h"
#include "resource.h"
#include "../version.h"
#include "../common/util.h"
#include "../core/text_util.h"
#include <tlhelp32.h>
#include <winver.h>
#include <vector>
#include <algorithm>

using namespace gotchu;

namespace install {

const wchar_t* const kClsid = L"{0F317010-C158-4190-AF30-F3203BD84317}";
const wchar_t* const kProgId = L"Gotchu.WordAddIn";
static const wchar_t* const kSettingsPath = L"Software\\BeSuaIT\\Gotchu";

struct RegView
{
    REGSAM flag;
    bool is64;
};

static std::vector<RegView> registryViews()
{
    std::vector<RegView> result;
    if (isWindows64())
    {
        result.push_back({ KEY_WOW64_64KEY, true });
        result.push_back({ KEY_WOW64_32KEY, false });
    }
    else
    {
        result.push_back({ 0, false });
    }
    return result;
}

bool isWindows64()
{
    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    return si.wProcessorArchitecture != PROCESSOR_ARCHITECTURE_INTEL;
}

std::wstring version3() { return GOTCHU_VERSION_WSTR; }

std::wstring installDir()
{
    return util::pathJoin(util::getLocalAppData(), L"Gotchu");
}

std::wstring dllPath(bool x64)
{
    return util::pathJoin(installDir(), x64 ? L"Gotchu.AddIn.x64.dll" : L"Gotchu.AddIn.x86.dll");
}

std::wstring currentExePath()
{
    return util::modulePath(nullptr);
}

static std::wstring addinKeyPath()
{
    return std::wstring(L"Software\\Microsoft\\Office\\Word\\Addins\\") + kProgId;
}

static bool regReadString(const std::wstring& subKey, const wchar_t* valueName, REGSAM view, std::wstring& out)
{
    out.clear();
    HKEY h = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, subKey.c_str(), 0, KEY_READ | view, &h) != ERROR_SUCCESS) return false;
    DWORD type = 0, bytes = 0;
    LONG r = RegQueryValueExW(h, valueName, nullptr, &type, nullptr, &bytes);
    bool ok = false;
    if (r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && bytes >= sizeof(wchar_t))
    {
        std::wstring buf(bytes / sizeof(wchar_t), L'\0');
        r = RegQueryValueExW(h, valueName, nullptr, &type, (LPBYTE)&buf[0], &bytes);
        if (r == ERROR_SUCCESS)
        {
            while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
            out = buf;
            ok = true;
        }
    }
    RegCloseKey(h);
    return ok;
}

static bool regReadHkcuString(const std::wstring& subKey, const wchar_t* valueName, REGSAM view, std::wstring& out)
{
    out.clear();
    HKEY h = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey.c_str(), 0, KEY_READ | view, &h) != ERROR_SUCCESS) return false;
    DWORD type = 0, bytes = 0;
    LONG r = RegQueryValueExW(h, valueName, nullptr, &type, nullptr, &bytes);
    bool ok = false;
    if (r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && bytes >= sizeof(wchar_t))
    {
        std::wstring buf(bytes / sizeof(wchar_t), L'\0');
        r = RegQueryValueExW(h, valueName, nullptr, &type, (LPBYTE)&buf[0], &bytes);
        if (r == ERROR_SUCCESS)
        {
            while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
            out = buf;
            ok = true;
        }
    }
    RegCloseKey(h);
    return ok;
}

bool isWordRunning()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe;
    ZeroMemory(&pe, sizeof(pe));
    pe.dwSize = sizeof(pe);
    bool running = false;
    if (Process32FirstW(snap, &pe))
    {
        do
        {
            if (_wcsicmp(pe.szExeFile, L"WINWORD.EXE") == 0) { running = true; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return running;
}

OfficeInfo detectOffice()
{
    OfficeInfo info;
    std::vector<RegView> views = registryViews();

    // 1) Click-to-Run: giá trị Platform cho biết chính xác Office 32-bit hay 64-bit.
    for (const RegView& v : views)
    {
        std::wstring platform;
        if (regReadString(L"SOFTWARE\\Microsoft\\Office\\ClickToRun\\Configuration", L"Platform", v.flag, platform))
        {
            std::wstring p = toLower(trim(platform));
            if (p == L"x64") { info.found = true; info.is64 = true; return info; }
            if (p == L"x86") { info.found = true; info.is64 = false; return info; }
        }
    }

    // 2) Office dạng MSI (2007/2010/2013/2016): khóa InstallRoot trong view 64 hoặc 32.
    static const wchar_t* const versions[] = { L"16.0", L"15.0", L"14.0", L"12.0" };
    for (const RegView& v : views)
    {
        for (const wchar_t* ver : versions)
        {
            std::wstring sub = std::wstring(L"SOFTWARE\\Microsoft\\Office\\") + ver + L"\\Word\\InstallRoot";
            std::wstring path;
            if (regReadString(sub, L"Path", v.flag, path) && !trim(path).empty())
            {
                info.found = true;
                info.is64 = (v.flag == KEY_WOW64_64KEY);
                return info;
            }
        }
    }

    // 3) App Paths của WINWORD.EXE.
    for (const RegView& v : views)
    {
        std::wstring path;
        if (regReadString(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\Winword.exe", L"", v.flag, path) && !trim(path).empty())
        {
            info.found = true;
            info.is64 = (v.flag == KEY_WOW64_64KEY);
            return info;
        }
    }

    // 4) Dò tệp WINWORD.EXE ở các thư mục cài đặt phổ biến.
    wchar_t pf[MAX_PATH] = L"", pf86[MAX_PATH] = L"";
    GetEnvironmentVariableW(L"ProgramFiles", pf, MAX_PATH);
    GetEnvironmentVariableW(L"ProgramFiles(x86)", pf86, MAX_PATH);
    static const wchar_t* const rels[] = {
        L"Microsoft Office\\root\\Office16\\WINWORD.EXE",
        L"Microsoft Office\\Office16\\WINWORD.EXE",
        L"Microsoft Office\\Office15\\WINWORD.EXE",
        L"Microsoft Office\\Office14\\WINWORD.EXE",
        L"Microsoft Office\\Office12\\WINWORD.EXE"
    };
    if (isWindows64() && pf[0])
    {
        for (const wchar_t* rel : rels)
        {
            if (util::fileExists(util::pathJoin(pf, rel))) { info.found = true; info.is64 = true; return info; }
        }
    }
    if (pf86[0])
    {
        for (const wchar_t* rel : rels)
        {
            if (util::fileExists(util::pathJoin(pf86, rel))) { info.found = true; info.is64 = false; return info; }
        }
    }
    if (!isWindows64() && pf[0])
    {
        for (const wchar_t* rel : rels)
        {
            if (util::fileExists(util::pathJoin(pf, rel))) { info.found = true; info.is64 = false; return info; }
        }
    }
    return info;
}

static std::wstring productVersionFromDll(const std::wstring& path)
{
    DWORD dummy = 0;
    DWORD size = GetFileVersionInfoSizeW(path.c_str(), &dummy);
    if (size == 0) return L"";
    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return L"";
    VS_FIXEDFILEINFO* ffi = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\", (LPVOID*)&ffi, &len) || !ffi) return L"";
    wchar_t buf[64];
    swprintf(buf, 64, L"%u.%u.%u", HIWORD(ffi->dwFileVersionMS), LOWORD(ffi->dwFileVersionMS), HIWORD(ffi->dwFileVersionLS));
    return buf;
}

InstalledInfo installedInfo()
{
    InstalledInfo info;
    for (const RegView& v : registryViews())
    {
        bool keyExists = util::regKeyExists(HKEY_CURRENT_USER, addinKeyPath(), v.flag);
        if (keyExists && util::fileExists(dllPath(v.is64))) info.registered = true;
    }
    std::wstring lang, ver;
    if (regReadHkcuString(kSettingsPath, L"Language", 0, lang))
    {
        std::wstring l = toLower(trim(lang));
        if (l == L"vi" || l == L"en") info.language = l;
    }
    if (regReadHkcuString(kSettingsPath, L"InstalledVersion", 0, ver) && !trim(ver).empty())
        info.version = trim(ver);
    if (info.version.empty())
    {
        std::wstring v = productVersionFromDll(dllPath(false));
        if (v.empty()) v = productVersionFromDll(dllPath(true));
        if (!v.empty()) info.version = v;
    }
    return info;
}

static bool loadSelfResource(int id, std::vector<unsigned char>& out)
{
    out.clear();
    HMODULE self = GetModuleHandleW(nullptr);
    HRSRC res = FindResourceW(self, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return false;
    DWORD size = SizeofResource(self, res);
    HGLOBAL handle = LoadResource(self, res);
    if (!handle || size == 0) return false;
    const unsigned char* data = (const unsigned char*)LockResource(handle);
    if (!data) return false;
    out.assign(data, data + size);
    return true;
}

static void writeAtomic(const std::wstring& target, const std::vector<unsigned char>& data)
{
    std::wstring tmp = target + L".tmp";
    if (!util::writeFileBytes(tmp, data.data(), data.size()))
        throw SetupError(L"Could not write " + target + L": " + util::win32ErrorText(GetLastError()));
    if (!MoveFileExW(tmp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        DWORD err = GetLastError();
        util::deleteFileForce(tmp);
        throw SetupError(L"Could not install " + target + L": " + util::win32ErrorText(err));
    }
}

static void writeRegString(const std::wstring& subKey, const wchar_t* valueName, const std::wstring& value, REGSAM view)
{
    if (!util::setRegString(HKEY_CURRENT_USER, subKey, valueName, value, view))
        throw SetupError(L"Registry write failed: HKCU\\" + subKey);
}

void install(const std::wstring& language)
{
    std::vector<unsigned char> payload86, payload64;
    if (!loadSelfResource(IDR_PAYLOAD_X86, payload86) || !loadSelfResource(IDR_PAYLOAD_X64, payload64))
        throw SetupError(L"Bundled add-in payload is missing from the installer.");

    std::wstring dir = installDir();
    if (!util::ensureDir(dir)) throw SetupError(L"Could not create " + dir + L": " + util::win32ErrorText(GetLastError()));

    writeAtomic(dllPath(false), payload86);
    writeAtomic(dllPath(true), payload64);

    for (const RegView& v : registryViews())
    {
        const std::wstring dll = dllPath(v.is64);

        // Xóa khóa cũ (kể cả giá trị của bản .NET 1.x như Assembly/CodeBase/RuntimeVersion) trước khi ghi bản native.
        util::deleteRegTree(HKEY_CURRENT_USER, std::wstring(L"Software\\Classes\\CLSID\\") + kClsid, v.flag);
        util::deleteRegTree(HKEY_CURRENT_USER, std::wstring(L"Software\\Classes\\") + kProgId, v.flag);
        util::deleteRegTree(HKEY_CURRENT_USER, addinKeyPath(), v.flag);

        std::wstring inproc = std::wstring(L"Software\\Classes\\CLSID\\") + kClsid + L"\\InprocServer32";
        writeRegString(inproc, L"", dll, v.flag);
        writeRegString(inproc, L"ThreadingModel", L"Both", v.flag);

        std::wstring prog = std::wstring(L"Software\\Classes\\") + kProgId;
        writeRegString(prog, L"", kClsid, v.flag);
        writeRegString(prog + L"\\CLSID", L"", kClsid, v.flag);

        std::wstring addin = addinKeyPath();
        writeRegString(addin, L"FriendlyName", L"Gọt Chữ", v.flag);
        writeRegString(addin, L"Description", L"Chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt theo Quy định chung, Nghị định 30/2020/NĐ-CP và APA 7.", v.flag);
        if (!util::setRegDword(HKEY_CURRENT_USER, addin, L"LoadBehavior", 3, v.flag))
            throw SetupError(L"Registry write failed: HKCU\\" + addin);
        if (!util::setRegDword(HKEY_CURRENT_USER, addin, L"CommandLineSafe", 0, v.flag))
            throw SetupError(L"Registry write failed: HKCU\\" + addin);
    }

    if (!util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"InstalledVersion", version3(), 0))
        throw SetupError(L"Registry write failed: HKCU\\" + std::wstring(kSettingsPath));
    if (!util::setRegString(HKEY_CURRENT_USER, kSettingsPath, L"Language", language == L"en" ? L"en" : L"vi", 0))
        throw SetupError(L"Registry write failed: HKCU\\" + std::wstring(kSettingsPath));
}

void uninstall()
{
    for (const RegView& v : registryViews())
    {
        util::deleteRegTree(HKEY_CURRENT_USER, addinKeyPath(), v.flag);
        util::deleteRegTree(HKEY_CURRENT_USER, std::wstring(L"Software\\Classes\\") + kProgId, v.flag);
        util::deleteRegTree(HKEY_CURRENT_USER, std::wstring(L"Software\\Classes\\CLSID\\") + kClsid, v.flag);
    }
    // Dọn thêm khóa WOW6432Node tường minh nếu từng được ghi bởi tiến trình 64-bit (bản cũ).
    if (isWindows64())
    {
        std::wstring wowClsid = std::wstring(L"Software\\Classes\\WOW6432Node\\CLSID\\") + kClsid;
        util::deleteRegTree(HKEY_CURRENT_USER, wowClsid, KEY_WOW64_64KEY);
    }
    util::deleteRegTree(HKEY_CURRENT_USER, kSettingsPath, 0);

    util::deleteFileForce(dllPath(false));
    util::deleteFileForce(dllPath(true));
    util::deleteFileForce(dllPath(false) + L".tmp");
    util::deleteFileForce(dllPath(true) + L".tmp");
    util::removeDirRecursive(installDir());
}

} // namespace install
