#include "presets.h"
#include "text_util.h"
#include <algorithm>

namespace gotchu {

Profile factoryProfile()
{
    return Profile();
}

const wchar_t* standardChoiceKey(StandardChoice choice)
{
    switch (choice)
    {
    case StandardChoice::General: return L"general";
    case StandardChoice::Admin: return L"admin";
    case StandardChoice::Apa: return L"apa";
    default: return L"auto";
    }
}

StandardChoice parseStandardChoice(const std::wstring& value)
{
    std::wstring v = toLower(trim(value));
    if (v == L"general" || v == L"quy định chung") return StandardChoice::General;
    if (v == L"admin" || v == L"hành chính") return StandardChoice::Admin;
    if (v == L"apa" || v == L"apa 7") return StandardChoice::Apa;
    return StandardChoice::Auto;
}

const wchar_t* toneStyleKey(ToneStyle style)
{
    switch (style)
    {
    case ToneStyle::Old: return L"old";
    case ToneStyle::New: return L"new";
    default: return L"keep";
    }
}

ToneStyle parseToneStyle(const std::wstring& value)
{
    std::wstring v = toLower(trim(value));
    if (v == L"old" || v == L"kiểu cũ" || v == L"1") return ToneStyle::Old;
    if (v == L"new" || v == L"kiểu mới" || v == L"2") return ToneStyle::New;
    return ToneStyle::Keep;
}

static bool parseBool(const std::wstring& value, bool fallback)
{
    std::wstring v = toLower(trim(value));
    if (v == L"1" || v == L"true" || v == L"yes" || v == L"on") return true;
    if (v == L"0" || v == L"false" || v == L"no" || v == L"off") return false;
    return fallback;
}

static void applyField(Profile& profile, const std::wstring& key, const std::wstring& value)
{
    if (key == L"standard") profile.standard = parseStandardChoice(value);
    else if (key == L"scope") profile.useSelection = (toLower(trim(value)) == L"selection");
    else if (key == L"text") profile.fixText = parseBool(value, profile.fixText);
    else if (key == L"layout") profile.applyLayout = parseBool(value, profile.applyLayout);
    else if (key == L"skipyellow") profile.skipYellow = parseBool(value, profile.skipYellow);
    else if (key == L"skipbookmark") profile.skipBookmark = parseBool(value, profile.skipBookmark);
    else if (key == L"headersfooters") profile.fixHeadersFooters = parseBool(value, profile.fixHeadersFooters);
    // Quy tắc tùy chọn V06–V10 (thiếu khóa = tắt/giữ nguyên để tương thích presets.txt cũ).
    else if (key == L"v06spaces") profile.rules.v06Spaces = parseBool(value, profile.rules.v06Spaces);
    else if (key == L"v07ellipsis") profile.rules.v07Ellipsis = parseBool(value, profile.rules.v07Ellipsis);
    else if (key == L"v08bullets") profile.rules.v08Bullets = parseBool(value, profile.rules.v08Bullets);
    else if (key == L"v09tone") profile.rules.v09Tone = parseToneStyle(value);
    else if (key == L"v10dates") profile.rules.v10Dates = parseBool(value, profile.rules.v10Dates);
}

static std::wstring cleanPresetName(const std::wstring& raw)
{
    std::wstring name = trim(raw);
    for (size_t i = 0; i < name.size(); i++)
    {
        if (name[i] < 0x20) name[i] = L' ';
    }
    name = trim(name);
    if (name.size() > kMaxPresetNameLength) name.resize(kMaxPresetNameLength);
    return trimRight(name);
}

PresetStore parsePresetStore(const std::wstring& text)
{
    PresetStore store;
    store.defaultProfile = factoryProfile();

    enum class Section { None, Default, Preset };
    Section section = Section::None;
    Preset current;
    bool havePresetName = false;

    auto finishPreset = [&]() {
        if (section == Section::Preset && havePresetName)
        {
            std::wstring name = cleanPresetName(current.name);
            if (!name.empty() && store.presets.size() < kMaxPresets)
            {
                std::wstring lower = toLower(name);
                bool duplicate = false;
                for (const Preset& p : store.presets)
                {
                    if (toLower(p.name) == lower) { duplicate = true; break; }
                }
                if (!duplicate)
                {
                    current.name = name;
                    store.presets.push_back(current);
                }
            }
        }
        current = Preset();
        havePresetName = false;
    };

    size_t i = 0;
    if (!text.empty() && text[0] == 0xFEFF) i = 1;
    while (i < text.size())
    {
        size_t lineStart = i;
        while (i < text.size() && text[i] != L'\r' && text[i] != L'\n') i++;
        std::wstring line = trim(text.substr(lineStart, i - lineStart));
        if (i < text.size())
        {
            if (text[i] == L'\r' && i + 1 < text.size() && text[i + 1] == L'\n') i += 2;
            else i += 1;
        }
        if (line.empty() || line[0] == L'#' || line[0] == L';') continue;

        if (line.front() == L'[' && line.back() == L']')
        {
            finishPreset();
            std::wstring header = toLower(trim(line.substr(1, line.size() - 2)));
            if (header == L"default")
            {
                section = Section::Default;
                store.defaultProfile = factoryProfile();
            }
            else if (header == L"preset")
            {
                section = Section::Preset;
                current = Preset();
                havePresetName = false;
            }
            else
            {
                section = Section::None;
            }
            continue;
        }

        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = toLower(trim(line.substr(0, eq)));
        std::wstring value = trim(line.substr(eq + 1));

        if (section == Section::Default)
        {
            applyField(store.defaultProfile, key, value);
        }
        else if (section == Section::Preset)
        {
            if (key == L"name")
            {
                current.name = value;
                havePresetName = true;
            }
            else
            {
                applyField(current.profile, key, value);
            }
        }
    }
    finishPreset();
    return store;
}

static void appendProfile(std::wstring& out, const Profile& profile)
{
    out += L"standard=";
    out += standardChoiceKey(profile.standard);
    out += L"\r\nscope=";
    out += profile.useSelection ? L"selection" : L"document";
    out += L"\r\ntext=";
    out += profile.fixText ? L"1" : L"0";
    out += L"\r\nlayout=";
    out += profile.applyLayout ? L"1" : L"0";
    out += L"\r\nskipYellow=";
    out += profile.skipYellow ? L"1" : L"0";
    out += L"\r\nskipBookmark=";
    out += profile.skipBookmark ? L"1" : L"0";
    out += L"\r\nheadersFooters=";
    out += profile.fixHeadersFooters ? L"1" : L"0";
    out += L"\r\nv06Spaces=";
    out += profile.rules.v06Spaces ? L"1" : L"0";
    out += L"\r\nv07Ellipsis=";
    out += profile.rules.v07Ellipsis ? L"1" : L"0";
    out += L"\r\nv08Bullets=";
    out += profile.rules.v08Bullets ? L"1" : L"0";
    out += L"\r\nv09Tone=";
    out += toneStyleKey(profile.rules.v09Tone);
    out += L"\r\nv10Dates=";
    out += profile.rules.v10Dates ? L"1" : L"0";
    out += L"\r\n";
}

std::wstring serializePresetStore(const PresetStore& store)
{
    std::wstring out;
    out += L"# Gọt Chữ — thiết lập mặc định và preset\r\n";
    out += L"# standard: auto | general | admin | apa; scope: document | selection; 1/0 = bật/tắt\r\n";
    out += L"# headersFooters: sửa ký tự trong đầu/chân trang có sẵn (không đổi bố cục)\r\n";
    out += L"# quy tắc tùy chọn: v06Spaces, v07Ellipsis, v08Bullets, v10Dates (1/0); v09Tone: keep | old | new\r\n";
    out += L"\r\n[default]\r\n";
    appendProfile(out, store.defaultProfile);

    size_t count = 0;
    for (const Preset& preset : store.presets)
    {
        if (count >= kMaxPresets) break;
        std::wstring name = cleanPresetName(preset.name);
        if (name.empty()) continue;
        out += L"\r\n[preset]\r\nname=";
        out += name;
        out += L"\r\n";
        appendProfile(out, preset.profile);
        count++;
    }
    return out;
}

} // namespace gotchu
