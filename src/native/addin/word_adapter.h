#pragma once
#include <windows.h>
#include <ole2.h>
#include <string>
#include <vector>
#include <map>
#include "../core/gotchu_core.h"

using namespace gotchu;

namespace wd {

struct SkipOptions
{
    bool yellowHighlight = true;
    bool bookmark = true;
};

struct ParagraphSnapshot
{
    std::wstring text;
    int start = 0;
    int rangeEnd = 0;
    bool inTable = false;
    bool isCentered = false;
    bool isBold = false;
    bool skipped = false;
};

struct WordSnapshot
{
    std::vector<ParagraphSnapshot> paragraphs;
    std::wstring text;            // tất cả đoạn, nối bằng '\n'
    std::wstring processableText; // chỉ đoạn không bị bỏ qua (dùng cho nhận diện chuẩn)
    bool isSelection = false;
    int skippedParagraphs = 0;
};

struct ApplySummary
{
    Counts counts;
    int processedParagraphs = 0;
    int skippedParagraphs = 0;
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
WordSnapshot readSnapshot(IDispatch* app, bool useSelection, bool includeLayoutInfo, const SkipOptions& skip = SkipOptions());
ApplySummary apply(IDispatch* app, bool useSelection, StandardId standard, bool applyText, bool applyLayout,
                   bool trackChanges = false, const SkipOptions& skip = SkipOptions(),
                   const std::vector<std::wstring>& protectedTerms = {},
                   const RuleOptions& rules = RuleOptions());

} // namespace wd
