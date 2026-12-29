#pragma once
#include <windows.h>
#include "../core/gotchu_core.h"
#include "../core/presets.h"
#include "word_adapter.h"

using namespace gotchu;

struct ResultDialogData
{
    StandardId resolved = StandardId::General;
    bool autoDetect = false;
    const DetectionResult* detection = nullptr;
    const wd::ApplySummary* summary = nullptr;
    bool useSelection = false;
};

struct OptionsDialogData
{
    IDispatch* app = nullptr;
    bool initialSelection = false;
    bool initialTrackChanges = false;
    bool initialSkipYellow = true;
    bool initialSkipBookmark = true;
    int initialStandardChoice = 0; // 0 auto, 1 general, 2 admin, 3 apa
    bool initialFixText = true;
    bool initialApplyLayout = true;
    bool initialFixHeadersFooters = false; // tùy chọn sửa ký tự trong header/footer có sẵn
    bool initialAddPageNumber = false;     // tùy chọn chèn thêm số trang khi đầu/chân trang đã có nội dung
    std::wstring initialLanguage = L"vi";  // ngôn ngữ giao diện hiện tại (vi/en)
    RuleOptions initialRules;        // quy tắc tùy chọn V06–V10 (mặc định tắt)
    std::wstring initialProtectedText;
    CustomLayout initialCustomLayout; // thể thức riêng hiện tại (điền sẵn tab Thể thức riêng)
    bool applyRequested = false;
    StandardId resolvedStandard = StandardId::General;
    bool autoDetected = false;
    bool hasDetection = false;
    DetectionResult detection;
    bool useSelection = false;
    bool applyTextRules = true;
    bool applyLayoutRules = true;
    bool trackChanges = false;
    int standardChoice = 0;
    bool rawApplyLayout = true;
    bool skipYellow = true;
    bool skipBookmark = true;
    bool fixHeadersFooters = false;  // tùy chọn sửa ký tự trong header/footer có sẵn (không đổi bố cục)
    bool addPageNumberWhenHeaderNotEmpty = false; // tùy chọn chèn thêm số trang khi đầu/chân trang đã có nội dung
    std::wstring selectedLanguage = L"vi";        // ngôn ngữ giao diện người dùng chọn (áp dụng sau khi mở lại Word)
    RuleOptions rules;               // quy tắc tùy chọn V06–V10 đang chọn trong hộp thoại
    CustomLayout customLayout;       // thể thức riêng đang chọn trong hộp thoại
    std::wstring protectedText;
    // Thiết lập mặc định & preset (bản làm việc trong hộp thoại)
    PresetStore presetStore;
    bool presetStoreDirty = false;
    bool defaultChanged = false;
};

void showResultDialog(HINSTANCE hInst, HWND owner, const ResultDialogData& data);
bool showOptionsDialog(HINSTANCE hInst, HWND owner, OptionsDialogData& data);
