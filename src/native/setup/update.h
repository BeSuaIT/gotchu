#pragma once
#include <windows.h>
#include <string>
#include <functional>

namespace updater {

struct UpdateInfo
{
    std::wstring latestVersion;
    std::wstring tag;
    std::wstring assetName;
    std::wstring assetUrl;
    std::wstring checksumUrl;
};

// true nếu có bản mới hơn; false + error rỗng nếu đang dùng bản mới nhất; false + error nếu lỗi.
bool check(UpdateInfo& info, std::wstring& error);
std::wstring download(const UpdateInfo& info, std::function<void(int)> progress, std::wstring& error);
bool launchReplacement(const std::wstring& newExePath, std::wstring& error);
bool handleApplyUpdateArgs();

} // namespace updater
