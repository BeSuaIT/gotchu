using System;
using System.Collections.Generic;
using System.Globalization;
using Gotchu.Core;
using Microsoft.Win32;

namespace Gotchu.AddIn
{
    /// <summary>
    /// Bilingual UI strings (Tiếng Việt / English) cho add-in. Ngôn ngữ đọc từ
    /// HKCU\Software\BeSuaIT\Gotchu\Language (do bộ cài ghi), hoặc biến môi trường
    /// GOTCHU_LANG để thử nghiệm; nếu chưa có thì theo ngôn ngữ giao diện Windows.
    /// </summary>
    internal static class Localization
    {
        public const string RegistryKeyPath = @"Software\BeSuaIT\Gotchu";

        public static string Lang = "vi";

        public static bool IsEn
        {
            get { return Lang == "en"; }
        }

        public static void ApplyFromRegistry()
        {
            string lang = null;
            try
            {
                string env = Environment.GetEnvironmentVariable("GOTCHU_LANG");
                if (!string.IsNullOrEmpty(env)) lang = env.Trim().ToLowerInvariant();
            }
            catch
            {
                // ignored
            }
            if (lang != "vi" && lang != "en")
            {
                try
                {
                    using (RegistryKey key = Registry.CurrentUser.OpenSubKey(RegistryKeyPath))
                    {
                        if (key != null) lang = key.GetValue("Language") as string;
                    }
                }
                catch
                {
                    lang = null;
                }
            }
            if (lang != "vi" && lang != "en")
            {
                try
                {
                    lang = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "vi" ? "vi" : "en";
                }
                catch
                {
                    lang = "vi";
                }
            }
            Lang = lang;
        }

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

        public static string Standard(StandardId standard)
        {
            switch (standard)
            {
                case StandardId.Admin: return T("std.admin");
                case StandardId.Apa: return T("std.apa");
                default: return T("std.general");
            }
        }

        public static string Short(StandardId standard)
        {
            switch (standard)
            {
                case StandardId.Admin: return T("short.admin");
                case StandardId.Apa: return T("short.apa");
                default: return T("short.general");
            }
        }

        public static string CountLabel(string key)
        {
            switch (key)
            {
                case "dash": return T("count.dash");
                case "quote": return T("count.quote");
                case "ampersand": return T("count.ampersand");
                case "commaBeforeVa": return T("count.comma");
                case "pageRange": return T("count.pageRange");
                default: return key;
            }
        }

        public static string StyleKind(string key)
        {
            if (!IsEn) return Labels.StyleKind(key);
            return T("style." + key);
        }

        public static string GuideShort(StandardId standard)
        {
            switch (standard)
            {
                case StandardId.Admin: return T("guide.admin.short");
                case StandardId.Apa: return T("guide.apa.short");
                default: return T("guide.general.short");
            }
        }

        public static string[] GuideBullets(StandardId standard)
        {
            List<string> list = new List<string>();
            string prefix;
            if (standard == StandardId.Admin) prefix = "guide.admin.";
            else if (standard == StandardId.Apa) prefix = "guide.apa.";
            else prefix = "guide.general.";
            for (int i = 1; i <= 12; i++)
            {
                string key = prefix + i;
                if (!Vi.ContainsKey(key) && !En.ContainsKey(key)) break;
                list.Add(T(key));
            }
            return list.ToArray();
        }

        public static string Reason(string label)
        {
            if (!IsEn) return label;
            string translated;
            if (ReasonMap.TryGetValue(label, out translated)) return translated;
            return label;
        }

        public static List<string> Reasons(DetectionResult detection)
        {
            if (detection == null) return new List<string>();
            List<string> source = Detector.ReasonsFor(detection);
            List<string> result = new List<string>();
            for (int i = 0; i < source.Count; i++) result.Add(Reason(source[i]));
            return result;
        }

        public static string JoinReasons(DetectionResult detection, int max)
        {
            List<string> reasons = Reasons(detection);
            if (reasons.Count == 0) return "";
            return string.Join("; ", reasons.GetRange(0, Math.Min(max, reasons.Count)).ToArray());
        }

        private static readonly Dictionary<string, string> ReasonMap = new Dictionary<string, string>
        {
            { "Quốc hiệu Việt Nam", "Vietnamese national header" },
            { "Tiêu ngữ \"Độc lập - Tự do - Hạnh phúc\"", "National motto \"Độc lập - Tự do - Hạnh phúc\"" },
            { "dòng \"Số:\"", "\"Số:\" line" },
            { "\"Kính gửi:\"", "\"Kính gửi:\" line" },
            { "\"Nơi nhận:\"", "\"Nơi nhận:\" line" },
            { "tên loại văn bản hành chính", "administrative document type" },
            { "cụm từ hành chính", "administrative wording" },
            { "mục \"Tài liệu tham khảo\"", "\"Tài liệu tham khảo\" section" },
            { "mục \"References\"", "\"References\" section" },
            { "DOI", "DOI" },
            { "\"et al.\"", "\"et al.\"" },
            { "trích dẫn (Tác giả, năm)", "(Author, year) citation" },
            { "từ khóa học thuật", "academic keyword" },
            { "\"pp.\" + số trang", "\"pp.\" + page number" }
        };

        private static readonly Dictionary<string, string> Vi = new Dictionary<string, string>
        {
            // --- chung ---
            { "std.general", "Quy định chung (V01–V05)" },
            { "std.admin", "Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)" },
            { "std.apa", "Học thuật (APA 7)" },
            { "short.general", "Quy định chung" },
            { "short.admin", "NĐ 30/2020/NĐ-CP" },
            { "short.apa", "APA 7" },
            { "scope.document", "toàn bộ tài liệu" },
            { "scope.selection", "vùng chọn" },
            { "status.selection", "Gọt Chữ: chỉ áp dụng cho vùng chọn" },
            { "status.document", "Gọt Chữ: áp dụng cho toàn bộ tài liệu" },

            // --- lỗi ---
            { "err.browser_open", "Không mở được trình duyệt: {0}" },
            { "err.not_connected", "Chưa kết nối được với Microsoft Word." },
            { "err.selection_story", "Vùng chọn phải nằm trong phần thân tài liệu (không chọn trong header/footer, footnote hay hộp văn bản)." },
            { "err.no_selection", "Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần Gọt hoặc tắt “Chỉ vùng chọn”." },
            { "err.no_document", "Chưa có tài liệu nào đang mở trong Word." },
            { "err.no_document_detail", "Chưa có tài liệu nào đang mở trong Word. ({0})" },
            { "err.no_action", "Hãy chọn ít nhất một việc: sửa ký tự & dấu câu hoặc áp dụng thể thức." },
            { "err.no_paragraphs", "Không tìm thấy đoạn văn nào để Gọt." },
            { "err.position", "Không xác định được vị trí ký tự cần sửa trong Word. Gọt Chữ chưa thay đổi tài liệu của bạn." },
            { "err.position_mismatch", "Không xác định được đúng vị trí ký tự cần sửa trong đoạn văn (có thể do field, content control hoặc theo dõi thay đổi). Gọt Chữ chưa thay đổi tài liệu của bạn." },
            { "err.apply_generic", "Không thể áp dụng thay đổi vào tài liệu. Tài liệu có thể đang được bảo vệ, chỉ đọc hoặc có nội dung đặc biệt. Chi tiết: {0}" },

            // --- ghi chú của WordAdapter ---
            { "note.header_footer_present", "Header/footer đang có nội dung nên Gọt Chữ giữ nguyên, không tự thêm số trang để tránh trùng hoặc ghi đè." },
            { "note.multi_section", "Tài liệu có nhiều section: Gọt Chữ áp dụng khổ giấy/lề cho mọi section nhưng giữ nguyên header/footer hiện có và không tự thêm số trang." },
            { "note.selection_layout", "Bạn đang áp dụng cho vùng chọn: khổ giấy, lề và số trang không bị thay đổi; chỉ đoạn được chọn được định dạng." },

            // --- nhãn đếm ---
            { "count.dash", "gạch dài → gạch ngắn" },
            { "count.quote", "nháy thẳng → nháy cong" },
            { "count.ampersand", "“&” → “và”" },
            { "count.comma", "bỏ phẩy trước “và”" },
            { "count.pageRange", "khoảng số → gạch en dash" },

            // --- hộp thoại kết quả ---
            { "result.window_title", "Gọt Chữ — Kết quả" },
            { "result.title", "Đã gọt xong" },
            { "result.standard_line", "Chuẩn: {0} · {1}" },
            { "result.auto_detected", "Tự động nhận diện: {0}" },
            { "result.signals", "Dấu hiệu: {0}." },
            { "result.no_signals", "Không thấy dấu hiệu hành chính hay học thuật rõ ràng — dùng Quy định chung." },
            { "result.undo_grouped", "Nhấn Ctrl+Z để hoàn tác toàn bộ lần Gọt này." },
            { "result.undo_not_grouped", "Lưu ý: lần Gọt này chưa gom được vào một bước hoàn tác — hãy kiểm tra trước khi tiếp tục." },
            { "result.section_text", "KÝ TỰ & DẤU CÂU" },
            { "result.text_disabled", "  • Không sửa ký tự & dấu câu (đang tắt)." },
            { "result.no_text_changes", "  • Không có ký tự/dấu câu cần sửa." },
            { "result.replaced", "  → Đã sửa {0} vị trí trong {1} đoạn (đã kiểm tra {2} đoạn)." },
            { "result.section_layout", "THỂ THỨC — {0}" },
            { "result.layout_applied", "  → Đã áp dụng cho toàn bộ đoạn cấp thân tài liệu (bỏ qua định dạng bố cục của đoạn trong bảng)." },
            { "result.section_notes", "GHI CHÚ" },
            { "result.general_note", "Ghi chú chung: chỉ ký tự đích được thay đổi; định dạng xung quanh (in đậm/nghiêng/cỡ chữ/màu) được giữ nguyên. Không xử lý footnote, endnote, hộp văn bản, shape, comment hay tracked changes." },
            { "result.one_note", "  • {0}" },

            // --- hộp thoại tùy chọn ---
            { "options.window_title", "Gọt Chữ — Tùy chọn & Xem trước" },
            { "options.title", "Gọt Chữ — Tùy chọn & Xem trước" },
            { "options.subtitle", "Chọn chuẩn, phạm vi và quy tắc; xem trước văn bản rồi áp dụng. Hộp thoại này chưa sửa tài liệu." },
            { "options.standard_label", "CHUẨN ÁP DỤNG" },
            { "options.standard.auto", "Tự động nhận diện (khuyên dùng)" },
            { "options.standard.general", "Quy định chung — V01 đến V05" },
            { "options.standard.admin", "Hành chính & hồ sơ dự án — NĐ 30/2020/NĐ-CP" },
            { "options.standard.apa", "Học thuật — APA 7" },
            { "options.scope_label", "PHẠM VI" },
            { "options.scope.document", "Toàn bộ tài liệu" },
            { "options.scope.selection", "Vùng chọn (đoạn giao vùng bôi đen)" },
            { "options.what_label", "LÀM GÌ?" },
            { "options.check_text", "Sửa ký tự & dấu câu" },
            { "options.check_layout", "Áp dụng thể thức trình bày (NĐ 30 / APA 7)" },
            { "options.info_label", "CHUẨN NÀY LÀM GÌ?" },
            { "options.auto.line1", "Tự động nhận diện theo dấu hiệu trong văn bản (có thể chọn tay nếu muốn):" },
            { "options.auto.admin", "• Hành chính / hồ sơ dự án: Quốc hiệu, “Số:”, “Kính gửi:”, “Nơi nhận:”, tên loại văn bản…" },
            { "options.auto.academic", "• Học thuật: “Tài liệu tham khảo” / “References”, DOI, trích dẫn (Tác giả, năm), “et al.”…" },
            { "options.auto.other", "• Còn lại: Quy định chung (V01–V05)." },
            { "options.auto.note", "Thể thức chỉ được áp dụng khi kết quả là Hành chính hoặc APA 7; văn bản thường chỉ sửa ký tự & dấu câu." },
            { "options.info.rules_heading", "Quy tắc chính:" },
            { "options.info.admin_note", "Chỗ Nghị định không quy định (nháy cong, “và”, phẩy trước “và”…) dùng Quy định chung." },
            { "options.info.apa_note", "APA 7 thắng Quy định chung: giữ “&” trong trích dẫn/danh mục, dùng en dash cho khoảng trang; câu văn xuôi tiếng Việt vẫn dùng “và”." },
            { "options.preview_label", "KẾT QUẢ XEM TRƯỚC" },
            { "options.preview_placeholder", "Bấm “Xem trước” để xem chuẩn sẽ áp dụng, số thay đổi ký tự/dấu câu, các khối thể thức dự kiến và văn bản sau khi Gọt." },
            { "options.preview_text_label", "VĂN BẢN SAU KHI GỌT (rút gọn nếu quá dài)" },
            { "options.caution", "Lưu ý: Gọt Chữ sửa trực tiếp tài liệu đang mở. Hãy lưu bản sao (Ctrl+S hoặc File → Save a Copy) trước khi Áp dụng.\r\nÁp dụng sẽ sửa tài liệu thật; Ctrl+Z hoàn tác toàn bộ lần Gọt này." },
            { "options.btn_close", "Đóng" },
            { "options.btn_preview", "Xem trước" },
            { "options.btn_apply", "Áp dụng" },
            { "options.err_no_paragraphs", "Không tìm thấy đoạn văn nào trong phạm vi đã chọn." },
            { "preview.standard_auto", "Chuẩn áp dụng: {0} (tự động nhận diện)" },
            { "preview.standard_manual", "Chuẩn áp dụng: {0} (chọn tay)" },
            { "preview.scope", "Phạm vi: {0} · {1} đoạn." },
            { "preview.signals", "Dấu hiệu: {0}." },
            { "preview.no_signals", "Dấu hiệu: không có dấu hiệu hành chính/học thuật rõ ràng — dùng Quy định chung." },
            { "preview.text_prefix", "Ký tự & dấu câu: " },
            { "preview.text_none", "không có gì cần sửa." },
            { "preview.text_off", "đang tắt." },
            { "preview.changes", "{0} thay đổi: {1}." },
            { "preview.layout_heading", "Thể thức dự kiến ({0}):" },
            { "preview.layout_note", "Lưu ý: ước tính thể thức dựa trên đoạn thật (canh giữa/in đậm) nhưng chỉ chính xác hoàn toàn khi Áp dụng." },
            { "preview.truncated", "… (còn {0} ký tự; bản xem trước đã rút gọn)" },

            // --- mô tả chuẩn ---
            { "guide.admin.short", "A4 · lề T/D 2 cm, trái 3 cm, phải 1,6 cm · Times New Roman 14 · giãn dòng 1,5 · thụt đầu dòng 1 cm" },
            { "guide.apa.short", "A4 · lề 2,54 cm · Times New Roman 12 · giãn dòng đôi · thụt đầu dòng 1,27 cm · canh trái" },
            { "guide.general.short", "Gạch dài → “-” · nháy thẳng → nháy cong · “&” → “và” · bỏ phẩy trước “và” · nháy đơn cong khi trích lồng" },
            { "guide.general.1", "V01 — gạch dài (—, –), dấu trừ (−) và biến thể gạch ngang → gạch nối ngắn -." },
            { "guide.general.2", "V02 — nháy kép thẳng \"…\" → nháy kép cong “…”." },
            { "guide.general.3", "V03 — “&” → “và” trong phần tiếng Việt; giữ trong tên/viết tắt tiếng Anh như R&D, Johnson & Johnson." },
            { "guide.general.4", "V04 — bỏ phẩy trước “và”: “A, B, và C” → “A, B và C”." },
            { "guide.general.5", "V05 — trích lồng dùng nháy đơn cong ‘…’ bên trong nháy kép." },
            { "guide.general.6", "Không sửa nội dung trích nguyên văn, code, URL hay tiếng Anh; một số tên riêng tiếng Anh được giữ “&” theo quy tắc nhận diện." },
            { "guide.admin.1", "Khổ A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm (mặc định trong khoảng Nghị định cho phép)." },
            { "guide.admin.2", "Times New Roman, màu đen, cỡ 14; thân bài canh đều hai lề, giãn dòng 1,5, cách đoạn 6 pt, thụt đầu dòng 1 cm." },
            { "guide.admin.3", "Nhận diện và định dạng: Quốc hiệu (13 đậm), Tiêu ngữ (14 đậm), địa danh ngày tháng (14 nghiêng), Số/Ký hiệu (13), V/v (13), tên loại + trích yếu “Về việc…” (14 đậm), Kính gửi, Nơi nhận (12 đậm nghiêng; danh sách 11), quyền hạn ký (TM./KT./TL./TƯQ./Q. — 14 đậm), Phụ lục." },
            { "guide.admin.4", "Số trang: canh giữa lề trên, cỡ 13, bắt đầu từ 1 và ẩn ở trang đầu — chỉ thêm khi header/footer đang trống và tài liệu có một section." },
            { "guide.admin.5", "Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không tự sắp xếp lại bảng/biểu, không tự tạo chỗ ký." },
            { "guide.apa.1", "Khổ A4, lề đều 2,54 cm (1 inch); Times New Roman 12, màu đen." },
            { "guide.apa.2", "Thân bài canh trái (không canh đều), giãn dòng đôi, không thêm khoảng cách trước/sau đoạn, thụt đầu dòng 1,27 cm (0,5 inch)." },
            { "guide.apa.3", "Đoạn đã canh giữa hoặc in đậm toàn đoạn được xem là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có (chỉ chuẩn hóa phông, giãn dòng, khoảng cách đoạn)." },
            { "guide.apa.4", "Mục “Tài liệu tham khảo” / “References”: canh giữa, in đậm; các mục sau đó thụt treo 1,27 cm (hanging indent), canh trái, giãn dòng đôi." },
            { "guide.apa.5", "Số trang ở góc trên bên phải, cỡ 12, có ở mọi trang — chỉ thêm khi header/footer đang trống và tài liệu có một section." },
            { "guide.apa.6", "Không tự dựng trang bìa, không tự phân cấp tiêu đề, không tự đánh số bảng/hình, không tự sửa nội dung danh mục tài liệu tham khảo." },

            // --- nhãn khối thể thức ---
            { "style.body", "thân bài" },
            { "style.centered", "đoạn canh giữa" },
            { "style.quoc-hieu", "Quốc hiệu" },
            { "style.tieu-ngu", "Tiêu ngữ" },
            { "style.ngay-thang", "địa danh, ngày tháng" },
            { "style.so-ky-hieu", "Số, ký hiệu" },
            { "style.v-v", "trích yếu V/v" },
            { "style.ten-loai", "tên loại văn bản" },
            { "style.trich-yeu", "trích yếu “Về việc…”" },
            { "style.kinh-gui", "Kính gửi" },
            { "style.kinh-gui-item", "dòng nơi nhận của Kính gửi" },
            { "style.noi-nhan", "Nơi nhận" },
            { "style.noi-nhan-item", "dòng danh sách Nơi nhận" },
            { "style.quyen-han", "quyền hạn người ký" },
            { "style.phu-luc", "Phụ lục" },
            { "style.phu-luc-tieu-de", "tên phụ lục" },
            { "style.phu-luc-ghi-chu", "ghi chú phụ lục" },
            { "style.apa-body", "đoạn thân bài APA" },
            { "style.apa-heading", "tiêu đề (giữ canh lề)" },
            { "style.apa-ref-heading", "tiêu đề danh mục tham khảo" },
            { "style.apa-ref-entry", "mục tài liệu tham khảo" }
        };

        private static readonly Dictionary<string, string> En = new Dictionary<string, string>
        {
            { "std.general", "General rules (V01–V05)" },
            { "std.admin", "Administrative & project documents (Decree 30/2020/NĐ-CP)" },
            { "std.apa", "Academic (APA 7)" },
            { "short.general", "General rules" },
            { "short.admin", "Decree 30/2020/NĐ-CP" },
            { "short.apa", "APA 7" },
            { "scope.document", "whole document" },
            { "scope.selection", "selection" },
            { "status.selection", "Gọt Chữ: selection only" },
            { "status.document", "Gọt Chữ: whole document" },

            { "err.browser_open", "Could not open the browser: {0}" },
            { "err.not_connected", "Not connected to Microsoft Word." },
            { "err.selection_story", "The selection must be in the main document body (not in a header/footer, footnote or text box)." },
            { "err.no_selection", "Nothing is selected. Select the text to normalize or turn off “Selection only”." },
            { "err.no_document", "No document is open in Word." },
            { "err.no_document_detail", "No document is open in Word. ({0})" },
            { "err.no_action", "Choose at least one action: fix characters & punctuation or apply formatting." },
            { "err.no_paragraphs", "No paragraphs found to normalize." },
            { "err.position", "Could not locate the exact characters to edit in Word. Gọt Chữ has not changed your document." },
            { "err.position_mismatch", "Could not verify the exact character positions in a paragraph (possibly due to fields, content controls or tracked changes). Gọt Chữ has not changed your document." },
            { "err.apply_generic", "Could not apply the changes to the document. The document may be protected, read-only or contain special content. Details: {0}" },

            { "note.header_footer_present", "The document already has header/footer content, so Gọt Chữ leaves it unchanged and does not add a page number to avoid duplicates or overwriting." },
            { "note.multi_section", "This document has multiple sections: Gọt Chữ applies page size/margins to every section but keeps existing headers/footers and does not add page numbers." },
            { "note.selection_layout", "You are applying to the selection: page size, margins and page numbers are unchanged; only the selected paragraphs are formatted." },

            { "count.dash", "long dash → short hyphen" },
            { "count.quote", "straight → curly quotes" },
            { "count.ampersand", "“&” → “và”" },
            { "count.comma", "comma removed before “và”" },
            { "count.pageRange", "number range → en dash" },

            { "result.window_title", "Gọt Chữ — Result" },
            { "result.title", "All done" },
            { "result.standard_line", "Standard: {0} · {1}" },
            { "result.auto_detected", "Auto-detected: {0}" },
            { "result.signals", "Signals: {0}." },
            { "result.no_signals", "No clear administrative or academic signals — using General rules." },
            { "result.undo_grouped", "Press Ctrl+Z to undo this entire run." },
            { "result.undo_not_grouped", "Note: this run could not be grouped into a single undo step — please check before continuing." },
            { "result.section_text", "CHARACTERS & PUNCTUATION" },
            { "result.text_disabled", "  • Characters & punctuation were not changed (disabled)." },
            { "result.no_text_changes", "  • No character or punctuation changes needed." },
            { "result.replaced", "  → Fixed {0} positions in {1} paragraphs ({2} checked)." },
            { "result.section_layout", "FORMATTING — {0}" },
            { "result.layout_applied", "  → Applied to body-level paragraphs (table paragraph layout left unchanged)." },
            { "result.section_notes", "NOTES" },
            { "result.general_note", "Note: only the target characters are changed; surrounding formatting (bold/italic/size/colour) is preserved. Footnotes, endnotes, text boxes, shapes, comments and tracked changes are not processed." },
            { "result.one_note", "  • {0}" },

            { "options.window_title", "Gọt Chữ — Options & Preview" },
            { "options.title", "Gọt Chữ — Options & Preview" },
            { "options.subtitle", "Choose the standard, scope and rules; preview the text, then apply. This dialog has not changed the document." },
            { "options.standard_label", "STANDARD" },
            { "options.standard.auto", "Auto-detect (recommended)" },
            { "options.standard.general", "General rules — V01 to V05" },
            { "options.standard.admin", "Administrative & project documents — Decree 30/2020/NĐ-CP" },
            { "options.standard.apa", "Academic — APA 7" },
            { "options.scope_label", "SCOPE" },
            { "options.scope.document", "Whole document" },
            { "options.scope.selection", "Selection (touched paragraphs)" },
            { "options.what_label", "WHAT TO DO" },
            { "options.check_text", "Fix characters & punctuation" },
            { "options.check_layout", "Apply layout formatting (Decree 30 / APA 7)" },
            { "options.info_label", "WHAT THIS STANDARD DOES" },
            { "options.auto.line1", "Auto-detects from signals in the text (you can also pick a standard manually):" },
            { "options.auto.admin", "• Administrative / project documents: national header, “Số:”, “Kính gửi:”, “Nơi nhận:”, document type…" },
            { "options.auto.academic", "• Academic: “Tài liệu tham khảo” / “References”, DOI, (Author, year) citations, “et al.”…" },
            { "options.auto.other", "• Anything else: General rules (V01–V05)." },
            { "options.auto.note", "Formatting is only applied when the result is Administrative or APA 7; ordinary text only gets character and punctuation fixes." },
            { "options.info.rules_heading", "Main rules:" },
            { "options.info.admin_note", "Where the Decree is silent (curly quotes, “và”, comma before “và”…), the General rules apply." },
            { "options.info.apa_note", "APA 7 overrides the General rules: keep “&” in citations/references and use en dashes for ranges; Vietnamese prose still uses “và”." },
            { "options.preview_label", "PREVIEW SUMMARY" },
            { "options.preview_placeholder", "Click “Preview” to see the standard that will be applied, the number of character/punctuation changes, the expected layout blocks and the text after normalization." },
            { "options.preview_text_label", "TEXT AFTER NORMALIZATION (truncated if too long)" },
            { "options.caution", "Note: Gọt Chữ edits the open document directly. Save a copy (Ctrl+S or File → Save a Copy) before applying.\r\nApplying changes the real document; Ctrl+Z undoes the entire run." },
            { "options.btn_close", "Close" },
            { "options.btn_preview", "Preview" },
            { "options.btn_apply", "Apply" },
            { "options.err_no_paragraphs", "No paragraphs found in the selected scope." },
            { "preview.standard_auto", "Standard: {0} (auto-detected)" },
            { "preview.standard_manual", "Standard: {0} (manual)" },
            { "preview.scope", "Scope: {0} · {1} paragraphs." },
            { "preview.signals", "Signals: {0}." },
            { "preview.no_signals", "Signals: no clear administrative or academic signals — using General rules." },
            { "preview.text_prefix", "Characters & punctuation: " },
            { "preview.text_none", "nothing to fix." },
            { "preview.text_off", "disabled." },
            { "preview.changes", "{0} changes: {1}." },
            { "preview.layout_heading", "Expected formatting ({0}):" },
            { "preview.layout_note", "Note: the estimate uses real paragraphs (centred/bold) but is only fully accurate once applied." },
            { "preview.truncated", "… ({0} more characters; preview truncated)" },

            { "guide.admin.short", "A4 · margins T/B 2 cm, left 3 cm, right 1.6 cm · Times New Roman 14 · 1.5 line spacing · 1 cm first-line indent" },
            { "guide.apa.short", "A4 · 2.54 cm margins · Times New Roman 12 · double spacing · 1.27 cm first-line indent · left-aligned" },
            { "guide.general.short", "Dashes → “-” · straight → curly quotes · “&” → “và” · no comma before “và” · curly single quotes for nested quotations" },
            { "guide.general.1", "V01 — em dash (—), en dash (–), minus (−) and other dash variants → short hyphen -." },
            { "guide.general.2", "V02 — straight double quotes \"…\" → curly double quotes “…”." },
            { "guide.general.3", "V03 — “&” → “và” in Vietnamese text; kept in English names/abbreviations such as R&D, Johnson & Johnson." },
            { "guide.general.4", "V04 — remove the comma before “và”: “A, B, và C” → “A, B và C”." },
            { "guide.general.5", "V05 — use curly single quotes ‘…’ for a quotation nested inside double quotes." },
            { "guide.general.6", "Verbatim quotations, code, URLs and English text are not rewritten; some English proper names keep “&” under the detection rule." },
            { "guide.admin.1", "A4 paper; top/bottom margins 2 cm, left 3 cm, right 1.6 cm (defaults within the ranges allowed by the Decree)." },
            { "guide.admin.2", "Times New Roman, black, 14 pt; body text justified, 1.5 line spacing, 6 pt after paragraphs, 1 cm first-line indent." },
            { "guide.admin.3", "Detects and formats: national header (13 bold), motto (14 bold), place/date (14 italic), number/symbol (13), V/v summary (13), document type + “Về việc…” summary (14 bold), Kính gửi, Nơi nhận (12 bold italic; list 11), signing authority (TM./KT./TL./TƯQ./Q. — 14 bold), appendices." },
            { "guide.admin.4", "Page number: centred in the top margin, 13 pt, starting at 1 and hidden on the first page — only added when headers/footers are empty and the document has a single section." },
            { "guide.admin.5", "Does not draw decorative rules or confidentiality/urgency boxes, does not rebuild tables, and does not create signature blocks." },
            { "guide.apa.1", "A4 paper, 2.54 cm (1 in) margins on all sides; Times New Roman 12, black." },
            { "guide.apa.2", "Body text left-aligned (not justified), double-spaced, no extra space before/after paragraphs, 1.27 cm (0.5 in) first-line indent." },
            { "guide.apa.3", "Paragraphs already centred or fully bold are treated as headings and keep their existing alignment/indentation (only font, line spacing and paragraph spacing are normalised)." },
            { "guide.apa.4", "“Tài liệu tham khảo” / “References” heading: centred, bold; following entries get a 1.27 cm hanging indent, left-aligned, double-spaced." },
            { "guide.apa.5", "Page number at top right, 12 pt, on every page — only added when headers/footers are empty and the document has a single section." },
            { "guide.apa.6", "Does not build the title page, heading levels, tables/figures, or the reference list content." },

            { "style.body", "body text" },
            { "style.centered", "centred paragraph" },
            { "style.quoc-hieu", "national header" },
            { "style.tieu-ngu", "national motto" },
            { "style.ngay-thang", "place, date" },
            { "style.so-ky-hieu", "number, symbol" },
            { "style.v-v", "V/v summary" },
            { "style.ten-loai", "document type" },
            { "style.trich-yeu", "“Về việc…” summary" },
            { "style.kinh-gui", "Kính gửi (recipients)" },
            { "style.kinh-gui-item", "Kính gửi recipient line" },
            { "style.noi-nhan", "Nơi nhận (distribution)" },
            { "style.noi-nhan-item", "Nơi nhận list line" },
            { "style.quyen-han", "signing authority" },
            { "style.phu-luc", "Appendix" },
            { "style.phu-luc-tieu-de", "appendix title" },
            { "style.phu-luc-ghi-chu", "appendix note" },
            { "style.apa-body", "APA body paragraph" },
            { "style.apa-heading", "heading (alignment kept)" },
            { "style.apa-ref-heading", "reference list heading" },
            { "style.apa-ref-entry", "reference entry" }
        };
    }
}
