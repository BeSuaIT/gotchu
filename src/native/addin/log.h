#pragma once
#include <string>

namespace logx {
void info(const std::wstring& message);
void error(const std::wstring& context, const std::wstring& detail);
} // namespace logx
