#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>
#include <vector>
#include <map>
#include "../core/gotchu_core.h"

using namespace gotchu;

namespace wd {

struct ParagraphSnapshot
{
    std::wstring text;
    int start = 0;
    bool inTable = false;
    bool isCentered = false;
    bool isBold = false;
};

struct WordSnapshot
{
    std::vector<ParagraphSnapshot> paragraphs;
    std::wstring text;
    bool isSelection = false;
};

struct ApplySummary
{
    Counts counts;
    int processedParagraphs = 0;
    int replacements = 0;
    int changedParagraphs = 0;
    bool textApplied = false;
    bool layoutApplied = false;
    bool hasLayoutStandard = false;
    StandardId layoutStandard = StandardId::General;
    std::map<std::wstring, int> layoutCounts;
    std::vector<std::wstring> notes;
    bool undoGrouped = false;
    bool wroteChanges = false;
    bool trackRequested = false;
    bool wordTrackWasOn = false;
    int revisionCount = 0;
};

HWND ownerWindow(IDispatch* app);
std::wstring cleanParagraphText(const std::wstring& raw);
WordSnapshot readSnapshot(IDispatch* app, bool useSelection, bool includeLayoutInfo);
ApplySummary apply(IDispatch* app, bool useSelection, StandardId standard, bool applyText, bool applyLayout, bool trackChanges = false);

} // namespace wd
