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
