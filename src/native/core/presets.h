#pragma once
#include <string>
#include <vector>

namespace gotchu {

// Thiết lập mặc định / preset: các lựa chọn trong hộp thoại Tùy chọn & Xem trước.
enum class StandardChoice
{
    Auto = 0,
    General = 1,
    Admin = 2,
    Apa = 3
};

struct Profile
{
    StandardChoice standard = StandardChoice::Auto;
    bool useSelection = false;
    bool fixText = true;
    bool applyLayout = true;
    bool skipYellow = true;
    bool skipBookmark = true;
};

inline bool operator==(const Profile& a, const Profile& b)
{
    return a.standard == b.standard && a.useSelection == b.useSelection &&
           a.fixText == b.fixText && a.applyLayout == b.applyLayout &&
           a.skipYellow == b.skipYellow && a.skipBookmark == b.skipBookmark;
}
inline bool operator!=(const Profile& a, const Profile& b) { return !(a == b); }

struct Preset
{
    std::wstring name;
    Profile profile;
};

struct PresetStore
{
    Profile defaultProfile;
    std::vector<Preset> presets;
};

const size_t kMaxPresets = 30;
const size_t kMaxPresetNameLength = 60;

Profile factoryProfile();
const wchar_t* standardChoiceKey(StandardChoice choice);
StandardChoice parseStandardChoice(const std::wstring& value);

// Định dạng tệp presets.txt: các khối [default] / [preset] với dòng key=value.
PresetStore parsePresetStore(const std::wstring& text);
std::wstring serializePresetStore(const PresetStore& store);

} // namespace gotchu
