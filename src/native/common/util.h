#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>

namespace util {

std::wstring utf8ToWide(const std::string& s);
std::string wideToUtf8(const std::wstring& s);

std::wstring getEnv(const wchar_t* name);
std::wstring getLocalAppData();
std::wstring getTempDir();
std::wstring modulePath(HMODULE module = nullptr);
std::wstring moduleDir(HMODULE module = nullptr);
std::wstring pathJoin(const std::wstring& a, const std::wstring& b);
std::wstring fileName(const std::wstring& path);
std::wstring fileExt(const std::wstring& path);
std::wstring parentDir(const std::wstring& path);

bool fileExists(const std::wstring& path);
bool dirExists(const std::wstring& path);
bool ensureDir(const std::wstring& path);
bool readFileBytes(const std::wstring& path, std::vector<unsigned char>& data);
bool writeFileBytes(const std::wstring& path, const void* data, size_t size);
bool deleteFileForce(const std::wstring& path);
bool removeDirRecursive(const std::wstring& path);

std::wstring getRegString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, REGSAM extraFlags = 0, bool* found = nullptr);
bool setRegString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, const std::wstring& value, REGSAM extraFlags = 0);
bool setRegDword(HKEY root, const std::wstring& subKey, const wchar_t* valueName, DWORD value, REGSAM extraFlags = 0);
bool deleteRegTree(HKEY root, const std::wstring& subKey, REGSAM extraFlags = 0);
bool regKeyExists(HKEY root, const std::wstring& subKey, REGSAM extraFlags = 0);

std::wstring win32ErrorText(DWORD error);
std::wstring hresultText(HRESULT hr);
std::wstring timestampNow();

int compareVersions(const std::wstring& a, const std::wstring& b); // <0, 0, >0

// Tóm tắt ghi chú phát hành (Markdown của GitHub Releases) thành vài gạch đầu dòng ngắn gọn.
// Trả về các dòng "• ..." cách nhau bằng "\r\n"; rỗng nếu không có nội dung.
std::wstring summarizeReleaseNotes(const std::wstring& markdown, size_t maxBullets = 8, size_t maxChars = 900);
// SHA-256 (hex chữ thường) cho dữ liệu/tệp — dùng xác minh bộ cài tải về khi add-in tự cập nhật.
bool sha256Bytes(const void* data, size_t size, std::string& hexLower);
bool sha256File(const std::wstring& path, std::string& hexLower);

// Mã hóa UTF-16 -> UTF-8 cho ghi file log.
bool appendLogLine(const std::wstring& path, const std::wstring& line);

} // namespace util
