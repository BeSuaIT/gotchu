#include "presets.h"
#include "text_util.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cwchar>
#include <cwctype>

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
    case StandardChoice::Custom: return L"custom";
    default: return L"auto";
    }
}

StandardChoice parseStandardChoice(const std::wstring& value)
{
    std::wstring v = toLower(trim(value));
    if (v == L"general" || v == L"quy định chung") return StandardChoice::General;
    if (v == L"admin" || v == L"hành chính") return StandardChoice::Admin;
    if (v == L"apa" || v == L"apa 7") return StandardChoice::Apa;
    if (v == L"custom" || v == L"tùy chỉnh" || v == L"thể thức riêng") return StandardChoice::Custom;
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

static bool parseDecimal(const std::wstring& value, double& out)
{
    std::wstring v = trim(value);
    for (size_t i = 0; i < v.size(); i++) if (v[i] == L',') v[i] = L'.';
    if (v.empty()) return false;
    wchar_t* end = nullptr;
    double d = wcstod(v.c_str(), &end);
    if (end == v.c_str()) return false;
    while (*end && isWhiteSpace(*end)) end++;
    if (*end != 0) return false;
    out = d;
    return true;
}

static float parseFloatField(const std::wstring& value, float fallback, float lo, float hi)
{
    double d = 0.0;
    if (!parseDecimal(value, d)) return fallback;
    if (d < (double)lo) d = (double)lo;
    if (d > (double)hi) d = (double)hi;
    return (float)d;
}

static std::wstring formatDecimal(float value)
{
    wchar_t buf[64];
    swprintf_s(buf, L"%.3f", (double)value);
    std::wstring s = buf;
    if (s.find(L'.') != std::wstring::npos)
    {
        while (!s.empty() && s.back() == L'0') s.pop_back();
        if (!s.empty() && s.back() == L'.') s.pop_back();
    }
    if (s == L"-0") s = L"0";
    return s;
}

static std::wstring cleanFontName(const std::wstring& raw)
{
    std::wstring s = trim(raw);
    for (size_t i = 0; i < s.size(); i++) if (s[i] < 0x20) s[i] = L' ';
    s = trim(s);
    if (s.size() > 64) s.resize(64);
    s = trimRight(s);
    if (s.empty()) s = L"Times New Roman";
    return s;
}

static const wchar_t* alignKey(PlanAlign align)
{
    switch (align)
    {
    case PlanAlign::Center: return L"center";
    case PlanAlign::Right: return L"right";
    case PlanAlign::Justify: return L"justify";
    default: return L"left";
    }
}

static PlanAlign parseAlignKey(const std::wstring& value, PlanAlign fallback)
{
    std::wstring v = toLower(trim(value));
    if (v == L"left" || v == L"trái") return PlanAlign::Left;
    if (v == L"center" || v == L"centre" || v == L"giữa") return PlanAlign::Center;
    if (v == L"right" || v == L"phải") return PlanAlign::Right;
    if (v == L"justify" || v == L"đều" || v == L"đều hai bên") return PlanAlign::Justify;
    return fallback;
}

static const wchar_t* pageNumberPlaceKey(PageNumberPlace place)
{
    switch (place)
    {
    case PageNumberPlace::None: return L"none";
    case PageNumberPlace::HeaderLeft: return L"header-left";
    case PageNumberPlace::HeaderCenter: return L"header-center";
    case PageNumberPlace::HeaderRight: return L"header-right";
    case PageNumberPlace::FooterLeft: return L"footer-left";
    case PageNumberPlace::FooterCenter: return L"footer-center";
    case PageNumberPlace::FooterRight: return L"footer-right";
    default: return L"footer-center";
    }
}

static PageNumberPlace parsePageNumberPlaceKey(const std::wstring& value, PageNumberPlace fallback)
{
    std::wstring v = toLower(trim(value));
    if (v == L"none" || v == L"off" || v == L"0") return PageNumberPlace::None;
    if (v == L"header-left") return PageNumberPlace::HeaderLeft;
    if (v == L"header-center") return PageNumberPlace::HeaderCenter;
    if (v == L"header-right") return PageNumberPlace::HeaderRight;
    if (v == L"footer-left") return PageNumberPlace::FooterLeft;
    if (v == L"footer-center") return PageNumberPlace::FooterCenter;
    if (v == L"footer-right") return PageNumberPlace::FooterRight;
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
    else if (key == L"addpagenumberwhenheadernotempty") profile.addPageNumberWhenHeaderNotEmpty = parseBool(value, profile.addPageNumberWhenHeaderNotEmpty);
    // Quy tắc tùy chọn V06–V10 (thiếu khóa = tắt/giữ nguyên để tương thích presets.txt cũ).
    else if (key == L"v06spaces") profile.rules.v06Spaces = parseBool(value, profile.rules.v06Spaces);
    else if (key == L"v07ellipsis") profile.rules.v07Ellipsis = parseBool(value, profile.rules.v07Ellipsis);
    else if (key == L"v08bullets") profile.rules.v08Bullets = parseBool(value, profile.rules.v08Bullets);
    else if (key == L"v09tone") profile.rules.v09Tone = parseToneStyle(value);
    else if (key == L"v10dates") profile.rules.v10Dates = parseBool(value, profile.rules.v10Dates);
    // Thể thức riêng (thiếu khóa = mặc định của CustomLayout để tương thích presets.txt cũ).
    else if (key == L"custompagewidth") profile.custom.pageWidthCm = parseFloatField(value, profile.custom.pageWidthCm, 5.0f, 60.0f);
    else if (key == L"custompageheight") profile.custom.pageHeightCm = parseFloatField(value, profile.custom.pageHeightCm, 5.0f, 60.0f);
    else if (key == L"custommargintop") profile.custom.marginTopCm = parseFloatField(value, profile.custom.marginTopCm, 0.0f, 10.0f);
    else if (key == L"custommarginbottom") profile.custom.marginBottomCm = parseFloatField(value, profile.custom.marginBottomCm, 0.0f, 10.0f);
    else if (key == L"custommarginleft") profile.custom.marginLeftCm = parseFloatField(value, profile.custom.marginLeftCm, 0.0f, 10.0f);
    else if (key == L"custommarginright") profile.custom.marginRightCm = parseFloatField(value, profile.custom.marginRightCm, 0.0f, 10.0f);
    else if (key == L"customheaderdistance") profile.custom.headerDistanceCm = parseFloatField(value, profile.custom.headerDistanceCm, 0.0f, 10.0f);
    else if (key == L"customfooterdistance") profile.custom.footerDistanceCm = parseFloatField(value, profile.custom.footerDistanceCm, 0.0f, 10.0f);
    else if (key == L"customfont") profile.custom.fontName = cleanFontName(value);
    else if (key == L"customfontsize") profile.custom.fontSize = parseFloatField(value, profile.custom.fontSize, 6.0f, 72.0f);
    else if (key == L"customlinespacing") profile.custom.lineSpacing = parseFloatField(value, profile.custom.lineSpacing, 0.8f, 5.0f);
    else if (key == L"customfirstlineindent") profile.custom.firstLineIndentCm = parseFloatField(value, profile.custom.firstLineIndentCm, -5.0f, 5.0f);
    else if (key == L"customalign") profile.custom.align = parseAlignKey(value, profile.custom.align);
    else if (key == L"customspacebefore") profile.custom.spaceBeforePt = parseFloatField(value, profile.custom.spaceBeforePt, 0.0f, 100.0f);
    else if (key == L"customspaceafter") profile.custom.spaceAfterPt = parseFloatField(value, profile.custom.spaceAfterPt, 0.0f, 100.0f);
    else if (key == L"custompagenumber") profile.custom.pageNumber = parsePageNumberPlaceKey(value, profile.custom.pageNumber);
    else if (key == L"customhidefirstpage") profile.custom.hideFirstPage = parseBool(value, profile.custom.hideFirstPage);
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
    out += L"\r\naddPageNumberWhenHeaderNotEmpty=";
    out += profile.addPageNumberWhenHeaderNotEmpty ? L"1" : L"0";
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
    // Thể thức riêng (luôn lưu kèm profile/preset; thiếu khóa ở tệp cũ = mặc định CustomLayout).
    out += L"\r\ncustomPageWidth=";
    out += formatDecimal(profile.custom.pageWidthCm);
    out += L"\r\ncustomPageHeight=";
    out += formatDecimal(profile.custom.pageHeightCm);
    out += L"\r\ncustomMarginTop=";
    out += formatDecimal(profile.custom.marginTopCm);
    out += L"\r\ncustomMarginBottom=";
    out += formatDecimal(profile.custom.marginBottomCm);
    out += L"\r\ncustomMarginLeft=";
    out += formatDecimal(profile.custom.marginLeftCm);
    out += L"\r\ncustomMarginRight=";
    out += formatDecimal(profile.custom.marginRightCm);
    out += L"\r\ncustomHeaderDistance=";
    out += formatDecimal(profile.custom.headerDistanceCm);
    out += L"\r\ncustomFooterDistance=";
    out += formatDecimal(profile.custom.footerDistanceCm);
    out += L"\r\ncustomFont=";
    out += cleanFontName(profile.custom.fontName);
    out += L"\r\ncustomFontSize=";
    out += formatDecimal(profile.custom.fontSize);
    out += L"\r\ncustomLineSpacing=";
    out += formatDecimal(profile.custom.lineSpacing);
    out += L"\r\ncustomFirstLineIndent=";
    out += formatDecimal(profile.custom.firstLineIndentCm);
    out += L"\r\ncustomAlign=";
    out += alignKey(profile.custom.align);
    out += L"\r\ncustomSpaceBefore=";
    out += formatDecimal(profile.custom.spaceBeforePt);
    out += L"\r\ncustomSpaceAfter=";
    out += formatDecimal(profile.custom.spaceAfterPt);
    out += L"\r\ncustomPageNumber=";
    out += pageNumberPlaceKey(profile.custom.pageNumber);
    out += L"\r\ncustomHideFirstPage=";
    out += profile.custom.hideFirstPage ? L"1" : L"0";
    out += L"\r\n";
}

std::wstring serializePresetStore(const PresetStore& store)
{
    std::wstring out;
    out += L"# Gọt Chữ — thiết lập mặc định và preset\r\n";
    out += L"# standard: auto | general | admin | apa | custom; scope: document | selection; 1/0 = bật/tắt\r\n";
    out += L"# headersFooters: sửa ký tự trong đầu/chân trang có sẵn (không đổi bố cục)\r\n";
    out += L"# addPageNumberWhenHeaderNotEmpty: chèn thêm số trang khi đầu/chân trang đã có nội dung (giữ nội dung cũ)\r\n";
    out += L"# quy tắc tùy chọn: v06Spaces, v07Ellipsis, v08Bullets, v10Dates (1/0); v09Tone: keep | old | new\r\n";
    out += L"# thể thức riêng (standard=custom): customPageWidth/Height, customMargin*, (cm); customFont; customFontSize (pt);\r\n";
    out += L"#   customLineSpacing (lần); customFirstLineIndent (cm, âm = treo); customAlign: left | center | right | justify;\r\n";
    out += L"#   customSpaceBefore/After (pt); customPageNumber: none | header-left | header-center | header-right | footer-left | footer-center | footer-right;\r\n";
    out += L"#   customHeaderDistance/FooterDistance (cm); customHideFirstPage (1/0)\r\n";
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
