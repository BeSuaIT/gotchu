using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows.Forms;
using Microsoft.Win32;

namespace Gotchu.Setup
{
    internal static class SetupStrings
    {
        public static string Lang = "vi";
        public static bool IsEn { get { return Lang == "en"; } }

        public static string T(string key)
        {
            Dictionary<string, string> table = IsEn ? En : Vi;
            string value;
            if (table.TryGetValue(key, out value)) return value;
            if (Vi.TryGetValue(key, out value)) return value;
            return key;
        }

        public static string F(string key, params object[] args)
        {
            return string.Format(CultureInfo.CurrentCulture, T(key), args);
        }

        private static readonly Dictionary<string, string> Vi = new Dictionary<string, string>
        {
            { "app.window_title", "Gọt Chữ — Cài đặt" },
            { "app.subtitle", "Trình cài đặt cho Microsoft Word" },
            { "lang.label", "Ngôn ngữ giao diện:" },
            { "lang.vi", "Tiếng Việt" },
            { "lang.en", "English" },
            { "headline", "Cài Gọt Chữ vào Microsoft Word" },
            { "intro", "Bộ công cụ chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt, nằm ngay trên ribbon của Word." },
            { "bullets", "• Gọt nhanh theo Quy định chung, Nghị định 30/2020/NĐ-CP hoặc APA 7\r\n• Nút trên tab Home và tab ribbon riêng “Gọt Chữ”\r\n• Xem trước trước khi áp dụng; Ctrl+Z hoàn tác toàn bộ một lần\r\n• Không thu thập dữ liệu; mọi xử lý diễn ra trên máy bạn" },
            { "info.installer", "Phiên bản bộ cài: {0}" },
            { "info.word", "Microsoft Word 64-bit: {0}" },
            { "info.installed", "Gọt Chữ: {0}" },
            { "word.detected", "đã phát hiện" },
            { "word.not_found", "chưa phát hiện (vẫn có thể cài trước)" },
            { "word.x86", "không tương thích (Office 32-bit)" },
            { "installed.no", "chưa cài đặt" },
            { "installed.yes", "đã cài đặt phiên bản {0}" },
            { "lang.note", "Ngôn ngữ chọn ở trên được dùng cho cả bộ cài này và giao diện Gọt Chữ trong Word." },
            { "update.title", "Cập nhật Gọt Chữ" },
            { "update.checking", "Đang kiểm tra cập nhật trên GitHub…" },
            { "update.latest", "Bạn đang dùng phiên bản mới nhất (v{0})." },
            { "update.available", "Đã có phiên bản mới v{0} (bạn đang dùng v{1}).\r\n\r\nBộ cài mới sẽ được tải ngầm vào cùng thư mục; sau đó bộ cài hiện tại sẽ tự đóng, tự xóa và mở bộ cài mới." },
            { "update.downloading", "Đã có bản mới v{0} — đang tải bộ cài mới…" },
            { "update.downloaded_restart", "Đã tải xong v{0}. Đang chuyển sang bộ cài mới…" },
            { "update.failed_check_manual", "Không kiểm tra được cập nhật: {0}" },
            { "update.failed_check_auto", "Không kiểm tra được cập nhật — bỏ qua." },
            { "update.failed_download", "Không tải được bộ cài mới: {0}" },
            { "update.failed_checksum", "Tệp tải về không khớp mã kiểm tra SHA-256. Đã hủy cập nhật." },
            { "update.no_asset", "Bản phát hành mới chưa có tệp cài đặt." },
            { "update.link", "Kiểm tra cập nhật" },
            { "btn.install", "Cài đặt" },
            { "btn.reinstall", "Cài đặt lại" },
            { "btn.uninstall", "Gỡ cài đặt" },
            { "btn.close", "Đóng" },
            { "install.word_running", "Microsoft Word đang mở. Vui lòng đóng hẳn Word rồi bấm Cài đặt lại." },
            { "install.office_x86", "Máy đang dùng Microsoft Office 32-bit (x86). Bản {0} chỉ hỗ trợ Office 64-bit." },
            { "install.payload_missing", "Không tìm thấy add-in đi kèm trong bộ cài." },
            { "install.success", "Đã cài đặt Gọt Chữ v{0}.\r\n\r\nHãy mở Microsoft Word: công cụ nằm trên tab Home (nhóm “Gọt Chữ”) và tab ribbon “Gọt Chữ”." },
            { "install.failed", "Cài đặt thất bại: {0}" },
            { "uninstall.confirm", "Gỡ cài đặt Gọt Chữ khỏi Microsoft Word?" },
            { "uninstall.word_running", "Microsoft Word đang mở. Vui lòng đóng hẳn Word rồi bấm Gỡ cài đặt lại." },
            { "uninstall.success", "Đã gỡ cài đặt Gọt Chữ.\r\n\r\nHãy đóng và mở lại Word (nếu đang mở) để thay đổi có hiệu lực." },
            { "uninstall.failed", "Gỡ cài đặt thất bại: {0}" },
            { "credits", "© 2026 Bé Sữa (BeSuaIT) · CC BY-NC 4.0\r\nPhỏng theo viet-style của Sefxvn16" }
        };

        private static readonly Dictionary<string, string> En = new Dictionary<string, string>
        {
            { "app.window_title", "Gọt Chữ — Setup" },
            { "app.subtitle", "Installer for Microsoft Word" },
            { "lang.label", "Interface language:" },
            { "lang.vi", "Tiếng Việt" },
            { "lang.en", "English" },
            { "headline", "Install Gọt Chữ for Microsoft Word" },
            { "intro", "A toolkit that standardizes Vietnamese characters, punctuation and document layout right on the Word ribbon." },
            { "bullets", "• Quick normalize using General rules, Decree 30/2020/NĐ-CP or APA 7\r\n• Buttons on the Home tab and on a dedicated “Gọt Chữ” ribbon tab\r\n• Preview before applying; Ctrl+Z undoes the whole run at once\r\n• No data collection; everything runs on your machine" },
            { "info.installer", "Installer version: {0}" },
            { "info.word", "Microsoft Word 64-bit: {0}" },
            { "info.installed", "Gọt Chữ: {0}" },
            { "word.detected", "detected" },
            { "word.not_found", "not detected (you can still install it first)" },
            { "word.x86", "incompatible (32-bit Office)" },
            { "installed.no", "not installed" },
            { "installed.yes", "version {0} installed" },
            { "lang.note", "The language chosen above applies to both this installer and the Gọt Chữ interface in Word." },
            { "update.title", "Gọt Chữ update" },
            { "update.checking", "Checking GitHub for updates…" },
            { "update.latest", "You are using the latest version (v{0})." },
            { "update.available", "A new version v{0} is available (you are using v{1}).\r\n\r\nThe new installer will be downloaded silently to the same folder; this installer will then close, delete itself and launch the new setup." },
            { "update.downloading", "New version v{0} available — downloading the new installer…" },
            { "update.downloaded_restart", "Downloaded v{0}. Switching to the new installer…" },
            { "update.failed_check_manual", "Could not check for updates: {0}" },
            { "update.failed_check_auto", "Could not check for updates — skipped." },
            { "update.failed_download", "Could not download the new installer: {0}" },
            { "update.failed_checksum", "The downloaded file failed SHA-256 verification. Update cancelled." },
            { "update.no_asset", "The latest release has no installer file." },
            { "update.link", "Check for updates" },
            { "btn.install", "Install" },
            { "btn.reinstall", "Reinstall" },
            { "btn.uninstall", "Uninstall" },
            { "btn.close", "Close" },
            { "install.word_running", "Microsoft Word is running. Please close Word completely, then click Install again." },
            { "install.office_x86", "This PC uses 32-bit Microsoft Office (x86). Version {0} supports 64-bit Office only." },
            { "install.payload_missing", "The bundled add-in could not be found in this installer." },
            { "install.success", "Gọt Chữ v{0} installed.\r\n\r\nOpen Microsoft Word: the tools are on the Home tab (Gọt Chữ group) and on the “Gọt Chữ” ribbon tab." },
            { "install.failed", "Installation failed: {0}" },
            { "uninstall.confirm", "Uninstall Gọt Chữ from Microsoft Word?" },
            { "uninstall.word_running", "Microsoft Word is running. Please close Word completely, then click Uninstall again." },
            { "uninstall.success", "Gọt Chữ has been uninstalled.\r\n\r\nClose and reopen Word (if open) for the change to take effect." },
            { "uninstall.failed", "Uninstallation failed: {0}" },
            { "credits", "© 2026 Bé Sữa (BeSuaIT) · CC BY-NC 4.0\r\nBased on viet-style by Sefxvn16" }
        };
    }
}
