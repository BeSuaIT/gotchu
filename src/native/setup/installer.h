#pragma once
#include <windows.h>
#include <string>
#include <stdexcept>
#include "../common/util.h"

namespace install {

class SetupError : public std::runtime_error
{
public:
    explicit SetupError(const std::wstring& message) : std::runtime_error(util::wideToUtf8(message)) {}
};

struct OfficeInfo
{
    bool found = false;
    bool is64 = false;
    int major = 0;            // 12 = 2007, 14 = 2010, 15 = 2013, 16 = 2016/2019/2021/365
    std::wstring edition;     // "2007", "2010", "2013", "2016", "2019", "2021", "Microsoft 365" hoặc rỗng
};

struct InstalledInfo
{
    bool registered = false;
    std::wstring version;
    std::wstring language;
};

bool isWindows64();
std::wstring version3();
std::wstring installDir();
std::wstring dllPath(bool x64);

bool isWordRunning();
OfficeInfo detectOffice();
InstalledInfo installedInfo();

void install(const std::wstring& language);
void uninstall();

std::wstring currentExePath();

} // namespace install
