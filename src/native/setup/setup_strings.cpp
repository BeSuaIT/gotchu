#include "setup_strings.h"
#include "../core/text_util.h"

using namespace gotchu;

namespace setup_loc {

std::wstring g_lang = L"vi";

namespace {

struct Entry
{
    const wchar_t* key;
    const wchar_t* vi;
    const wchar_t* en;
};

const Entry kEntries[] = {
    { L"app.window_title", L"Gọt Chữ — Cài đặt", L"Gọt Chữ — Setup" },
    { L"app.subtitle", L"Trình cài đặt cho Microsoft Word", L"Installer for Microsoft Word" },
    { L"lang.label", L"Ngôn ngữ giao diện:", L"Interface language:" },
    { L"lang.vi", L"Tiếng Việt", L"Tiếng Việt" },
    { L"lang.en", L"English", L"English" },
    { L"headline", L"Cài Gọt Chữ vào Microsoft Word", L"Install Gọt Chữ for Microsoft Word" },
    { L"intro", L"Bộ công cụ chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt, nằm ngay trên ribbon của Word.", L"A toolkit that standardizes Vietnamese characters, punctuation and document layout right on the Word ribbon." },
    { L"bullets", L"• Chạy trên Word 2007–365 (cả 32-bit và 64-bit) và Windows 7 trở lên\r\n• Không cần .NET Framework hay Visual C++ Runtime\r\n• Quy định chung, Nghị định 30/2020/NĐ-CP, APA 7, Thể thức riêng & Trợ lý APA 7\r\n• Xem trước, Theo dõi thay đổi, Gọt hàng loạt, Đọc số tiền, Bố cục bảng & ảnh\r\n• Tài liệu offline nhúng PDF, kiểm tra cập nhật & báo lỗi GitHub\r\n• Không thu thập dữ liệu; mọi xử lý diễn ra trên máy bạn", L"• Runs on Word 2007–365 (32-bit and 64-bit) and Windows 7 or later\r\n• No .NET Framework or Visual C++ Runtime required\r\n• General rules, Decree 30/2020/NĐ-CP, APA 7, Custom layout & APA 7 assistant\r\n• Preview, Track Changes, Batch normalize, Read amount, Table & image layout\r\n• Offline PDF docs, update check & GitHub issue report\r\n• No data collection; everything runs on your machine" },
    { L"info.installer", L"Phiên bản bộ cài: {0}", L"Installer version: {0}" },
    { L"info.installer_latest", L"Phiên bản bộ cài: {0} — bản mới nhất: {1}", L"Installer version: {0} — latest: {1}" },
    { L"info.word", L"Microsoft Word: {0}", L"Microsoft Word: {0}" },
    { L"info.installed", L"Gọt Chữ: {0}", L"Gọt Chữ: {0}" },
    { L"info.installed_latest", L"đã cài phiên bản {0} (mới nhất)", L"version {0} installed (latest)" },
    { L"info.installed_update", L"đã cài phiên bản {0} — có bản mới {1}", L"version {0} installed — update {1} available" },
    { L"word.detected64", L"đã phát hiện (64-bit)", L"detected (64-bit)" },
    { L"word.detected32", L"đã phát hiện (32-bit)", L"detected (32-bit)" },
    { L"word.detected_version", L"phiên bản {0} ({1})", L"version {0} ({1})" },
    { L"word.edition.16plus", L"2016 trở lên", L"2016 or later" },
    { L"word.not_found", L"chưa phát hiện (vẫn có thể cài trước)", L"not detected (you can still install it first)" },
    { L"installed.no", L"chưa cài đặt", L"not installed" },
    { L"installed.yes", L"đã cài đặt phiên bản {0}", L"version {0} installed" },
    { L"lang.note", L"Ngôn ngữ chọn ở trên được dùng cho cả bộ cài này và giao diện Gọt Chữ trong Word.", L"The language chosen above applies to both this installer and the Gọt Chữ interface in Word." },
    { L"update.title", L"Cập nhật Gọt Chữ", L"Gọt Chữ update" },
    { L"update.checking", L"Đang kiểm tra cập nhật trên GitHub…", L"Checking GitHub for updates…" },
    { L"update.latest", L"Bạn đang dùng phiên bản mới nhất (v{0}).", L"You are using the latest version (v{0})." },
    { L"update.available", L"Đã có phiên bản mới v{0} (bạn đang dùng v{1}).\r\n\r\nBộ cài mới sẽ được tải ngầm vào cùng thư mục; sau đó bộ cài hiện tại sẽ tự đóng, tự xóa và mở bộ cài mới.", L"A new version v{0} is available (you are using v{1}).\r\n\r\nThe new installer will be downloaded silently to the same folder; this installer will then close, delete itself and launch the new setup." },
    { L"update.downloading", L"Đang tải bộ cài mới v{0}…", L"Downloading the new installer v{0}…" },
    { L"update.downloaded_restart", L"Đã tải xong v{0}. Đang chuyển sang bộ cài mới…", L"Downloaded v{0}. Switching to the new installer…" },
    { L"update.whats_new", L"Có gì mới trong v{0}:", L"What's new in v{0}:" },
    { L"update.no_notes", L"Không có ghi chú phát hành.", L"No release notes." },
    { L"update.installer_title", L"Có phiên bản bộ cài mới {0} — hãy cập nhật bộ cài trước khi cài hoặc gỡ Gọt Chữ.", L"Installer {0} is available — please update the installer before installing or removing Gọt Chữ." },
    { L"update.addin_title", L"Có bản cập nhật Gọt Chữ {0} cho Word (đang cài {1}). Bấm “Cập nhật Add-in” để cài.", L"Gọt Chữ {0} update is available for Word ({1} installed). Click “Update add-in” to install it." },
    { L"update.btn_update_installer", L"Cập nhật bộ cài", L"Update installer" },
    { L"update.btn_update_addin", L"Cập nhật Add-in", L"Update add-in" },
    { L"update.failed_check_manual", L"Không kiểm tra được cập nhật: {0}", L"Could not check for updates: {0}" },
    { L"update.failed_check_auto", L"Không kiểm tra được cập nhật — bỏ qua. ({0})", L"Could not check for updates — skipped. ({0})" },
    { L"update.failed_download", L"Không tải được bộ cài mới: {0}", L"Could not download the new installer: {0}" },
    { L"update.failed_checksum", L"Tệp tải về không khớp mã kiểm tra SHA-256. Đã hủy cập nhật.", L"The downloaded file failed SHA-256 verification. Update cancelled." },
    { L"update.no_asset", L"Bản phát hành mới chưa có tệp cài đặt.", L"The latest release has no installer file." },
    { L"update.link", L"Kiểm tra cập nhật", L"Check for updates" },
    { L"update.helper_failed", L"Không khởi động được tiến trình cập nhật. Hãy mở tệp cài đặt mới bằng tay:", L"Could not start the update helper. Please run the new installer manually:" },
    { L"btn.install", L"Cài đặt", L"Install" },
    { L"btn.reinstall", L"Cài đặt lại", L"Reinstall" },
    { L"btn.uninstall", L"Gỡ cài đặt", L"Uninstall" },
    { L"btn.open_word", L"Mở Word", L"Open Word" },
    { L"btn.close", L"Đóng", L"Close" },
    { L"open_word.failed", L"Không mở được Microsoft Word: {0}\r\nHãy mở Word từ menu Start hoặc biểu tượng trên màn hình.", L"Could not open Microsoft Word: {0}\r\nPlease open Word from the Start menu or desktop shortcut." },
    { L"install.word_running", L"Microsoft Word đang mở. Vui lòng đóng hẳn Word rồi bấm Cài đặt lại.", L"Microsoft Word is running. Please close Word completely, then click Install again." },
    { L"install.busy", L"Đang cài đặt…", L"Installing…" },
    { L"install.success", L"Đã cài đặt Gọt Chữ v{0} (hỗ trợ cả Word 32-bit và 64-bit).\r\n\r\nBấm nút “Mở Word” để bắt đầu ngay — mọi công cụ nằm trên tab ribbon “Gọt Chữ”.", L"Gọt Chữ v{0} installed (supports both 32-bit and 64-bit Word).\r\n\r\nClick “Open Word” to get started — all tools are on the “Gọt Chữ” ribbon tab." },
    { L"install.failed", L"Cài đặt thất bại: {0}", L"Installation failed: {0}" },
    { L"uninstall.confirm", L"Gỡ cài đặt Gọt Chữ khỏi Microsoft Word?", L"Uninstall Gọt Chữ from Microsoft Word?" },
    { L"uninstall.word_running", L"Microsoft Word đang mở. Vui lòng đóng hẳn Word rồi bấm Gỡ cài đặt lại.", L"Microsoft Word is running. Please close Word completely, then click Uninstall again." },
    { L"uninstall.success", L"Đã gỡ cài đặt Gọt Chữ.\r\n\r\nHãy đóng và mở lại Word (nếu đang mở) để thay đổi có hiệu lực.", L"Gọt Chữ has been uninstalled.\r\n\r\nClose and reopen Word (if open) for the change to take effect." },
    { L"uninstall.failed", L"Gỡ cài đặt thất bại: {0}", L"Uninstallation failed: {0}" },
    { L"credits", L"© 2026 Bé Sữa (BeSuaIT) · CC BY-NC 4.0\r\nPhỏng theo viet-style của Sefxvn16\r\nCảm hứng tiện ích: Chuẩn hóa thể thức — Nguyễn Ngọc Tiến", L"© 2026 Bé Sữa (BeSuaIT) · CC BY-NC 4.0\r\nBased on viet-style by Sefxvn16\r\nTool inspiration: Chuẩn hóa thể thức — Nguyễn Ngọc Tiến" },

    // --- mô tả lỗi kết nối (kèm mã lỗi) ---
    { L"error.with_code", L"{0} (mã lỗi {1})", L"{0} (error code {1})" },
    { L"http.timeout", L"Hết thời gian chờ kết nối tới máy chủ", L"Connection to the server timed out" },
    { L"http.dns", L"Không phân giải được tên miền của máy chủ", L"Could not resolve the server host name" },
    { L"http.connect", L"Không kết nối được tới máy chủ", L"Could not connect to the server" },
    { L"http.connection", L"Kết nối tới máy chủ bị ngắt hoặc không ổn định", L"Connection to the server was reset or is unstable" },
    { L"http.tls", L"Lỗi bảo mật TLS/SSL. Trên Windows 7, cài bản cập nhật TLS 1.2 (KB3140245) và bật TLS 1.2 rồi thử lại", L"TLS/SSL security error. On Windows 7, install the TLS 1.2 update (KB3140245), enable TLS 1.2 and retry" },
    { L"http.cert", L"Chứng chỉ bảo mật của máy chủ không hợp lệ hoặc đã hết hạn", L"The server certificate is invalid or has expired" },
    { L"http.invalid_response", L"Phản hồi từ máy chủ không hợp lệ", L"Invalid response from the server" },
    { L"http.redirect", L"Chuyển hướng quá nhiều lần hoặc không hợp lệ", L"Too many redirects or an invalid redirect" },
    { L"http.invalid_url", L"Địa chỉ URL không hợp lệ", L"Invalid URL" },
    { L"http.scheme", L"Giao thức của URL không được hỗ trợ", L"The URL scheme is not supported" },
    { L"http.login", L"Xác thực với máy chủ thất bại", L"Server authentication failed" },
    { L"http.unknown", L"Lỗi kết nối WinHTTP", L"WinHTTP connection error" },
    { L"http.unknown_os", L"Lỗi hệ thống Windows", L"Windows system error" },
    { L"tls.internal", L"Lỗi TLS nội bộ", L"Internal TLS error" }
};

const Entry* findEntry(const wchar_t* key)
{
    for (size_t i = 0; i < _countof(kEntries); i++)
        if (wcscmp(key, kEntries[i].key) == 0) return &kEntries[i];
    return nullptr;
}

} // namespace

bool isEn() { return g_lang == L"en"; }

const wchar_t* t(const wchar_t* key)
{
    const Entry* e = findEntry(key);
    if (!e) return key;
    return isEn() ? e->en : e->vi;
}

std::wstring f(const wchar_t* key, const std::vector<std::wstring>& args)
{
    return formatString(t(key), args);
}

} // namespace setup_loc
