#pragma once
#include <windows.h>
#include <string>
#include <functional>

namespace updater {

struct UpdateInfo
{
    std::wstring latestVersion;        // phiên bản mới nhất trên GitHub (không có tiền tố v)
    std::wstring tag;
    std::wstring assetName;            // tệp Gotchu-Setup-<latest>.exe
    std::wstring assetUrl;
    std::wstring checksumUrl;
    std::wstring notes;                // nội dung release notes (Markdown)
    bool hasInstallerUpdate = false;   // latest > phiên bản bộ cài đang chạy
};

// Đọc thông tin bản phát hành mới nhất. Trả true nếu đọc được feed (kể cả khi đang dùng bản mới nhất);
// false + error nếu lỗi mạng/định dạng.
bool check(UpdateInfo& info, std::wstring& error);
std::wstring download(const UpdateInfo& info, std::function<void(int)> progress, std::wstring& error);
bool launchReplacement(const std::wstring& newExePath, std::wstring& error);
bool handleApplyUpdateArgs();

} // namespace updater
