#pragma once
#include <string>
#include <vector>

namespace setup_loc {

extern std::wstring g_lang; // "vi" / "en"
bool isEn();
const wchar_t* t(const wchar_t* key);
std::wstring f(const wchar_t* key, const std::vector<std::wstring>& args);

} // namespace setup_loc
