#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <functional>

// HTTPS client dự phòng dùng mbedTLS + CA bundle nhúng sẵn.
// Không phụ thuộc WinHTTP/Schannel của Windows, nên vẫn làm việc được trên Windows 7/8 cũ
// dù hệ điều hành chưa có bản cập nhật TLS 1.2 (KB3140245).
namespace tlsclient {

bool httpsGet(const std::wstring& url, const wchar_t* accept, std::vector<unsigned char>& body, std::wstring& error);
bool httpsDownload(const std::wstring& url, const std::wstring& filePath, const std::function<void(int)>& progress, std::wstring& error);

} // namespace tlsclient
