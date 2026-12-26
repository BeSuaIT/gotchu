#include "log.h"
#include "../common/util.h"

namespace logx {

static std::wstring logPath()
{
    return util::pathJoin(util::pathJoin(util::getLocalAppData(), L"Gotchu"), L"addin.log");
}

static void write(const wchar_t* level, const std::wstring& message)
{
    try
    {
        std::wstring path = logPath();
        // Giữ log nhỏ: nếu > 128 KB thì bắt đầu lại.
        WIN32_FILE_ATTRIBUTE_DATA fad;
        if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad) &&
            ((ULONGLONG)fad.nFileSizeHigh << 32 | fad.nFileSizeLow) > 128 * 1024)
        {
            util::writeFileBytes(path, "", 0);
        }
        util::appendLogLine(path, util::timestampNow() + L" [" + level + L"] " + message);
    }
    catch (...)
    {
        // Không để lỗi ghi log ảnh hưởng Word.
    }
}

void info(const std::wstring& message) { write(L"INFO", message); }

void error(const std::wstring& context, const std::wstring& detail)
{
    write(L"ERROR", context + L": " + detail);
}

} // namespace logx
