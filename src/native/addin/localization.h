#pragma once
#include <string>
#include <vector>
#include "../core/gotchu_core.h"

using namespace gotchu;

namespace loc {

extern std::wstring g_lang;
bool isEn();
void applyFromRegistry();
const wchar_t* t(const wchar_t* key);
std::wstring t(const std::wstring& key);
std::wstring f(const wchar_t* key, const std::vector<std::wstring>& args);
std::wstring standard(StandardId standard);
std::wstring shortStandard(StandardId standard);
std::wstring countLabel(const std::wstring& key);
std::wstring styleKind(const std::wstring& key);
std::wstring guideShort(StandardId standard);
std::vector<std::wstring> guideBullets(StandardId standard);
std::wstring reason(const std::wstring& label);
std::wstring noteText(const std::wstring& vietnameseNote);
std::vector<std::wstring> reasons(const DetectionResult& detection);
std::wstring joinReasons(const DetectionResult& detection, int maxCount);

} // namespace loc
