#include "com_interfaces.h"
#include "resource.h"
#include "dispatch.h"
#include "word_adapter.h"
#include "dialogs.h"
#include "localization.h"
#include "log.h"
#include "app_error.h"
#include "../common/util.h"
#include "../core/gotchu_core.h"
#include "../version.h"

using namespace gotchu;

#include <olectl.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <vector>
#include <string>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")

namespace {

const GUID kClsidGotchu = { 0x0F317010, 0xC158, 0x4190, { 0xAF, 0x30, 0xF3, 0x20, 0x3B, 0xD8, 0x43, 0x17 } };

HINSTANCE g_hInst = nullptr;
IDispatch* g_app = nullptr;
IDispatch* g_ribbon = nullptr;
bool g_useSelection = false;
bool g_trackChanges = false;
bool g_skipYellow = true;
bool g_skipBookmark = true;
std::vector<std::wstring> g_protectedTerms;
LONG g_objectCount = 0;
LONG g_factoryCount = 0;

const wchar_t* kSettingsPath = L"Software\\BeSuaIT\\Gotchu";

bool readBoolSetting(const wchar_t* name, bool defaultValue)
{
    bool found = false;
    std::wstring value = util::getRegString(HKEY_CURRENT_USER, kSettingsPath, name, 0, &found);
    if (!found) return defaultValue;
    return value == L"1" || value == L"true" || value == L"TRUE";
}

void writeBoolSetting(const wchar_t* name, bool value)
{
    util::setRegString(HKEY_CURRENT_USER, kSettingsPath, name, value ? L"1" : L"0");
}

std::wstring protectedTermsPath()
{
    return util::pathJoin(util::pathJoin(util::getLocalAppData(), L"Gotchu"), L"protected-terms.txt");
}

std::vector<std::wstring> loadProtectedTermsFile()
{
    std::vector<unsigned char> bytes;
    if (!util::readFileBytes(protectedTermsPath(), bytes) || bytes.empty()) return {};
    if (bytes.size() > 512 * 1024) bytes.resize(512 * 1024);
    size_t start = 0;
    if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) start = 3;
    std::string utf8((const char*)bytes.data() + start, bytes.size() - start);
    return parseProtectedTerms(util::utf8ToWide(utf8));
}

bool saveProtectedTermsFile(const std::vector<std::wstring>& terms)
{
    std::string utf8 = "\xEF\xBB\xBF";
    std::wstring text = joinProtectedTerms(terms);
    if (!text.empty()) text += L"\r\n";
    utf8 += util::wideToUtf8(text);
    return util::writeFileBytes(protectedTermsPath(), utf8.data(), utf8.size());
}

wd::SkipOptions currentSkipOptions()
{
    wd::SkipOptions skip;
    skip.yellowHighlight = g_skipYellow;
    skip.bookmark = g_skipBookmark;
    return skip;
}

void loadAppSettings()
{
    g_trackChanges = readBoolSetting(L"TrackChanges", false);
    g_skipYellow = readBoolSetting(L"SkipYellowHighlight", true);
    g_skipBookmark = readBoolSetting(L"SkipBookmark", true);
    g_protectedTerms = loadProtectedTermsFile();
}

const wchar_t* kRulesUrl = L"https://github.com/BeSuaIT/gotchu/blob/main/docs/QUY-TAC.md";
const wchar_t* kGuideUrl = L"https://github.com/BeSuaIT/gotchu/blob/main/docs/CAI-DAT.md";
const wchar_t* kIssuesUrl = L"https://github.com/BeSuaIT/gotchu/issues";

const wchar_t* const kCallbackNames[] = {
    L"OnRibbonLoaded",
    L"GetPressed",
    L"GetImage",
    L"LoadImage",
    L"OnAction",
    L"OnToggle"
};

bool isLargeControl(const std::wstring& id)
{
    static const wchar_t* const ids[] = {
        L"btnHomeQuick", L"btnHomeSelection", L"btnHomeOptions",
        L"btnQuick", L"btnToggleSelection", L"btnToggleTrack", L"btnOptions",
        L"btnGeneral", L"btnAdmin", L"btnApa", L"btnRules", L"btnGuide", L"btnIssues"
    };
    for (const wchar_t* x : ids) if (id == x) return true;
    return false;
}

bool loadResourceBytes(int id, std::vector<unsigned char>& out)
{
    out.clear();
    HRSRC res = FindResourceW(g_hInst, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return false;
    DWORD size = SizeofResource(g_hInst, res);
    HGLOBAL handle = LoadResource(g_hInst, res);
    if (!handle || size == 0) return false;
    const void* ptr = LockResource(handle);
    if (!ptr) return false;
    const unsigned char* bytes = (const unsigned char*)ptr;
    out.assign(bytes, bytes + size);
    return true;
}

std::wstring loadRibbonXml(int lang)
{
    std::vector<unsigned char> bytes;
    if (!loadResourceBytes(lang == 1 ? IDR_RIBBON_EN_XML : IDR_RIBBON_XML, bytes)) return L"";
    size_t start = 0;
    if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) start = 3;
    std::string utf8((const char*)bytes.data() + start, bytes.size() - start);
    return util::utf8ToWide(utf8);
}

bool g_gdiplusStarted = false;
ULONG_PTR g_gdiplusToken = 0;

void ensureGdiplus()
{
    if (g_gdiplusStarted) return;
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&g_gdiplusToken, &input, nullptr) == Gdiplus::Ok)
        g_gdiplusStarted = true;
}

IPictureDisp* pictureFromPngResource(int resId)
{
    ensureGdiplus();
    std::vector<unsigned char> bytes;
    if (!loadResourceBytes(resId, bytes) || bytes.empty()) return nullptr;

    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (!mem) return nullptr;
    void* dst = GlobalLock(mem);
    if (!dst) { GlobalFree(mem); return nullptr; }
    memcpy(dst, bytes.data(), bytes.size());
    GlobalUnlock(mem);

    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(mem, TRUE, &stream)) || !stream)
    {
        GlobalFree(mem);
        return nullptr;
    }

    Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromStream(stream, FALSE);
    HBITMAP hbm = nullptr;
    if (bmp && bmp->GetLastStatus() == Gdiplus::Ok)
        bmp->GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &hbm);
    if (bmp) delete bmp;
    stream->Release();

    if (!hbm) return nullptr;

    PICTDESC pd;
    ZeroMemory(&pd, sizeof(pd));
    pd.cbSizeofstruct = sizeof(pd);
    pd.picType = PICTYPE_BITMAP;
    pd.bmp.hbitmap = hbm;
    pd.bmp.hpal = nullptr;

    IPictureDisp* pic = nullptr;
    HRESULT hr = OleCreatePictureIndirect(&pd, kIidIPictureDisp, TRUE, (void**)&pic);
    if (FAILED(hr))
    {
        DeleteObject(hbm);
        return nullptr;
    }
    return pic;
}

IPictureDisp* pictureForImageName(const std::wstring& name)
{
    if (name.find(L"16") != std::wstring::npos) return pictureFromPngResource(IDR_ICON16);
    return pictureFromPngResource(IDR_ICON32);
}

void showErrorBox(HWND owner, const std::wstring& message)
{
    logx::error(L"UI error", message);
    MessageBoxW(owner, message.c_str(), L"Gọt Chữ", MB_OK | MB_ICONERROR);
}

std::wstring controlId(IDispatch* control)
{
    if (!control) return L"";
    try
    {
        return disp::toString(disp::getProp(control, L"Id"));
    }
    catch (...)
    {
        return L"";
    }
}

void invalidateRibbon()
{
    if (!g_ribbon) return;
    try { disp::call(g_ribbon, L"Invalidate"); }
    catch (const std::exception& ex) { logx::error(L"InvalidateRibbon", util::utf8ToWide(ex.what())); }
}

void updateScopeStatus()
{
    if (!g_app) return;
    try
    {
        const wchar_t* key;
        if (g_useSelection) key = g_trackChanges ? L"status.selection_track" : L"status.selection";
        else key = g_trackChanges ? L"status.document_track" : L"status.document";
        disp::putProp(g_app, L"StatusBar", disp::Var::fromBstr(loc::t(key)));
    }
    catch (...)
    {
        // ignored
    }
}

void toggleSelection()
{
    g_useSelection = !g_useSelection;
    invalidateRibbon();
    updateScopeStatus();
}

void setTrackChanges(bool on)
{
    if (g_trackChanges == on) return;
    g_trackChanges = on;
    writeBoolSetting(L"TrackChanges", on);
    invalidateRibbon();
    updateScopeStatus();
}

void showResult(HWND owner, StandardId resolved, bool autoDetect, const DetectionResult* detection,
                const wd::ApplySummary& summary, bool useSelection)
{
    ResultDialogData data;
    data.resolved = resolved;
    data.autoDetect = autoDetect;
    data.detection = detection;
    data.summary = &summary;
    data.useSelection = useSelection;
    showResultDialog(g_hInst, owner, data);
}

void runQuick()
{
    HWND owner = wd::ownerWindow(g_app);
    try
    {
        if (!g_app) throw AppError(loc::t(L"err.not_connected"));
        bool useSelection = g_useSelection;
        wd::SkipOptions skip = currentSkipOptions();
        wd::WordSnapshot snapshot = wd::readSnapshot(g_app, useSelection, false, skip);
        DetectionResult detection = detect(snapshot.processableText);
        StandardId resolved = detection.standard;
        bool layout = resolved != StandardId::General;
        wd::ApplySummary summary = wd::apply(g_app, useSelection, resolved, true, layout, g_trackChanges, skip, g_protectedTerms);
        showResult(owner, resolved, true, &detection, summary, useSelection);
    }
    catch (const AppError& ex) { showErrorBox(owner, ex.wideMessage); }
    catch (const std::exception& ex) { showErrorBox(owner, util::utf8ToWide(ex.what())); }
    catch (...) { showErrorBox(owner, L"Có lỗi không xác định."); }
}

void runPreset(StandardId standard)
{
    HWND owner = wd::ownerWindow(g_app);
    try
    {
        bool useSelection = g_useSelection;
        bool layout = standard != StandardId::General;
        wd::ApplySummary summary = wd::apply(g_app, useSelection, standard, true, layout, g_trackChanges, currentSkipOptions(), g_protectedTerms);
        showResult(owner, standard, false, nullptr, summary, useSelection);
    }
    catch (const AppError& ex) { showErrorBox(owner, ex.wideMessage); }
    catch (const std::exception& ex) { showErrorBox(owner, util::utf8ToWide(ex.what())); }
    catch (...) { showErrorBox(owner, L"Có lỗi không xác định."); }
}

void showOptions()
{
    HWND owner = wd::ownerWindow(g_app);
    if (!g_app)
    {
        showErrorBox(owner, loc::t(L"err.not_connected"));
        return;
    }
    OptionsDialogData data;
    data.app = g_app;
    data.initialSelection = g_useSelection;
    data.initialTrackChanges = g_trackChanges;
    data.initialSkipYellow = g_skipYellow;
    data.initialSkipBookmark = g_skipBookmark;
    data.initialProtectedText = joinProtectedTerms(g_protectedTerms);
    showOptionsDialog(g_hInst, owner, data);

    // Từ điển bảo vệ và tùy chọn bỏ qua được lưu ngay khi đóng hộp thoại (kể cả Đóng/Hủy),
    // để người dùng không mất các sửa đổi trong từ điển.
    std::vector<std::wstring> newTerms = parseProtectedTerms(data.protectedText);
    if (newTerms != g_protectedTerms)
    {
        g_protectedTerms = newTerms;
        if (!saveProtectedTermsFile(g_protectedTerms))
            logx::error(L"Không ghi được protected-terms.txt", protectedTermsPath());
    }
    if (g_skipYellow != data.skipYellow)
    {
        g_skipYellow = data.skipYellow;
        writeBoolSetting(L"SkipYellowHighlight", g_skipYellow);
    }
    if (g_skipBookmark != data.skipBookmark)
    {
        g_skipBookmark = data.skipBookmark;
        writeBoolSetting(L"SkipBookmark", g_skipBookmark);
    }
    if (!data.applyRequested) return;

    // Đồng bộ nút “Chỉ vùng chọn” và “Theo dõi thay đổi” trên ribbon với lựa chọn trong hộp thoại.
    if (g_useSelection != data.useSelection)
    {
        g_useSelection = data.useSelection;
        invalidateRibbon();
        updateScopeStatus();
    }
    if (g_trackChanges != data.trackChanges)
    {
        g_trackChanges = data.trackChanges;
        writeBoolSetting(L"TrackChanges", g_trackChanges);
        invalidateRibbon();
        updateScopeStatus();
    }
    g_useSelection = data.useSelection;
    HWND applyOwner = wd::ownerWindow(g_app);
    try
    {
        wd::ApplySummary summary = wd::apply(g_app, data.useSelection, data.resolvedStandard, data.applyTextRules, data.applyLayoutRules,
                                             data.trackChanges, currentSkipOptions(), g_protectedTerms);
        showResult(applyOwner, data.resolvedStandard, data.autoDetected, data.hasDetection ? &data.detection : nullptr, summary, data.useSelection);
    }
    catch (const AppError& ex) { showErrorBox(applyOwner, ex.wideMessage); }
    catch (const std::exception& ex) { showErrorBox(applyOwner, util::utf8ToWide(ex.what())); }
    catch (...) { showErrorBox(applyOwner, L"Có lỗi không xác định."); }
}

void openUrl(const wchar_t* url)
{
    HWND owner = wd::ownerWindow(g_app);
    HINSTANCE result = ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32)
    {
        DWORD err = GetLastError();
        showErrorBox(owner, loc::f(L"err.browser_open", { util::win32ErrorText(err) }));
    }
}

void executeAction(const std::wstring& id)
{
    if (id == L"btnQuick" || id == L"btnHomeQuick") runQuick();
    else if (id == L"btnGeneral") runPreset(StandardId::General);
    else if (id == L"btnAdmin") runPreset(StandardId::Admin);
    else if (id == L"btnApa") runPreset(StandardId::Apa);
    else if (id == L"btnOptions" || id == L"btnHomeOptions") showOptions();
    else if (id == L"btnToggleSelection" || id == L"btnHomeSelection") toggleSelection();
    else if (id == L"btnRules") openUrl(kRulesUrl);
    else if (id == L"btnGuide") openUrl(kGuideUrl);
    else if (id == L"btnIssues") openUrl(kIssuesUrl);
    else logx::info(L"OnAction không rõ: " + id);
}

// ======================================================================
// COM object
// ======================================================================

class GotchuAddIn : public IDTExtensibility2, public IRibbonExtensibility
{
public:
    GotchuAddIn() : refCount(1) { InterlockedIncrement(&g_objectCount); }
    ~GotchuAddIn() { InterlockedDecrement(&g_objectCount); }

    // ----- IUnknown -----
    HRESULT __stdcall QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (riid == IID_IUnknown || riid == IID_IDispatch || riid == __uuidof(IDTExtensibility2))
        {
            *ppv = static_cast<IDTExtensibility2*>(this);
            AddRef();
            return S_OK;
        }
        if (riid == __uuidof(IRibbonExtensibility))
        {
            *ppv = static_cast<IRibbonExtensibility*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG __stdcall AddRef() override { return (ULONG)InterlockedIncrement(&refCount); }
    ULONG __stdcall Release() override
    {
        LONG c = InterlockedDecrement(&refCount);
        if (c == 0) delete this;
        return (ULONG)c;
    }

    // ----- IDispatch -----
    HRESULT __stdcall GetTypeInfoCount(UINT* pct) override
    {
        if (!pct) return E_POINTER;
        *pct = 0;
        return S_OK;
    }
    HRESULT __stdcall GetTypeInfo(UINT, LCID, ITypeInfo** pp) override
    {
        if (pp) *pp = nullptr;
        return E_NOTIMPL;
    }
    HRESULT __stdcall GetIDsOfNames(REFIID, LPOLESTR* names, UINT cNames, LCID, DISPID* dispid) override
    {
        if (!names || !dispid) return E_POINTER;
        for (UINT i = 0; i < cNames; i++)
        {
            dispid[i] = DISPID_UNKNOWN;
            for (size_t k = 0; k < _countof(kCallbackNames); k++)
            {
                if (_wcsicmp(names[i], kCallbackNames[k]) == 0)
                {
                    dispid[i] = (DISPID)(k + 1);
                    break;
                }
            }
            if (dispid[i] == DISPID_UNKNOWN) return DISP_E_UNKNOWNNAME;
        }
        return S_OK;
    }
    HRESULT __stdcall Invoke(DISPID dispid, REFIID, LCID, WORD, DISPPARAMS* params, VARIANT* result,
                             EXCEPINFO*, UINT*) override
    {
        if (result) VariantInit(result);
        try
        {
            switch (dispid)
            {
            case 1: // OnRibbonLoaded(IRibbonUI)
                if (params && params->cArgs >= 1)
                {
                    IDispatch* ribbon = disp::asDispatch(params->rgvarg[0]);
                    if (ribbon) ribbon->AddRef();
                    if (g_ribbon) g_ribbon->Release();
                    g_ribbon = ribbon;
                }
                logx::info(L"Ribbon loaded");
                return S_OK;
            case 2: // GetPressed(IRibbonControl) -> bool
            {
                std::wstring id = (params && params->cArgs >= 1) ? controlId(disp::asDispatch(params->rgvarg[0])) : L"";
                bool pressed = false;
                if (id == L"btnToggleSelection" || id == L"btnHomeSelection") pressed = g_useSelection;
                else if (id == L"btnToggleTrack") pressed = g_trackChanges;
                if (result) { result->vt = VT_BOOL; result->boolVal = pressed ? VARIANT_TRUE : VARIANT_FALSE; }
                return S_OK;
            }
            case 3: // GetImage(IRibbonControl) -> IPictureDisp
            {
                std::wstring id = (params && params->cArgs >= 1) ? controlId(disp::asDispatch(params->rgvarg[0])) : L"";
                IPictureDisp* pic = pictureFromPngResource(isLargeControl(id) ? IDR_ICON32 : IDR_ICON16);
                if (result)
                {
                    if (pic) { result->vt = VT_DISPATCH; result->pdispVal = pic; }
                    else result->vt = VT_EMPTY;
                }
                else if (pic) pic->Release();
                return S_OK;
            }
            case 4: // LoadImage(BSTR imageName) -> IPictureDisp
            {
                std::wstring name = (params && params->cArgs >= 1) ? disp::toString(params->rgvarg[0]) : L"";
                IPictureDisp* pic = pictureForImageName(name);
                if (result)
                {
                    if (pic) { result->vt = VT_DISPATCH; result->pdispVal = pic; }
                    else result->vt = VT_EMPTY;
                }
                else if (pic) pic->Release();
                return S_OK;
            }
            case 5: // OnAction(IRibbonControl)
            {
                std::wstring id = (params && params->cArgs >= 1) ? controlId(disp::asDispatch(params->rgvarg[0])) : L"";
                executeAction(id);
                return S_OK;
            }
            case 6: // OnToggle(IRibbonControl, bool pressed)
            {
                if (params && params->cArgs >= 2)
                {
                    IDispatch* control = disp::asDispatch(params->rgvarg[1]);
                    std::wstring id = controlId(control);
                    bool pressed = disp::toBool(params->rgvarg[0]);
                    if (id == L"btnToggleSelection" || id == L"btnHomeSelection")
                    {
                        g_useSelection = pressed;
                        invalidateRibbon();
                        updateScopeStatus();
                    }
                    else if (id == L"btnToggleTrack")
                    {
                        setTrackChanges(pressed);
                    }
                }
                return S_OK;
            }
            default:
                return DISP_E_MEMBERNOTFOUND;
            }
        }
        catch (const std::exception& ex)
        {
            logx::error(L"Invoke", util::utf8ToWide(ex.what()));
            return S_OK;
        }
        catch (...)
        {
            return S_OK;
        }
    }

    // ----- IDTExtensibility2 -----
    HRESULT __stdcall OnConnection(IDispatch* Application, int ConnectMode, IDispatch* AddInInst, SAFEARRAY** custom) override
    {
        (void)AddInInst;
        (void)custom;
        loc::applyFromRegistry();
        loadAppSettings();
        if (Application) Application->AddRef();
        if (g_app) g_app->Release();
        g_app = Application;
        logx::info(L"OnConnection mode=" + std::to_wstring(ConnectMode) + L" lang=" + loc::g_lang);
        return S_OK;
    }
    HRESULT __stdcall OnDisconnection(int RemoveMode, SAFEARRAY** custom) override
    {
        (void)custom;
        logx::info(L"OnDisconnection mode=" + std::to_wstring(RemoveMode));
        if (g_app) { g_app->Release(); g_app = nullptr; }
        if (g_ribbon) { g_ribbon->Release(); g_ribbon = nullptr; }
        return S_OK;
    }
    HRESULT __stdcall OnAddInsUpdate(SAFEARRAY** custom) override { (void)custom; return S_OK; }
    HRESULT __stdcall OnStartupComplete(SAFEARRAY** custom) override
    {
        (void)custom;
        logx::info(L"OnStartupComplete");
        return S_OK;
    }
    HRESULT __stdcall OnBeginShutdown(SAFEARRAY** custom) override { (void)custom; return S_OK; }

    // ----- IRibbonExtensibility -----
    HRESULT __stdcall GetCustomUI(BSTR ribbonID, BSTR* ribbonXml) override
    {
        (void)ribbonID;
        if (!ribbonXml) return E_POINTER;
        *ribbonXml = nullptr;
        try
        {
            loc::applyFromRegistry();
            loadAppSettings();
            std::wstring xml = loadRibbonXml(loc::isEn() ? 1 : 0);
            *ribbonXml = SysAllocStringLen(xml.c_str(), (UINT)xml.size());
            return S_OK;
        }
        catch (const std::exception& ex)
        {
            logx::error(L"GetCustomUI", util::utf8ToWide(ex.what()));
            return S_OK;
        }
    }

private:
    LONG refCount;
};

class GotchuClassFactory : public IClassFactory
{
public:
    GotchuClassFactory() : refCount(1) { InterlockedIncrement(&g_factoryCount); }
    ~GotchuClassFactory() { InterlockedDecrement(&g_factoryCount); }

    HRESULT __stdcall QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (riid == IID_IUnknown || riid == IID_IClassFactory)
        {
            *ppv = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG __stdcall AddRef() override { return (ULONG)InterlockedIncrement(&refCount); }
    ULONG __stdcall Release() override
    {
        LONG c = InterlockedDecrement(&refCount);
        if (c == 0) delete this;
        return (ULONG)c;
    }
    HRESULT __stdcall CreateInstance(IUnknown* outer, REFIID riid, void** ppv) override
    {
        if (outer) return CLASS_E_NOAGGREGATION;
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        GotchuAddIn* obj = new GotchuAddIn();
        HRESULT hr = obj->QueryInterface(riid, ppv);
        obj->Release();
        return hr;
    }
    HRESULT __stdcall LockServer(BOOL lock) override
    {
        if (lock) InterlockedIncrement(&g_objectCount);
        else InterlockedDecrement(&g_objectCount);
        return S_OK;
    }

private:
    LONG refCount;
};

} // namespace

extern "C" BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_hInst = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}

STDAPI DllCanUnloadNow()
{
    return (g_objectCount == 0 && g_factoryCount == 0) ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv)
{
    if (!ppv) return E_POINTER;
    *ppv = nullptr;
    if (!IsEqualCLSID(rclsid, kClsidGotchu)) return CLASS_E_CLASSNOTAVAILABLE;
    GotchuClassFactory* factory = new GotchuClassFactory();
    HRESULT hr = factory->QueryInterface(riid, ppv);
    factory->Release();
    return hr;
}
