#pragma once
#include <windows.h>
#include "../core/gotchu_core.h"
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
    bool applyRequested = false;
    StandardId resolvedStandard = StandardId::General;
    bool autoDetected = false;
    bool hasDetection = false;
    DetectionResult detection;
    bool useSelection = false;
    bool applyTextRules = true;
    bool applyLayoutRules = true;
    bool trackChanges = false;
    bool initialSkipYellow = true;
    bool initialSkipBookmark = true;
    std::wstring initialProtectedText;
    bool skipYellow = true;
    bool skipBookmark = true;
    std::wstring protectedText;
};

void showResultDialog(HINSTANCE hInst, HWND owner, const ResultDialogData& data);
bool showOptionsDialog(HINSTANCE hInst, HWND owner, OptionsDialogData& data);
