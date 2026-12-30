#include "com_interfaces.h"
#include "resource.h"
#include "dispatch.h"
#include "word_adapter.h"
#include "dialogs.h"
#include "batch.h"
#include "apa_assistant.h"
#include "addin_update.h"
#include "report.h"
#include "about.h"
#include "tools_ui.h"
#include "localization.h"
#include "log.h"
#include "app_error.h"
#include "../common/util.h"
#include "../core/gotchu_core.h"
#include "../core/presets.h"
#include "../core/text_util.h"
#include "../version.h"

using namespace gotchu;

#include <olectl.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <commctrl.h>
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
#pragma comment(lib, "comctl32.lib")

namespace {

const GUID kClsidGotchu = { 0x0F317010, 0xC158, 0x4190, { 0xAF, 0x30, 0xF3, 0x20, 0x3B, 0xD8, 0x43, 0x17 } };

HINSTANCE g_hInst = nullptr;
IDispatch* g_app = nullptr;
IDispatch* g_ribbon = nullptr;
bool g_useSelection = false;
bool g_trackChanges = false;
bool g_fullMode = false;          // hiện đủ công cụ (nhóm nâng cao) — chế độ Cơ bản mặc định
Profile g_currentProfile;      // thiết lập đang dùng cho Gọt nhanh / hiện tại
PresetStore g_presetStore;     // thiết lập mặc định + các preset đã lưu
bool g_appInitialized = false;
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
    skip.yellowHighlight = g_currentProfile.skipYellow;
    skip.bookmark = g_currentProfile.skipBookmark;
    return skip;
}

std::wstring presetsPath()
{
    return util::pathJoin(util::pathJoin(util::getLocalAppData(), L"Gotchu"), L"presets.txt");
}

void addSeedPresets(PresetStore& store)
{
    Preset office;
    office.name = loc::t(L"preset.builtin.office");
    office.profile.standard = StandardChoice::Admin;
    office.profile.useSelection = false;
    office.profile.fixText = true;
    office.profile.applyLayout = true;
    office.profile.skipYellow = true;
    office.profile.skipBookmark = true;
    store.presets.push_back(office);

    Preset apa;
    apa.name = loc::t(L"preset.builtin.apa");
    apa.profile.standard = StandardChoice::Apa;
    apa.profile.useSelection = false;
    apa.profile.fixText = true;
    apa.profile.applyLayout = true;
    apa.profile.skipYellow = true;
    apa.profile.skipBookmark = true;
    store.presets.push_back(apa);
}

bool savePresetStoreFile(const PresetStore& store)
{
    std::wstring text = serializePresetStore(store);
    std::string utf8 = "\xEF\xBB\xBF";
    utf8 += util::wideToUtf8(text);
    return util::writeFileBytes(presetsPath(), utf8.data(), utf8.size());
}

PresetStore loadPresetStore()
{
    std::vector<unsigned char> bytes;
    if (util::readFileBytes(presetsPath(), bytes) && !bytes.empty())
    {
        if (bytes.size() > 256 * 1024) bytes.resize(256 * 1024);
        size_t start = 0;
        if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) start = 3;
        std::string utf8((const char*)bytes.data() + start, bytes.size() - start);
        return parsePresetStore(util::utf8ToWide(utf8));
    }
    // Lần đầu (chưa có presets.txt): mặc định lấy tùy chọn bỏ qua từ registry (nâng cấp từ 2.2.0),
    // kèm 2 preset mẫu.
    PresetStore store;
    store.defaultProfile = factoryProfile();
    store.defaultProfile.skipYellow = readBoolSetting(L"SkipYellowHighlight", true);
    store.defaultProfile.skipBookmark = readBoolSetting(L"SkipBookmark", true);
    addSeedPresets(store);
    savePresetStoreFile(store);
    return store;
}

void loadAppSettings()
{
    g_trackChanges = readBoolSetting(L"TrackChanges", false);
    g_fullMode = readBoolSetting(L"FullTools", false);
    g_protectedTerms = loadProtectedTermsFile();
    g_presetStore = loadPresetStore();
    if (!g_appInitialized)
    {
        g_currentProfile = g_presetStore.defaultProfile;
        g_useSelection = g_currentProfile.useSelection;
        g_appInitialized = true;
    }
    // Registry Skip* luôn phản ánh thiết lập đang dùng (tương thích tài liệu 2.2.0).
    writeBoolSetting(L"SkipYellowHighlight", g_currentProfile.skipYellow);
    writeBoolSetting(L"SkipBookmark", g_currentProfile.skipBookmark);
}

bool profileStandardId(const Profile& profile, StandardId& out)
{
    switch (profile.standard)
    {
    case StandardChoice::General: out = StandardId::General; return true;
    case StandardChoice::Admin: out = StandardId::Admin; return true;
    case StandardChoice::Apa: out = StandardId::Apa; return true;
    case StandardChoice::Custom: out = StandardId::Custom; return true;
    default: return false;
    }
}

const wchar_t* standardToDocumentKey(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return L"admin";
    case StandardId::Apa: return L"apa";
    case StandardId::Custom: return L"custom";
    default: return L"general";
    }
}

bool documentKeyToStandard(const std::wstring& key, StandardId& out)
{
    StandardChoice choice = parseStandardChoice(key);
    switch (choice)
    {
    case StandardChoice::General: out = StandardId::General; return true;
    case StandardChoice::Admin: out = StandardId::Admin; return true;
    case StandardChoice::Apa: out = StandardId::Apa; return true;
    case StandardChoice::Custom: out = StandardId::Custom; return true;
    default: return false;
    }
}

int standardToComboChoice(StandardId standard, int fallback = 0)
{
    switch (standard)
    {
    case StandardId::General: return 1;
    case StandardId::Admin: return 2;
    case StandardId::Apa: return 3;
    case StandardId::Custom: return 4;
    default: return fallback;
    }
}

const wchar_t* const kCallbackNames[] = {
    L"OnRibbonLoaded",
    L"GetPressed",
    L"GetImage",
    L"LoadImage",
    L"OnAction",
    L"OnToggle",
    L"GetPresetMenu",
    L"GetToolsMenu",
    L"GetInfoMenu",
    L"GetVisible"
};

bool isLargeControl(const std::wstring& id)
{
    static const wchar_t* const ids[] = {
        L"btnQuick", L"btnToggleSelection", L"btnToggleTrack", L"btnOptions", L"btnBatch", L"mnuPresets",
        L"btnGeneral", L"btnAdmin", L"btnApa", L"btnApaAssistant", L"btnRules", L"btnGuide", L"btnIssues", L"btnUpdate", L"mnuInfo"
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
    g_currentProfile.useSelection = g_useSelection;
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

void applyRuntimeProfile(const Profile& profile)
{
    g_currentProfile = profile;
    g_useSelection = profile.useSelection;
    writeBoolSetting(L"SkipYellowHighlight", profile.skipYellow);
    writeBoolSetting(L"SkipBookmark", profile.skipBookmark);
    invalidateRibbon();
    updateScopeStatus();
}

// Chạy Gọt theo một Profile (thiết lập mặc định / preset / thiết lập hiện tại của Gọt nhanh).
// updateRuntime = true: đặt profile làm thiết lập hiện tại (đồng bộ nút Chỉ vùng chọn, registry).
void runProfile(const Profile& profile, bool updateRuntime)
{
    HWND owner = wd::ownerWindow(g_app);
    try
    {
        if (!g_app) throw AppError(loc::t(L"err.not_connected"));
        if (updateRuntime) applyRuntimeProfile(profile);
        const Profile& p = updateRuntime ? g_currentProfile : profile;
        bool useSelection = p.useSelection;
        wd::SkipOptions skip;
        skip.yellowHighlight = p.skipYellow;
        skip.bookmark = p.skipBookmark;

        StandardId resolved = StandardId::General;
        bool autoDetect = false;
        DetectionResult detection;
        if (!profileStandardId(p, resolved))
        {
            // Ưu tiên chuẩn đã ghi nhớ trong tài liệu (document variable) để không nhận diện lệch.
            StandardId saved = StandardId::General;
            if (!documentKeyToStandard(wd::readDocumentStandard(g_app), saved))
            {
                wd::WordSnapshot snapshot = wd::readSnapshot(g_app, useSelection, false, skip, p.fixHeadersFooters);
                detection = detect(snapshot.processableText);
                resolved = detection.standard;
                autoDetect = true;
            }
            else
            {
                resolved = saved;
            }
        }
        bool layout = p.applyLayout && standardHasLayout(resolved);
        if (!p.fixText && !layout) throw AppError(loc::t(L"err.no_action"));
        wd::ApplySummary summary = wd::apply(g_app, useSelection, resolved, p.fixText, layout, g_trackChanges, skip, g_protectedTerms,
                                             p.rules, p.fixHeadersFooters, p.custom, p.addPageNumberWhenHeaderNotEmpty);
        wd::writeDocumentStandard(g_app, standardToDocumentKey(resolved));
        showResult(owner, resolved, autoDetect, autoDetect ? &detection : nullptr, summary, useSelection);
    }
    catch (const AppError& ex) { showErrorBox(owner, ex.wideMessage); }
    catch (const std::exception& ex) { showErrorBox(owner, util::utf8ToWide(ex.what())); }
    catch (...) { showErrorBox(owner, L"Có lỗi không xác định."); }
}

void runQuick()
{
    // Gọt nhanh dùng thiết lập hiện tại (khởi tạo từ mặc định đã lưu; đổi khi chọn preset/Áp dụng).
    runProfile(g_currentProfile, false);
}

void runPreset(StandardId standard)
{
    HWND owner = wd::ownerWindow(g_app);
    try
    {
        bool useSelection = g_useSelection;
        bool layout = standardHasLayout(standard);
        wd::ApplySummary summary = wd::apply(g_app, useSelection, standard, true, layout, g_trackChanges, currentSkipOptions(), g_protectedTerms,
                                             g_currentProfile.rules, g_currentProfile.fixHeadersFooters, g_currentProfile.custom,
                                             g_currentProfile.addPageNumberWhenHeaderNotEmpty);
        wd::writeDocumentStandard(g_app, standardToDocumentKey(standard));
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
    data.initialStandardChoice = (int)g_currentProfile.standard;
    if (g_currentProfile.standard == StandardChoice::Auto)
    {
        StandardId saved = StandardId::General;
        if (documentKeyToStandard(wd::readDocumentStandard(g_app), saved))
            data.initialStandardChoice = standardToComboChoice(saved, 0);
    }
    data.initialFixText = g_currentProfile.fixText;
    data.initialApplyLayout = g_currentProfile.applyLayout;
    data.initialFixHeadersFooters = g_currentProfile.fixHeadersFooters;
    data.initialAddPageNumber = g_currentProfile.addPageNumberWhenHeaderNotEmpty;
    data.initialRules = g_currentProfile.rules;
    data.initialSelection = g_useSelection;
    data.initialTrackChanges = g_trackChanges;
    data.initialSkipYellow = g_currentProfile.skipYellow;
    data.initialSkipBookmark = g_currentProfile.skipBookmark;
    data.initialProtectedText = joinProtectedTerms(g_protectedTerms);
    data.initialCustomLayout = g_currentProfile.custom;
    data.presetStore = g_presetStore;
    showOptionsDialog(g_hInst, owner, data);

    // Từ điển bảo vệ được lưu ngay khi đóng hộp thoại (kể cả Đóng/Hủy).
    std::vector<std::wstring> newTerms = parseProtectedTerms(data.protectedText);
    if (newTerms != g_protectedTerms)
    {
        g_protectedTerms = newTerms;
        if (!saveProtectedTermsFile(g_protectedTerms))
            logx::error(L"Không ghi được protected-terms.txt", protectedTermsPath());
    }

    // Preset / thiết lập mặc định: lưu nếu có thay đổi trong hộp thoại.
    if (data.presetStoreDirty)
    {
        g_presetStore = data.presetStore;
        if (!savePresetStoreFile(g_presetStore))
            logx::error(L"Không ghi được presets.txt", presetsPath());
    }
    if (data.defaultChanged)
    {
        Profile def = g_presetStore.defaultProfile;
        g_currentProfile = def;
        g_useSelection = def.useSelection;
        writeBoolSetting(L"SkipYellowHighlight", def.skipYellow);
        writeBoolSetting(L"SkipBookmark", def.skipBookmark);
        invalidateRibbon();
        updateScopeStatus();
    }

    if (!data.applyRequested)
    {
        // Giữ hành vi 2.2.0: đổi tùy chọn bỏ qua rồi Đóng vẫn ghi nhớ cho phiên hiện tại / registry.
        bool skipChanged = false;
        if (g_currentProfile.skipYellow != data.skipYellow)
        {
            g_currentProfile.skipYellow = data.skipYellow;
            writeBoolSetting(L"SkipYellowHighlight", data.skipYellow);
            skipChanged = true;
        }
        if (g_currentProfile.skipBookmark != data.skipBookmark)
        {
            g_currentProfile.skipBookmark = data.skipBookmark;
            writeBoolSetting(L"SkipBookmark", data.skipBookmark);
            skipChanged = true;
        }
        (void)skipChanged;
        return;
    }

    // Áp dụng: thiết lập hiện tại = các lựa chọn trong hộp thoại (không tự đổi "mặc định" đã lưu).
    Profile applied;
    applied.standard = (StandardChoice)data.standardChoice;
    applied.useSelection = data.useSelection;
    applied.fixText = data.applyTextRules;
    applied.applyLayout = data.applyLayoutRules;
    applied.skipYellow = data.skipYellow;
    applied.skipBookmark = data.skipBookmark;
    applied.fixHeadersFooters = data.fixHeadersFooters;
    applied.addPageNumberWhenHeaderNotEmpty = data.addPageNumberWhenHeaderNotEmpty;
    applied.rules = data.rules;
    applied.custom = data.customLayout;
    applyRuntimeProfile(applied);
    if (g_trackChanges != data.trackChanges)
    {
        g_trackChanges = data.trackChanges;
        writeBoolSetting(L"TrackChanges", g_trackChanges);
        invalidateRibbon();
        updateScopeStatus();
    }
    HWND applyOwner = wd::ownerWindow(g_app);
    try
    {
        wd::ApplySummary summary = wd::apply(g_app, data.useSelection, data.resolvedStandard, data.applyTextRules, data.applyLayoutRules,
                                             data.trackChanges, currentSkipOptions(), g_protectedTerms, data.rules, data.fixHeadersFooters,
                                             data.customLayout, data.addPageNumberWhenHeaderNotEmpty);
        wd::writeDocumentStandard(g_app, standardToDocumentKey(data.resolvedStandard));
        showResult(applyOwner, data.resolvedStandard, data.autoDetected, data.hasDetection ? &data.detection : nullptr, summary, data.useSelection);
    }
    catch (const AppError& ex) { showErrorBox(applyOwner, ex.wideMessage); }
    catch (const std::exception& ex) { showErrorBox(applyOwner, util::utf8ToWide(ex.what())); }
    catch (...) { showErrorBox(applyOwner, L"Có lỗi không xác định."); }
}

void showBatch()
{
    HWND owner = wd::ownerWindow(g_app);
    if (!g_app)
    {
        showErrorBox(owner, loc::t(L"err.not_connected"));
        return;
    }
    showBatchDialog(g_hInst, owner, g_app, g_protectedTerms, g_currentProfile);
}

void showApaAssistant()
{
    HWND owner = wd::ownerWindow(g_app);
    if (!g_app)
    {
        showErrorBox(owner, loc::t(L"err.not_connected"));
        return;
    }
    showApaAssistantDialog(g_hInst, owner, g_app);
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

// Mở tài liệu PDF nhúng sẵn trong DLL (không cần mạng, người dùng không sửa như văn bản Word).
// Ghi ra %LOCALAPPDATA%\Gotchu\docs\<tên>.pdf (chỉ ghi lại khi nội dung thay đổi) rồi mở bằng trình xem PDF mặc định.
void openEmbeddedPdf(int resourceId, const wchar_t* fileName)
{
    HWND owner = wd::ownerWindow(g_app);
    std::vector<unsigned char> bytes;
    if (!loadResourceBytes(resourceId, bytes) || bytes.empty())
    {
        showErrorBox(owner, loc::f(L"docs.open_failed", { loc::t(L"err.pdf_resource_missing") }));
        return;
    }
    std::wstring baseDir = util::pathJoin(util::getLocalAppData(), L"Gotchu");
    std::wstring docsDir = util::pathJoin(baseDir, L"docs");
    if (!util::ensureDir(docsDir))
    {
        showErrorBox(owner, loc::f(L"docs.write_failed", { util::win32ErrorText(GetLastError()) }));
        return;
    }
    std::wstring path = util::pathJoin(docsDir, fileName);
    std::vector<unsigned char> existing;
    bool same = util::readFileBytes(path, existing) && existing == bytes;
    if (!same && !util::writeFileBytes(path, bytes.data(), bytes.size()))
    {
        showErrorBox(owner, loc::f(L"docs.write_failed", { util::win32ErrorText(GetLastError()) + L"\r\n" + path }));
        return;
    }
    HINSTANCE result = ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)result <= 32)
    {
        showErrorBox(owner, loc::f(L"docs.open_failed", { util::win32ErrorText(GetLastError()) + L"\r\n" + path }));
    }
}

void showUpdateDialogFromRibbon()
{
    HWND owner = wd::ownerWindow(g_app);
    addin_update::showUpdateDialog(g_hInst, owner);
}

void openRulesDoc()
{
    if (loc::isEn()) openEmbeddedPdf(IDR_PDF_RULES_EN, L"quy-tac-en.pdf");
    else openEmbeddedPdf(IDR_PDF_RULES, L"quy-tac.pdf");
}

void openGuideDoc()
{
    if (loc::isEn()) openEmbeddedPdf(IDR_PDF_GUIDE_EN, L"huong-dan-su-dung-en.pdf");
    else openEmbeddedPdf(IDR_PDF_GUIDE, L"huong-dan-su-dung.pdf");
}

void switchLanguage(const std::wstring& lang)
{
    HWND owner = wd::ownerWindow(g_app);
    std::wstring current = loc::isEn() ? L"en" : L"vi";
    if (lang == current) return;
    util::setRegString(HKEY_CURRENT_USER, L"Software\\BeSuaIT\\Gotchu", L"Language", lang);
    std::wstring name = lang == L"en" ? L"English" : L"Tiếng Việt";
    std::wstring msg = loc::f(L"lang.switched", { name });
    MessageBoxW(owner, msg.c_str(), loc::t(L"lang.switched_title"), MB_OK | MB_ICONINFORMATION);
}

void showAboutFromRibbon()
{
    HWND owner = wd::ownerWindow(g_app);
    showAboutDialog(g_hInst, owner, g_app);
}

void showReportFromRibbon()
{
    HWND owner = wd::ownerWindow(g_app);
    showReportDialog(g_hInst, owner, g_app);
}

std::wstring xmlEscape(const std::wstring& s)
{
    std::wstring out;
    out.reserve(s.size() + 8);
    for (wchar_t c : s)
    {
        switch (c)
        {
        case L'&': out += L"&amp;"; break;
        case L'<': out += L"&lt;"; break;
        case L'>': out += L"&gt;"; break;
        case L'"': out += L"&quot;"; break;
        case L'\'': out += L"&apos;"; break;
        default:
            if (c >= 0x20) out.push_back(c);
            break;
        }
    }
    return out;
}

// Nhãn trong menu động: '&' là ký tự gạch chân (accelerator) của Office nên phải nhân đôi để hiện đúng '&'.
std::wstring menuLabelEscape(const std::wstring& label)
{
    std::wstring doubled;
    doubled.reserve(label.size() + 4);
    for (wchar_t c : label)
    {
        if (c == L'&') doubled += L"&&";
        else doubled.push_back(c);
    }
    return xmlEscape(doubled);
}

std::wstring buildPresetMenuXml()
{
    std::wstring xml = L"<menu xmlns=\"http://schemas.microsoft.com/office/2006/01/customui\">";
    xml += L"<button id=\"preset_default\" label=\"" + menuLabelEscape(loc::t(L"menu.preset.default")) + L"\" onAction=\"OnAction\"/>";
    if (!g_presetStore.presets.empty())
    {
        xml += L"<menuSeparator id=\"preset_sep1\"/>";
        for (size_t i = 0; i < g_presetStore.presets.size(); i++)
        {
            xml += L"<button id=\"preset_" + std::to_wstring(i) + L"\" label=\"" +
                   menuLabelEscape(g_presetStore.presets[i].name) + L"\" onAction=\"OnAction\"/>";
        }
    }
    xml += L"<menuSeparator id=\"preset_sep2\"/>";
    xml += L"<button id=\"preset_manage\" label=\"" + menuLabelEscape(loc::t(L"menu.preset.manage")) + L"\" onAction=\"OnAction\"/>";
    xml += L"</menu>";
    return xml;
}

std::wstring buildToolsMenuXml()
{
    std::wstring xml = L"<menu xmlns=\"http://schemas.microsoft.com/office/2006/01/customui\">";
    auto addItem = [&xml](const wchar_t* controlId, const wchar_t* key) {
        xml += L"<button id=\"";
        xml += controlId;
        xml += L"\" label=\"";
        xml += xmlEscape(loc::t(key));
        xml += L"\" onAction=\"OnAction\"/>";
    };
    addItem(L"tool_center_tables", L"menu.tools.center_tables");
    addItem(L"tool_center_images", L"menu.tools.center_images");
    addItem(L"tool_repeat_header", L"menu.tools.repeat_header");
    xml += L"<menuSeparator id=\"tools_sep1\"/>";
    addItem(L"tool_align_cells_center", L"menu.tools.align_cells_center");
    addItem(L"tool_align_cells_top", L"menu.tools.align_cells_top");
    addItem(L"tool_keep_with_next", L"menu.tools.keep_with_next");
    xml += L"<menuSeparator id=\"tools_sep2\"/>";
    addItem(L"tool_highlight_placeholders", L"menu.tools.highlight_placeholders");
    xml += L"</menu>";
    return xml;
}

std::wstring buildInfoMenuXml()
{
    std::wstring xml = L"<menu xmlns=\"http://schemas.microsoft.com/office/2006/01/customui\">";
    auto addItem = [&xml](const wchar_t* controlId, const std::wstring& label) {
        xml += L"<button id=\"";
        xml += controlId;
        xml += L"\" label=\"";
        xml += menuLabelEscape(label);
        xml += L"\" onAction=\"OnAction\"/>";
    };
    addItem(L"info_rules", loc::t(L"menu.info.rules"));
    addItem(L"info_guide", loc::t(L"menu.info.guide"));
    xml += L"<menuSeparator id=\"info_sep1\"/>";
    bool en = loc::isEn();
    addItem(L"info_lang_vi", std::wstring(en ? L"" : L"✓ ") + loc::t(L"menu.info.lang_vi"));
    addItem(L"info_lang_en", std::wstring(en ? L"✓ " : L"") + loc::t(L"menu.info.lang_en"));
    xml += L"<menuSeparator id=\"info_sep2\"/>";
    addItem(L"info_update", loc::t(L"menu.info.update"));
    addItem(L"info_issue", loc::t(L"menu.info.issue"));
    xml += L"<menuSeparator id=\"info_sep3\"/>";
    addItem(L"info_about", loc::t(L"menu.info.about"));
    xml += L"</menu>";
    return xml;
}

template <typename Fn>
void runToolAction(Fn&& fn)
{
    HWND owner = wd::ownerWindow(g_app);
    if (!g_app) { showErrorBox(owner, loc::t(L"err.not_connected")); return; }
    fn(owner, g_app);
}

void setViewProperty(const wchar_t* name, bool on)
{
    if (!g_app) return;
    try
    {
        disp::Var aw = disp::getProp(g_app, L"ActiveWindow");
        IDispatch* awp = disp::asDispatch(aw.v);
        if (!awp) return;
        disp::Var view = disp::getProp(awp, L"View");
        IDispatch* vp = disp::asDispatch(view.v);
        if (!vp) return;
        disp::putProp(vp, name, disp::Var::fromBool(on));
    }
    catch (...) {}
}

bool getViewProperty(const wchar_t* name, bool fallback = false)
{
    if (!g_app) return fallback;
    try
    {
        disp::Var aw = disp::getProp(g_app, L"ActiveWindow");
        IDispatch* awp = disp::asDispatch(aw.v);
        if (!awp) return fallback;
        disp::Var view = disp::getProp(awp, L"View");
        IDispatch* vp = disp::asDispatch(view.v);
        if (!vp) return fallback;
        return disp::toBool(disp::getProp(vp, name));
    }
    catch (...) { return fallback; }
}

void showMoneyTools()
{
    HWND owner = wd::ownerWindow(g_app);
    if (!g_app) { showErrorBox(owner, loc::t(L"err.not_connected")); return; }
    showMoneyReaderDialog(g_hInst, owner, g_app);
}

void executeAction(const std::wstring& id)
{
    if (id == L"btnQuick") runQuick();
    else if (id == L"btnGeneral") runPreset(StandardId::General);
    else if (id == L"btnAdmin") runPreset(StandardId::Admin);
    else if (id == L"btnApa") runPreset(StandardId::Apa);
    else if (id == L"btnOptions") showOptions();
    else if (id == L"btnBatch") showBatch();
    else if (id == L"btnApaAssistant") showApaAssistant();
    else if (id == L"btnToggleSelection") toggleSelection();
    else if (id == L"btnRules" || id == L"info_rules") openRulesDoc();
    else if (id == L"btnGuide" || id == L"info_guide") openGuideDoc();
    else if (id == L"btnIssues" || id == L"info_issue") showReportFromRibbon();
    else if (id == L"btnUpdate" || id == L"info_update") showUpdateDialogFromRibbon();
    else if (id == L"info_lang_vi") switchLanguage(L"vi");
    else if (id == L"info_lang_en") switchLanguage(L"en");
    else if (id == L"info_about") showAboutFromRibbon();
    else if (id == L"btnMoneyReader") showMoneyTools();
    else if (id == L"btnInsertQr")
    {
        HWND owner = wd::ownerWindow(g_app);
        if (!g_app) showErrorBox(owner, loc::t(L"err.not_connected"));
        else showQrCodeDialog(g_hInst, owner, g_app);
    }
    else if (id == L"tool_center_tables" || id == L"tool_center_images" || id == L"tool_repeat_header" ||
             id == L"tool_align_cells_center" || id == L"tool_align_cells_top" || id == L"tool_keep_with_next" ||
             id == L"tool_highlight_placeholders")
    {
        HWND owner = wd::ownerWindow(g_app);
        if (!g_app)
        {
            showErrorBox(owner, loc::t(L"err.not_connected"));
        }
        else if (id == L"tool_center_tables") toolCenterTables(owner, g_app);
        else if (id == L"tool_center_images") toolCenterImages(owner, g_app);
        else if (id == L"tool_repeat_header") toolRepeatHeaderRows(owner, g_app);
        else if (id == L"tool_align_cells_center") toolAlignTableCells(owner, g_app, true);
        else if (id == L"tool_align_cells_top") toolAlignTableCells(owner, g_app, false);
        else if (id == L"tool_keep_with_next") toolKeepWithNext(owner, g_app);
        else if (id == L"tool_highlight_placeholders") toolHighlightPlaceholders(owner, g_app);
    }
    else if (id == L"btnCheckFormat") runToolAction([&](HWND o, IDispatch* a) { toolCheckFormatting(o, a); });
    else if (id == L"btnClearCheckComments") runToolAction([&](HWND o, IDispatch* a) { toolClearCheckComments(o, a); });
    else if (id == L"btnPageSetup") runToolAction([&](HWND o, IDispatch* a) { toolPageSetup(o, a); });
    else if (id == L"btnPageNumbers") runToolAction([&](HWND o, IDispatch* a) { toolPageNumbers(o, a); });
    else if (id == L"btnPageLandscape") runToolAction([&](HWND o, IDispatch* a) { toolOrientationPage(o, a, true); });
    else if (id == L"btnPagePortrait") runToolAction([&](HWND o, IDispatch* a) { toolOrientationPage(o, a, false); });
    else if (id == L"btnRemoveBlankPage") runToolAction([&](HWND o, IDispatch* a) { toolRemoveTrailingPage(o, a); });
    else if (id == L"divider_all") runToolAction([&](HWND o, IDispatch* a) { toolDivider(o, a, 0); });
    else if (id == L"divider_motto") runToolAction([&](HWND o, IDispatch* a) { toolDivider(o, a, 1); });
    else if (id == L"divider_organ") runToolAction([&](HWND o, IDispatch* a) { toolDivider(o, a, 2); });
    else if (id == L"divider_subject") runToolAction([&](HWND o, IDispatch* a) { toolDivider(o, a, 3); });
    else if (id == L"divider_appendix") runToolAction([&](HWND o, IDispatch* a) { toolDivider(o, a, 4); });
    else if (id == L"tool_clean_breaks") runToolAction([&](HWND o, IDispatch* a) { toolCleanBreaks(o, a); });
    else if (id == L"layout_quoc_hieu") runToolAction([&](HWND o, IDispatch* a) { toolConvertLayout(o, a, 0); });
    else if (id == L"layout_noi_nhan") runToolAction([&](HWND o, IDispatch* a) { toolConvertLayout(o, a, 1); });
    else if (id == L"layout_ca_hai") runToolAction([&](HWND o, IDispatch* a) { toolConvertLayout(o, a, 2); });
    else if (id == L"fontsize_13") runToolAction([&](HWND o, IDispatch* a) { toolFontSize(o, a, 13); });
    else if (id == L"fontsize_14") runToolAction([&](HWND o, IDispatch* a) { toolFontSize(o, a, 14); });
    else if (id == L"fontsize_15") runToolAction([&](HWND o, IDispatch* a) { toolFontSize(o, a, 15); });
    else if (id == L"tone_new") runToolAction([&](HWND o, IDispatch* a) { toolTone(o, a, true); });
    else if (id == L"tone_old") runToolAction([&](HWND o, IDispatch* a) { toolTone(o, a, false); });
    else if (id == L"iy_i") runToolAction([&](HWND o, IDispatch* a) { toolIy(o, a, true); });
    else if (id == L"iy_y") runToolAction([&](HWND o, IDispatch* a) { toolIy(o, a, false); });
    else if (id == L"tool_decimal_comma") runToolAction([&](HWND o, IDispatch* a) { toolDecimalComma(o, a); });
    else if (id == L"spacing_condense") runToolAction([&](HWND o, IDispatch* a) { toolSpacing(o, a, -1); });
    else if (id == L"spacing_normal") runToolAction([&](HWND o, IDispatch* a) { toolSpacing(o, a, 0); });
    else if (id == L"spacing_expand") runToolAction([&](HWND o, IDispatch* a) { toolSpacing(o, a, 1); });
    else if (id == L"tool_fit_orphan") runToolAction([&](HWND o, IDispatch* a) { toolFitOrphan(o, a); });
    else if (id == L"spacing_options")
    {
        HWND owner = wd::ownerWindow(g_app);
        showSpacingOptionsDialog(g_hInst, owner);
    }
    else if (id == L"tool_unicode") runToolAction([&](HWND o, IDispatch* a) { toolUnicode(o, a); });
    else if (id == L"tool_clean_excel") runToolAction([&](HWND o, IDispatch* a) { toolCleanExcel(o, a); });
    else if (id == L"preset_manage") showOptions();
    else if (id == L"preset_default")
    {
        Profile profile = g_presetStore.defaultProfile;
        runProfile(profile, true);
    }
    else if (id.compare(0, 7, L"preset_") == 0)
    {
        int index = -1;
        bool valid = id.size() > 7;
        for (size_t i = 7; valid && i < id.size(); i++)
        {
            if (id[i] < L'0' || id[i] > L'9') { valid = false; break; }
            if (index < 0) index = 0;
            index = index * 10 + (int)(id[i] - L'0');
            if (index > 1000) valid = false;
        }
        if (valid && index >= 0 && (size_t)index < g_presetStore.presets.size())
        {
            Profile profile = g_presetStore.presets[(size_t)index].profile;
            runProfile(profile, true);
        }
        else
        {
            logx::info(L"Preset không tồn tại: " + id);
        }
    }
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
                else if (id == L"chkFullTools") pressed = g_fullMode;
                else if (id == L"chkBoundaries") pressed = getViewProperty(L"ShowTextBoundaries");
                else if (id == L"chkCropMarks") pressed = getViewProperty(L"ShowCropMarks");
                else if (id == L"chkAllMarks") pressed = getViewProperty(L"ShowAll");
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
                        g_currentProfile.useSelection = pressed;
                        invalidateRibbon();
                        updateScopeStatus();
                    }
                    else if (id == L"btnToggleTrack")
                    {
                        setTrackChanges(pressed);
                    }
                    else if (id == L"chkFullTools")
                    {
                        g_fullMode = pressed;
                        writeBoolSetting(L"FullTools", g_fullMode);
                        invalidateRibbon();
                    }
                    else if (id == L"chkBoundaries") setViewProperty(L"ShowTextBoundaries", pressed);
                    else if (id == L"chkCropMarks") setViewProperty(L"ShowCropMarks", pressed);
                    else if (id == L"chkAllMarks") setViewProperty(L"ShowAll", pressed);
                }
                return S_OK;
            }
            case 7: // GetPresetMenu(IRibbonControl) -> BSTR (XML menu)
            {
                std::wstring xml = buildPresetMenuXml();
                if (result)
                {
                    result->vt = VT_BSTR;
                    result->bstrVal = SysAllocStringLen(xml.c_str(), (UINT)xml.size());
                }
                return S_OK;
            }
            case 8: // GetToolsMenu(IRibbonControl) -> BSTR (XML menu)
            {
                std::wstring xml = buildToolsMenuXml();
                if (result)
                {
                    result->vt = VT_BSTR;
                    result->bstrVal = SysAllocStringLen(xml.c_str(), (UINT)xml.size());
                }
                return S_OK;
            }
            case 9: // GetInfoMenu(IRibbonControl) -> BSTR (XML menu)
            {
                std::wstring xml = buildInfoMenuXml();
                if (result)
                {
                    result->vt = VT_BSTR;
                    result->bstrVal = SysAllocStringLen(xml.c_str(), (UINT)xml.size());
                }
                return S_OK;
            }
            case 10: // GetVisible(IRibbonControl) -> bool (nhóm nâng cao chỉ hiện ở chế độ Đầy đủ)
            {
                std::wstring id = (params && params->cArgs >= 1) ? controlId(disp::asDispatch(params->rgvarg[0])) : L"";
                bool visible = true;
                if (id == L"grpTables" || id == L"grpText" || id == L"grpSpacing" || id == L"grpView" || id == L"btnInsertQr")
                    visible = g_fullMode;
                if (result) { result->vt = VT_BOOL; result->boolVal = visible ? VARIANT_TRUE : VARIANT_FALSE; }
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
        INITCOMMONCONTROLSEX icc;
        icc.dwSize = sizeof(icc);
        icc.dwICC = ICC_TAB_CLASSES | ICC_STANDARD_CLASSES;
        InitCommonControlsEx(&icc);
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
        g_appInitialized = false;
        return S_OK;
    }
    HRESULT __stdcall OnAddInsUpdate(SAFEARRAY** custom) override { (void)custom; return S_OK; }
    HRESULT __stdcall OnStartupComplete(SAFEARRAY** custom) override
    {
        (void)custom;
        logx::info(L"OnStartupComplete");
        addin_update::startAutoCheck();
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
