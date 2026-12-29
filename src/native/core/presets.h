#pragma once
#include <string>
#include <vector>
#include "gotchu_core.h"

namespace gotchu {

// Thiết lập mặc định / preset: các lựa chọn trong hộp thoại Tùy chọn & Xem trước.
enum class StandardChoice
{
    Auto = 0,
    General = 1,
    Admin = 2,
    Apa = 3,
    Custom = 4
};

struct Profile
{
    StandardChoice standard = StandardChoice::Auto;
    bool useSelection = false;
    bool fixText = true;
    bool applyLayout = true;
    bool skipYellow = true;
    bool skipBookmark = true;
    bool fixHeadersFooters = false; // tùy chọn: sửa ký tự trong header/footer đã có nội dung (không đổi bố cục)
    bool addPageNumberWhenHeaderNotEmpty = false; // tùy chọn: chèn thêm số trang khi đầu/chân trang đã có nội dung (không xóa nội dung cũ)
    // Quy tắc tùy chọn V06–V10 (mặc định tắt; lưu trong cùng profile/preset).
    RuleOptions rules;
    // Thể thức riêng (standard=Custom): luôn lưu kèm profile/preset để chuyển qua lại không mất thiết lập.
    CustomLayout custom;
};

inline bool operator==(const Profile& a, const Profile& b)
{
    return a.standard == b.standard && a.useSelection == b.useSelection &&
           a.fixText == b.fixText && a.applyLayout == b.applyLayout &&
           a.skipYellow == b.skipYellow && a.skipBookmark == b.skipBookmark &&
           a.fixHeadersFooters == b.fixHeadersFooters &&
           a.addPageNumberWhenHeaderNotEmpty == b.addPageNumberWhenHeaderNotEmpty &&
           a.rules.v06Spaces == b.rules.v06Spaces && a.rules.v07Ellipsis == b.rules.v07Ellipsis &&
           a.rules.v08Bullets == b.rules.v08Bullets && a.rules.v09Tone == b.rules.v09Tone &&
           a.rules.v10Dates == b.rules.v10Dates && a.custom == b.custom;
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
const wchar_t* toneStyleKey(ToneStyle style);
ToneStyle parseToneStyle(const std::wstring& value);

// Định dạng tệp presets.txt: các khối [default] / [preset] với dòng key=value.
PresetStore parsePresetStore(const std::wstring& text);
std::wstring serializePresetStore(const PresetStore& store);

} // namespace gotchu
