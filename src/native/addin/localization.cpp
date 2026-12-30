#include "localization.h"
#include "../common/util.h"
#include "../core/text_util.h"

namespace loc {

std::wstring g_lang = L"vi";

namespace {

struct Entry
{
    const wchar_t* key;
    const wchar_t* vi;
    const wchar_t* en;
};

const Entry kEntries[] = {
    // --- chung ---
    { L"std.general", L"Quy định chung (V01–V05)", L"General rules (V01–V05)" },
    { L"std.admin", L"Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)", L"Administrative & project documents (Decree 30/2020/NĐ-CP)" },
    { L"std.apa", L"Học thuật (APA 7)", L"Academic (APA 7)" },
    { L"std.custom", L"Thể thức riêng (tùy chỉnh)", L"Custom layout (custom format)" },
    { L"short.general", L"Quy định chung", L"General rules" },
    { L"short.admin", L"NĐ 30/2020/NĐ-CP", L"Decree 30/2020/NĐ-CP" },
    { L"short.apa", L"APA 7", L"APA 7" },
    { L"short.custom", L"Thể thức riêng", L"Custom layout" },
    { L"scope.document", L"toàn bộ tài liệu", L"whole document" },
    { L"scope.selection", L"vùng chọn", L"selection" },
    { L"status.selection", L"Gọt Chữ: chỉ áp dụng cho vùng chọn", L"Gọt Chữ: selection only" },
    { L"status.document", L"Gọt Chữ: áp dụng cho toàn bộ tài liệu", L"Gọt Chữ: whole document" },
    { L"status.selection_track", L"Gọt Chữ: chỉ áp dụng cho vùng chọn · Theo dõi thay đổi: bật", L"Gọt Chữ: selection only · Track changes: on" },
    { L"status.document_track", L"Gọt Chữ: áp dụng cho toàn bộ tài liệu · Theo dõi thay đổi: bật", L"Gọt Chữ: whole document · Track changes: on" },

    // --- lỗi ---
    { L"err.browser_open", L"Không mở được trình duyệt: {0}", L"Could not open the browser: {0}" },
    { L"err.not_connected", L"Chưa kết nối được với Microsoft Word.", L"Not connected to Microsoft Word." },
    { L"err.selection_story", L"Vùng chọn phải nằm trong phần thân tài liệu (không chọn trong header/footer, footnote hay hộp văn bản).", L"The selection must be in the main document body (not in a header/footer, footnote or text box)." },
    { L"err.no_selection", L"Chưa có vùng chọn nào trong tài liệu. Hãy bôi đen đoạn cần Gọt hoặc tắt “Chỉ vùng chọn”.", L"Nothing is selected. Select the text to normalize or turn off “Selection only”." },
    { L"err.no_document", L"Chưa có tài liệu nào đang mở trong Word.", L"No document is open in Word." },
    { L"err.no_document_detail", L"Chưa có tài liệu nào đang mở trong Word. ({0})", L"No document is open in Word. ({0})" },
    { L"err.no_action", L"Hãy chọn ít nhất một việc: sửa ký tự & dấu câu hoặc áp dụng thể thức.", L"Choose at least one action: fix characters & punctuation or apply formatting." },
    { L"err.no_paragraphs", L"Không tìm thấy đoạn văn nào để Gọt.", L"No paragraphs found to normalize." },
    { L"err.position", L"Không xác định được vị trí ký tự cần sửa trong Word. Gọt Chữ chưa thay đổi tài liệu của bạn.", L"Could not locate the exact characters to edit in Word. Gọt Chữ has not changed your document." },
    { L"err.position_mismatch", L"Không xác định được đúng vị trí ký tự cần sửa trong đoạn văn (có thể do field, content control hoặc theo dõi thay đổi). Gọt Chữ chưa thay đổi tài liệu của bạn.", L"Could not verify the exact character positions in a paragraph (possibly due to fields, content controls or tracked changes). Gọt Chữ has not changed your document." },
    { L"err.apply_generic", L"Không thể áp dụng thay đổi vào tài liệu. Tài liệu có thể đang được bảo vệ, chỉ đọc hoặc có nội dung đặc biệt. Chi tiết: {0}", L"Could not apply the changes to the document. The document may be protected, read-only or contain special content. Details: {0}" },
    { L"err.pending_revisions", L"Tài liệu đang có thay đổi chưa được duyệt (Track Changes). Hãy duyệt (Accept) hoặc từ chối (Reject) các thay đổi đó trong thẻ Review trước khi Gọt tiếp.", L"This document has unaccepted tracked changes. Accept or reject them on the Review tab before running Gọt Chữ again." },
    { L"err.all_skipped", L"Tất cả đoạn trong phạm vi đã chọn đều bị bỏ qua (tô nền vàng / bookmark gotchu_skip) — không có gì để Gọt.", L"All paragraphs in the selected scope are skipped (yellow highlight / gotchu_skip bookmark) — nothing to normalize." },

    // --- ghi chú của WordAdapter ---
    { L"note.header_footer_present", L"Header/footer đang có nội dung nên phần thể thức giữ nguyên, không tự thêm số trang để tránh trùng hoặc ghi đè (chỉ sửa ký tự nếu bật tùy chọn “Sửa chữ trong đầu/chân trang có sẵn”).", L"The document already has header/footer content, so layout leaves it unchanged and does not add a page number to avoid duplicates or overwriting (characters are fixed only when “Fix text in existing headers/footers” is enabled)." },
    { L"note.page_number_area_present", L"Vùng đầu/chân trang dành cho số trang đang có nội dung nên giữ nguyên, không tự thêm số trang (thể thức riêng chỉ kiểm tra vùng sẽ chèn số trang).", L"The header/footer area chosen for the page number already has content, so it is left unchanged and no page number is added (custom layout only checks the area where the number would be inserted)." },
    { L"note.multi_section", L"Tài liệu có nhiều section: Gọt Chữ áp dụng khổ giấy/lề cho mọi section nhưng giữ nguyên header/footer hiện có và không tự thêm số trang.", L"This document has multiple sections: Gọt Chữ applies page size/margins to every section but keeps existing headers/footers and does not add page numbers." },
    { L"note.selection_layout", L"Bạn đang áp dụng cho vùng chọn: khổ giấy, lề và số trang không bị thay đổi; chỉ đoạn được chọn được định dạng.", L"You are applying to the selection: page size, margins and page numbers are unchanged; only the selected paragraphs are formatted." },
    { L"note.track_no_revisions", L"Đã bật Theo dõi thay đổi nhưng Word không ghi nhận revision nào (có thể lần Gọt chỉ đổi thiết lập trang hoặc định dạng mà Word không theo dõi).", L"Track Changes was enabled but Word recorded no revisions (the run may only have changed page setup or formatting that Word does not track)." },

    // --- nhãn đếm ---
    { L"count.dash", L"gạch dài → gạch ngắn", L"long dash → short hyphen" },
    { L"count.quote", L"nháy thẳng → nháy cong", L"straight → curly quotes" },
    { L"count.ampersand", L"“&” → “và”", L"“&” → “và”" },
    { L"count.comma", L"bỏ phẩy trước “và”", L"comma removed before “và”" },
    { L"count.pageRange", L"khoảng số → gạch en dash", L"number range → en dash" },
    { L"count.spaces", L"khoảng trắng thừa", L"extra spaces" },
    { L"count.ellipsis", L"dấu ba chấm → …", L"three dots → …" },
    { L"count.bullet", L"gạch đầu dòng → -", L"bullet marker → -" },
    { L"count.tone", L"vị trí dấu thanh", L"tone mark placement" },
    { L"count.date", L"ngày tháng → 05/01", L"date zero-padding" },

    // --- hộp thoại kết quả ---
    { L"result.window_title", L"Gọt Chữ — Kết quả", L"Gọt Chữ — Result" },
    { L"result.title", L"Đã gọt xong", L"All done" },
    { L"result.standard_line", L"Chuẩn: {0} · {1}", L"Standard: {0} · {1}" },
    { L"result.auto_detected", L"Tự động nhận diện: {0}", L"Auto-detected: {0}" },
    { L"result.signals", L"Dấu hiệu: {0}.", L"Signals: {0}." },
    { L"result.no_signals", L"Không thấy dấu hiệu hành chính hay học thuật rõ ràng — dùng Quy định chung.", L"No clear administrative or academic signals — using General rules." },
    { L"result.undo_grouped", L"Nhấn Ctrl+Z để hoàn tác toàn bộ lần Gọt này.", L"Press Ctrl+Z to undo this entire run." },
    { L"result.undo_not_grouped", L"Lưu ý: lần Gọt này chưa gom được vào một bước hoàn tác — hãy kiểm tra trước khi tiếp tục.", L"Note: this run could not be grouped into a single undo step — please check before continuing." },
    { L"result.section_text", L"KÝ TỰ & DẤU CÂU", L"CHARACTERS & PUNCTUATION" },
    { L"result.text_disabled", L"  • Không sửa ký tự & dấu câu (đang tắt).", L"  • Characters & punctuation were not changed (disabled)." },
    { L"result.no_text_changes", L"  • Không có ký tự/dấu câu cần sửa.", L"  • No character or punctuation changes needed." },
    { L"result.replaced", L"  → Đã sửa {0} vị trí trong {1} đoạn (đã kiểm tra {2} đoạn).", L"  → Fixed {0} positions in {1} paragraphs ({2} checked)." },
    { L"result.section_layout", L"THỂ THỨC — {0}", L"FORMATTING — {0}" },
    { L"result.layout_applied", L"  → Đã áp dụng cho toàn bộ đoạn cấp thân tài liệu (bỏ qua định dạng bố cục của đoạn trong bảng).", L"  → Applied to body-level paragraphs (table paragraph layout left unchanged)." },
    { L"result.custom_layout", L"  → Thiết lập: {0}", L"  → Settings: {0}" },
    { L"result.section_notes", L"GHI CHÚ", L"NOTES" },
    { L"result.general_note", L"Ghi chú chung: chỉ ký tự đích được thay đổi; định dạng xung quanh (in đậm/nghiêng/cỡ chữ/màu) được giữ nguyên. Chú thích chân trang, chú thích cuối trang và hộp chữ/hình khối được sửa ký tự (không áp thể thức); đầu/chân trang có sẵn chỉ sửa ký tự khi bật tùy chọn. Không xử lý comment hay tracked changes có sẵn.", L"Note: only the target characters are changed; surrounding formatting (bold/italic/size/colour) is preserved. Footnotes, endnotes and text boxes/shapes get character fixes only (no layout formatting); existing headers/footers get character fixes only when the option is enabled. Comments and existing tracked changes are not processed." },
    { L"result.one_note", L"  • {0}", L"  • {0}" },
    { L"result.section_track", L"THEO DÕI THAY ĐỔI (TRACK CHANGES)", L"TRACK CHANGES" },
    { L"result.track_recorded", L"  → Đã ghi {0} thay đổi thành revision của Word. Duyệt trong thẻ Review (Accept/Reject từng chỗ); trạng thái Track Changes đã được khôi phục như trước khi Gọt.", L"  → Recorded {0} changes as Word revisions. Review them on the Review tab (Accept/Reject); Track Changes has been restored to its previous state." },
    { L"result.track_word_was_on", L"  → Word đang bật Track Changes nên {0} thay đổi được ghi thành revision; duyệt trong thẻ Review.", L"  → Word's Track Changes was on, so {0} changes were recorded as revisions; review them on the Review tab." },
    { L"result.undo_grouped_tracked", L"Đã ghi thay đổi thành revision — duyệt trong thẻ Review. Ctrl+Z hoàn tác toàn bộ lần Gọt này.", L"Changes were recorded as revisions — review them on the Review tab. Press Ctrl+Z to undo this entire run." },
    { L"result.undo_not_grouped_tracked", L"Đã ghi thay đổi thành revision — duyệt trong thẻ Review. Lưu ý: lần Gọt này chưa gom được vào một bước hoàn tác.", L"Changes were recorded as revisions — review them on the Review tab. Note: this run could not be grouped into a single undo step." },
    { L"result.nothing_written", L"Không có thay đổi nào được ghi vào tài liệu.", L"No changes were written to the document." },
    { L"result.skipped", L"Đã bỏ qua {0} đoạn được tô nền vàng hoặc đánh dấu bookmark gotchu_skip — không sửa ký tự hay thể thức.", L"Skipped {0} paragraphs marked with yellow highlight or the gotchu_skip bookmark — no text or layout changes." },

    // --- hộp thoại tùy chọn ---
    { L"options.window_title", L"Gọt Chữ — Tùy chọn & Xem trước", L"Gọt Chữ — Options & Preview" },
    { L"options.title", L"Gọt Chữ — Tùy chọn & Xem trước", L"Gọt Chữ — Options & Preview" },
    { L"options.subtitle", L"Chọn chuẩn, phạm vi và quy tắc; xem trước văn bản rồi áp dụng. Hộp thoại này chưa sửa tài liệu.", L"Choose the standard, scope and rules; preview the text, then apply. This dialog has not changed the document." },
    { L"options.standard_label", L"CHUẨN ÁP DỤNG", L"STANDARD" },
    { L"options.standard.auto", L"Tự động nhận diện (khuyên dùng)", L"Auto-detect (recommended)" },
    { L"options.standard.general", L"Quy định chung — V01 đến V05", L"General rules — V01 to V05" },
    { L"options.standard.admin", L"Hành chính & hồ sơ dự án — NĐ 30/2020/NĐ-CP", L"Administrative & project documents — Decree 30/2020/NĐ-CP" },
    { L"options.standard.apa", L"Học thuật — APA 7", L"Academic — APA 7" },
    { L"options.standard.custom", L"Thể thức riêng (tùy chỉnh)", L"Custom layout (custom format)" },
    { L"options.scope_label", L"PHẠM VI", L"SCOPE" },
    { L"options.scope.document", L"Toàn bộ tài liệu", L"Whole document" },
    { L"options.scope.selection", L"Vùng chọn (đoạn giao vùng bôi đen)", L"Selection (touched paragraphs)" },
    { L"options.what_label", L"LÀM GÌ?", L"WHAT TO DO" },
    { L"options.check_text", L"Sửa ký tự & dấu câu", L"Fix characters & punctuation" },
    { L"options.check_layout", L"Áp dụng thể thức (NĐ 30 / APA 7 / riêng)", L"Apply layout (Decree 30 / APA 7 / Custom)" },
    { L"options.check_track", L"Theo dõi thay đổi (Track Changes)", L"Track changes (record as revisions)" },
    { L"options.track_hint", L"Bật: ghi thay đổi thành revision của Word để duyệt Accept/Reject trong thẻ Review; trạng thái Track Changes được khôi phục sau khi Gọt.", L"On: record changes as Word revisions to accept/reject on the Review tab; Track Changes is restored afterwards." },
    { L"options.skip_label", L"BỎ QUA (không sửa ký tự/thể thức)", L"SKIP (no text or layout changes)" },
    { L"options.check_skip_yellow", L"Bỏ qua đoạn tô nền vàng", L"Skip yellow-highlighted paragraphs" },
    { L"options.check_skip_bookmark", L"Bỏ qua đoạn có bookmark gotchu_skip", L"Skip paragraphs with bookmark gotchu_skip" },
    { L"options.protected_label", L"TỪ ĐIỂN BẢO VỆ — mỗi dòng một từ/cụm luôn giữ nguyên (không phân biệt hoa/thường; # = ghi chú)", L"PROTECTED TERMS — one word/phrase per line, kept unchanged (case-insensitive; # = comment)" },
    { L"options.preset_label", L"PRESET", L"PRESET" },
    { L"options.preset.custom", L"— Tùy chỉnh —", L"— Custom —" },
    { L"options.preset.default", L"Mặc định", L"Default" },
    { L"options.preset.btn_save", L"Lưu thành preset…", L"Save as preset…" },
    { L"options.preset.btn_delete", L"Xóa preset", L"Delete preset" },
    { L"options.preset.btn_save_default", L"Lưu làm mặc định", L"Save as default" },
    { L"options.preset.btn_restore", L"Khôi phục mặc định", L"Restore defaults" },
    { L"options.preset.saved", L"Đã lưu preset “{0}”.", L"Preset “{0}” saved." },
    { L"options.preset.deleted", L"Đã xóa preset “{0}”.", L"Preset “{0}” deleted." },
    { L"options.preset.saved_default", L"Đã lưu thiết lập hiện tại làm mặc định.", L"Current settings saved as the default." },
    { L"options.preset.restored", L"Đã khôi phục thiết lập mặc định. Các preset đã lưu vẫn được giữ nguyên.", L"Default settings restored. Saved presets are kept." },
    { L"options.preset.restore_confirm", L"Khôi phục thiết lập mặc định về ban đầu (tự động nhận diện, toàn bộ tài liệu, bật sửa ký tự/thể thức/bỏ qua)? Các preset đã lưu vẫn được giữ nguyên.", L"Restore the default settings to factory values (auto-detect, whole document, fix characters/layout/skip all on)? Saved presets are kept." },
    { L"options.preset.delete_confirm", L"Xóa preset “{0}”?", L"Delete preset “{0}”?" },
    { L"options.preset.not_deletable", L"Chỉ có thể xóa preset đã lưu (không xóa Mặc định/Tùy chỉnh).", L"Only saved presets can be deleted (Default/Custom cannot)." },
    { L"options.preset.overwrite_confirm", L"Preset “{0}” đã tồn tại. Ghi đè bằng thiết lập hiện tại?", L"Preset “{0}” already exists. Overwrite it with the current settings?" },
    { L"options.preset.max", L"Đã đạt số preset tối đa (30). Hãy xóa bớt preset trước.", L"Maximum number of presets reached (30). Delete one first." },
    { L"options.preset.name_title", L"Lưu preset", L"Save preset" },
    { L"options.preset.name_heading", L"Đặt tên cho preset", L"Name this preset" },
    { L"options.preset.name_label", L"Tên preset:", L"Preset name:" },
    { L"options.preset.name_hint", L"Ví dụ: Văn bản cơ quan, Tiểu luận APA… (tối đa 60 ký tự)", L"For example: Office documents, APA paper… (up to 60 characters)" },
    { L"options.preset.name_empty", L"Hãy nhập tên preset.", L"Enter a preset name." },
    { L"options.preset.name_reserved", L"Tên này dành riêng cho giao diện. Hãy chọn tên khác.", L"This name is reserved by the interface. Choose another name." },
    { L"options.preset.dialog_save", L"Lưu", L"Save" },
    { L"options.preset.dialog_cancel", L"Hủy", L"Cancel" },
    { L"options.preset.suggest.auto", L"Gọt nhanh mặc định", L"Default quick" },
    { L"options.preset.suggest.general", L"Quy định chung", L"General rules" },
    { L"options.preset.suggest.admin", L"Văn bản cơ quan", L"Office documents" },
    { L"options.preset.suggest.apa", L"Tiểu luận APA", L"APA paper" },
    { L"options.preset.suggest.custom", L"Thể thức riêng", L"Custom layout" },
    { L"preset.builtin.office", L"Văn bản cơ quan", L"Office documents" },
    { L"preset.builtin.apa", L"Tiểu luận APA", L"APA paper" },
    { L"menu.preset.default", L"Áp dụng thiết lập mặc định", L"Apply default settings" },
    { L"menu.preset.manage", L"Quản lý preset…", L"Manage presets…" },
    { L"options.info_label", L"CHUẨN NÀY LÀM GÌ?", L"WHAT THIS STANDARD DOES" },
    { L"options.auto.line1", L"Tự động nhận diện theo dấu hiệu trong văn bản (có thể chọn tay nếu muốn):", L"Auto-detects from signals in the text (you can also pick a standard manually):" },
    { L"options.auto.admin", L"• Hành chính / hồ sơ dự án: Quốc hiệu, “Số:”, “Kính gửi:”, “Nơi nhận:”, tên loại văn bản…", L"• Administrative / project documents: national header, “Số:”, “Kính gửi:”, “Nơi nhận:”, document type…" },
    { L"options.auto.academic", L"• Học thuật: “Tài liệu tham khảo” / “References”, DOI, trích dẫn (Tác giả, năm), “et al.”…", L"• Academic: “Tài liệu tham khảo” / “References”, DOI, (Author, year) citations, “et al.”…" },
    { L"options.auto.other", L"• Còn lại: Quy định chung (V01–V05).", L"• Anything else: General rules (V01–V05)." },
    { L"options.auto.note", L"Thể thức chỉ được áp dụng khi kết quả là Hành chính hoặc APA 7; văn bản thường chỉ sửa ký tự & dấu câu. Muốn áp thể thức riêng, chọn “Thể thức riêng (tùy chỉnh)” hoặc sửa một mục trong tab Thể thức riêng.", L"Formatting is only applied when the result is Administrative or APA 7; ordinary text only gets character and punctuation fixes. To apply your own layout, pick “Custom layout (custom format)” or edit any field in the Custom layout tab." },
    { L"options.info.rules_heading", L"Quy tắc chính:", L"Main rules:" },
    { L"options.info.admin_note", L"Chỗ Nghị định không quy định (nháy cong, “và”, phẩy trước “và”…) dùng Quy định chung.", L"Where the Decree is silent (curly quotes, “và”, comma before “và”…), the General rules apply." },
    { L"options.info.apa_note", L"APA 7 thắng Quy định chung: giữ “&” trong trích dẫn/danh mục, dùng en dash cho khoảng trang; câu văn xuôi tiếng Việt vẫn dùng “và”.", L"APA 7 overrides the General rules: keep “&” in citations/references and use en dashes for ranges; Vietnamese prose still uses “và”." },
    { L"options.preview_label", L"KẾT QUẢ XEM TRƯỚC", L"PREVIEW SUMMARY" },
    { L"options.preview_placeholder", L"Bấm “Xem trước” để xem chuẩn sẽ áp dụng, số thay đổi ký tự/dấu câu, các khối thể thức dự kiến và văn bản sau khi Gọt.", L"Click “Preview” to see the standard that will be applied, the number of character/punctuation changes, the expected layout blocks and the text after normalization." },
    { L"options.preview_text_label", L"VĂN BẢN SAU KHI GỌT (rút gọn nếu quá dài)", L"TEXT AFTER NORMALIZATION (truncated if too long)" },
    { L"options.caution", L"Lưu ý: Gọt Chữ sửa trực tiếp tài liệu đang mở. Hãy lưu bản sao (Ctrl+S hoặc File → Save a Copy) trước khi Áp dụng.\r\nÁp dụng sẽ sửa tài liệu thật; Ctrl+Z hoàn tác toàn bộ lần Gọt này.", L"Note: Gọt Chữ edits the open document directly. Save a copy (Ctrl+S or File → Save a Copy) before applying.\r\nApplying changes the real document; Ctrl+Z undoes the entire run." },
    { L"options.btn_close", L"Đóng", L"Close" },
    { L"options.btn_preview", L"Xem trước", L"Preview" },
    { L"options.btn_apply", L"Áp dụng", L"Apply" },
    { L"options.btn_copy", L"Sao chép báo cáo", L"Copy report" },
    { L"options.copy_empty", L"Hãy bấm “Xem trước” để tạo báo cáo trước.", L"Click “Preview” to build the report first." },
    { L"options.copy_done", L"Đã sao chép báo cáo vào clipboard.", L"Report copied to the clipboard." },
    { L"options.copy_failed", L"Không sao chép được vào clipboard.", L"Could not copy to the clipboard." },
    { L"options.tab.preview", L"Xem trước", L"Preview" },
    { L"options.tab.details", L"Chi tiết thay đổi", L"Change details" },
    { L"options.tab.protected", L"Từ điển bảo vệ", L"Protected terms" },
    { L"options.tab.rules", L"Quy tắc thêm", L"Extra rules" },
    { L"options.tab.custom", L"Thể thức riêng", L"Custom layout" },
    { L"options.custom.heading", L"THỂ THỨC RIÊNG — KHỔ GIẤY, LỀ, PHÔNG, GIÃN DÒNG, SỐ TRANG", L"CUSTOM LAYOUT — PAGE, MARGINS, FONT, SPACING, PAGE NUMBER" },
    { L"options.custom.page", L"Khổ giấy", L"Paper size" },
    { L"options.custom.page.a4", L"A4 — 21 × 29,7 cm", L"A4 — 21 × 29.7 cm" },
    { L"options.custom.page.a5", L"A5 — 14,8 × 21 cm", L"A5 — 14.8 × 21 cm" },
    { L"options.custom.page.letter", L"Letter — 21,59 × 27,94 cm", L"Letter — 21.59 × 27.94 cm" },
    { L"options.custom.page.legal", L"Legal — 21,59 × 35,56 cm", L"Legal — 21.59 × 35.56 cm" },
    { L"options.custom.page.custom", L"Tùy chỉnh", L"Custom" },
    { L"options.custom.width", L"Rộng (cm)", L"Width (cm)" },
    { L"options.custom.height", L"Cao (cm)", L"Height (cm)" },
    { L"options.custom.margin_top", L"Lề trên (cm)", L"Top margin (cm)" },
    { L"options.custom.margin_bottom", L"Lề dưới (cm)", L"Bottom margin (cm)" },
    { L"options.custom.margin_left", L"Lề trái (cm)", L"Left margin (cm)" },
    { L"options.custom.margin_right", L"Lề phải (cm)", L"Right margin (cm)" },
    { L"options.custom.header_distance", L"Cách đầu trang (cm)", L"Header distance (cm)" },
    { L"options.custom.footer_distance", L"Cách chân trang (cm)", L"Footer distance (cm)" },
    { L"options.custom.font", L"Phông chữ", L"Font" },
    { L"options.custom.font_size", L"Cỡ chữ (pt)", L"Font size (pt)" },
    { L"options.custom.line_spacing", L"Giãn dòng (lần)", L"Line spacing (multiple)" },
    { L"options.custom.align", L"Canh lề", L"Alignment" },
    { L"options.custom.align.left", L"Trái", L"Left" },
    { L"options.custom.align.center", L"Giữa", L"Center" },
    { L"options.custom.align.right", L"Phải", L"Right" },
    { L"options.custom.align.justify", L"Đều hai bên", L"Justify" },
    { L"options.custom.indent", L"Thụt đầu dòng (cm, âm = treo)", L"First-line indent (cm, negative = hanging)" },
    { L"options.custom.space_before", L"Trước đoạn (pt)", L"Space before (pt)" },
    { L"options.custom.space_after", L"Sau đoạn (pt)", L"Space after (pt)" },
    { L"options.custom.page_number", L"Vị trí số trang", L"Page number position" },
    { L"options.custom.pagenum.none", L"Không đánh số trang", L"No page numbers" },
    { L"options.custom.pagenum.header_left", L"Đầu trang — trái", L"Header — left" },
    { L"options.custom.pagenum.header_center", L"Đầu trang — giữa", L"Header — centre" },
    { L"options.custom.pagenum.header_right", L"Đầu trang — phải", L"Header — right" },
    { L"options.custom.pagenum.footer_left", L"Chân trang — trái", L"Footer — left" },
    { L"options.custom.pagenum.footer_center", L"Chân trang — giữa", L"Footer — centre" },
    { L"options.custom.pagenum.footer_right", L"Chân trang — phải", L"Footer — right" },
    { L"options.custom.hide_first", L"Ẩn số trang ở trang đầu", L"Hide page number on the first page" },
    { L"options.custom.note", L"Sửa bất kỳ mục nào sẽ chuyển chuẩn sang Thể thức riêng. Đặt Rộng > Cao để xoay ngang; nhập số thập phân bằng dấu chấm hoặc phẩy. Đoạn đã canh giữa được giữ canh giữa; đoạn trong bảng/đoạn bỏ qua không đổi.", L"Editing any field switches the standard to Custom layout. Set Width > Height for landscape; decimals may use a dot or comma. Already-centred paragraphs stay centred; table/skipped paragraphs are left unchanged." },
    { L"options.custom.err.range", L"Giá trị ở mục “{0}” không hợp lệ — hãy nhập số từ {1} đến {2}.", L"Invalid value for “{0}” — enter a number between {1} and {2}." },
    { L"options.custom.err.font", L"Hãy nhập tên phông chữ (không để trống).", L"Enter a font name (cannot be empty)." },
    { L"options.custom.err.margins", L"Lề quá lớn so với khổ giấy — vùng nội dung phải còn ít nhất 1 cm theo cả hai chiều (trái + phải, trên + dưới).", L"Margins are too large for the page size — at least 1 cm of content width and height must remain (left + right, top + bottom)." },
    { L"options.info.custom_note", L"Thể thức riêng đang dùng: {0}.", L"Current custom layout: {0}." },
    { L"custom.summary.page", L"khổ {0} × {1} cm", L"page {0} × {1} cm" },
    { L"custom.summary.margins", L"lề T/B/Tr/P {0}/{1}/{2}/{3} cm", L"margins T/B/L/R {0}/{1}/{2}/{3} cm" },
    { L"custom.summary.font", L"{0} {1} pt", L"{0} {1} pt" },
    { L"custom.summary.line", L"giãn dòng {0} lần", L"line spacing {0}×" },
    { L"custom.summary.indent", L"thụt đầu dòng {0} cm", L"first-line indent {0} cm" },
    { L"custom.summary.align", L"canh {0}", L"alignment {0}" },
    { L"custom.summary.spacing", L"trước đoạn {0} pt, sau đoạn {1} pt", L"space before {0} pt, after {1} pt" },
    { L"custom.summary.page_number", L"số trang: {0}", L"page number: {0}" },
    { L"custom.summary.no_page_number", L"không đánh số trang", L"no page numbers" },
    { L"custom.summary.hide_first", L"ẩn số trang ở trang đầu", L"hide page number on the first page" },
    { L"preview.custom_layout", L"Thể thức riêng: {0}.", L"Custom layout: {0}." },
    { L"options.rules.heading", L"QUY TẮC TÙY CHỌN V06–V10 — MẶC ĐỊNH TẮT", L"OPTIONAL RULES V06–V10 — OFF BY DEFAULT" },
    { L"options.rules.v06", L"V06 — Khoảng trắng thừa", L"V06 — Extra spaces" },
    { L"options.rules.v06.desc", L"Bỏ space thừa trước dấu câu, trong ngoặc (sau “(” và trước “)”), nhiều space liền nhau và cuối đoạn.", L"Removes extra spaces before punctuation, inside brackets (after “(” and before “)”), repeated spaces and trailing spaces." },
    { L"options.rules.v07", L"V07 — Dấu ba chấm", L"V07 — Ellipsis" },
    { L"options.rules.v07.desc", L"Ba dấu chấm (...) → dấu ba chấm đơn (…).", L"Three dots (...) → single ellipsis character (…)." },
    { L"options.rules.v08", L"V08 — Gạch đầu dòng", L"V08 — Bullet markers" },
    { L"options.rules.v08.desc", L"Thống nhất •, ▪, + ở đầu đoạn thành - (nhất là cho văn bản NĐ 30).", L"Unifies •, ▪, + at the start of a paragraph to - (especially for Decree 30 documents)." },
    { L"options.rules.v09", L"V09 — Vị trí dấu thanh", L"V09 — Tone mark placement" },
    { L"options.rules.v09.desc", L"Chọn kiểu cũ (hoà, thuỷ, khoẻ) hoặc kiểu mới (hòa, thủy, khỏe); mặc định giữ nguyên.", L"Choose old style (hoà, thuỷ, khoẻ) or new style (hòa, thủy, khỏe); kept as-is by default." },
    { L"options.rules.v09.keep", L"Giữ nguyên (mặc định)", L"Keep as-is (default)" },
    { L"options.rules.v09.old", L"Kiểu cũ: hoà, thuỷ, khoẻ", L"Old style: hoà, thuỷ, khoẻ" },
    { L"options.rules.v09.new", L"Kiểu mới: hòa, thủy, khỏe", L"New style: hòa, thủy, khỏe" },
    { L"options.rules.v10", L"V10 — Ngày tháng NĐ 30", L"V10 — Decree 30 dates" },
    { L"options.rules.v10.desc", L"Ngày 5 tháng 1 năm 2026 → ngày 05 tháng 01 năm 2026.", L"Ngày 5 tháng 1 năm 2026 → ngày 05 tháng 01 năm 2026." },
    { L"options.rules.note", L"Các quy tắc này tách riêng vì có thể đổi văn phong/ký tự ngoài V01–V05; chỉ bật khi bạn thực sự muốn. Quy tắc đang bật được tính vào Xem trước, Chi tiết thay đổi, Áp dụng, Gọt nhanh và preset.", L"These rules are separate because they can change style/characters beyond V01–V05; enable only when you really want them. Enabled rules apply to Preview, Change details, Apply, Quick normalize and presets." },
    { L"options.preview_legend", L"Xanh = phần thêm · Đỏ gạch ngang = phần bỏ · Tối đa 30.000 ký tự", L"Green = added · Red strikethrough = removed · Up to 30,000 characters" },
    { L"options.preview_legend_plain", L"Xem trước dạng văn bản thuần (không tô màu) · Tối đa 30.000 ký tự", L"Plain-text preview (no colours) · Up to 30,000 characters" },
    { L"options.details_empty", L"Bấm “Xem trước” để xem danh sách thay đổi theo đoạn và quy tắc.", L"Click “Preview” to list changes by paragraph and rule." },
    { L"options.details_none", L"Không có thay đổi ký tự/dấu câu hay thể thức.", L"No character, punctuation or formatting changes." },
    { L"options.details_more", L"… và còn {0} thay đổi khác (rút gọn danh sách).", L"… and {0} more changes (list truncated)." },
    { L"options.details_para", L"Đoạn {0} — {1} thay đổi:", L"Paragraph {0} — {1} change(s):" },
    { L"options.details_line", L"  • [{0}] Trước: [{1}] → Sau: [{2}]", L"  • [{0}] Before: [{1}] → After: [{2}]" },
    { L"options.details_layout_line", L"  • Đoạn {0} — {1}", L"  • Paragraph {0} — {1}" },
    { L"options.details_extra", L"{0} — {1} thay đổi:", L"{0} — {1} change(s):" },
    { L"options.details_empty_cell", L"(trống)", L"(empty)" },
    { L"options.check_headers_footers", L"Sửa chữ trong đầu/chân trang có sẵn", L"Fix text in existing headers/footers" },
    { L"origin.footnote", L"Chú thích chân trang {0}", L"Footnote {0}" },
    { L"origin.endnote", L"Chú thích cuối trang {0}", L"Endnote {0}" },
    { L"origin.textbox", L"Hộp chữ/hình khối {0}", L"Text box/shape {0}" },
    { L"origin.header", L"Đầu trang (mục {0})", L"Header (section {0})" },
    { L"origin.header.first", L"Đầu trang trang đầu (mục {0})", L"First-page header (section {0})" },
    { L"origin.header.even", L"Đầu trang trang chẵn (mục {0})", L"Even-page header (section {0})" },
    { L"origin.footer", L"Chân trang (mục {0})", L"Footer (section {0})" },
    { L"origin.footer.first", L"Chân trang trang đầu (mục {0})", L"First-page footer (section {0})" },
    { L"origin.footer.even", L"Chân trang trang chẵn (mục {0})", L"Even-page footer (section {0})" },
    { L"extras.part.footnote", L"chú thích chân trang: {0} đoạn", L"footnotes: {0} paragraph(s)" },
    { L"extras.part.endnote", L"chú thích cuối trang: {0} đoạn", L"endnotes: {0} paragraph(s)" },
    { L"extras.part.textbox", L"hộp chữ/hình khối: {0}", L"text boxes/shapes: {0}" },
    { L"extras.part.headerfooter", L"đầu/chân trang: {0} đoạn", L"headers/footers: {0} paragraph(s)" },
    { L"extras.part.skipped", L"bỏ qua (tô vàng): {0} đoạn", L"skipped (yellow highlight): {0} paragraph(s)" },
    { L"preview.extras_line", L"Vùng mở rộng: {0}.", L"Extra areas: {0}." },
    { L"result.section_extras", L"VÙNG MỞ RỘNG (CHÚ THÍCH, HÌNH KHỐI, ĐẦU/CHÂN TRANG)", L"EXTRA AREAS (FOOTNOTES, SHAPES, HEADERS/FOOTERS)" },
    // --- Gọt hàng loạt ---
    { L"batch.window_title", L"Gọt Chữ — Gọt hàng loạt", L"Gọt Chữ — Batch normalize" },
    { L"batch.title", L"Gọt hàng loạt", L"Batch normalize" },
    { L"batch.subtitle", L"Chọn nhiều tệp .docx hoặc cả thư mục, chọn chuẩn rồi Gọt và lưu bản sao (hậu tố -gotchu) hoặc ghi đè có xác nhận.", L"Pick multiple .docx files or a folder, choose a standard, then normalize and save -gotchu copies or overwrite." },
    { L"batch.files_label", L"TỆP CẦN GỌT (.docx)", L"FILES TO NORMALIZE (.docx)" },
    { L"batch.file_filter", L"Tài liệu Word (*.docx)\0*.docx\0", L"Word documents (*.docx)\0*.docx\0" },
    { L"batch.btn_add_files", L"Thêm tệp…", L"Add files…" },
    { L"batch.btn_add_folder", L"Thêm thư mục…", L"Add folder…" },
    { L"batch.btn_clear", L"Xóa hết", L"Clear" },
    { L"batch.chk_recurse", L"Gồm cả thư mục con khi thêm thư mục", L"Include subfolders when adding a folder" },
    { L"batch.std_label", L"CHUẨN ÁP DỤNG", L"STANDARD" },
    { L"batch.rules_label", L"QUY TẮC THÊM (mặc định tắt)", L"EXTRA RULES (off by default)" },
    { L"batch.save_label", L"KIỂU LƯU", L"SAVE MODE" },
    { L"batch.rad_copy", L"Lưu bản sao cạnh tệp gốc (hậu tố -gotchu)", L"Save a copy next to the original (-gotchu suffix)" },
    { L"batch.rad_overwrite", L"Ghi đè tệp gốc (có xác nhận)", L"Overwrite the original file (with confirmation)" },
    { L"batch.save_hint", L"Bản sao: <tên>-gotchu.docx cùng thư mục. Tệp không có thay đổi sẽ được bỏ qua (không tạo bản sao / không ghi đè).", L"Copy mode writes <name>-gotchu.docx in the same folder. Files with no changes are skipped (no copy / no overwrite)." },
    { L"batch.result_label", L"KẾT QUẢ", L"RESULTS" },
    { L"batch.result_placeholder", L"Chưa chạy. Thêm tệp hoặc thư mục rồi bấm “Gọt hàng loạt”.", L"Not run yet. Add files or a folder, then click “Batch normalize”." },
    { L"batch.btn_start", L"Gọt hàng loạt", L"Batch normalize" },
    { L"batch.btn_close", L"Đóng", L"Close" },
    { L"batch.status_idle", L"Chưa chọn tệp.", L"No files selected." },
    { L"batch.status_files", L"{0} tệp trong danh sách.", L"{0} file(s) in the list." },
    { L"batch.status_running", L"Đang xử lý {0}/{1}: {2}", L"Processing {0}/{1}: {2}" },
    { L"batch.status_done", L"Xong: {0} tệp — {1} thành công, {2} lỗi.", L"Done: {0} file(s) — {1} succeeded, {2} failed." },
    { L"batch.line.ok_copy", L"✓ {0} → {1} ({2})", L"✓ {0} → {1} ({2})" },
    { L"batch.line.ok_overwrite", L"✓ {0} (đã ghi đè, {1})", L"✓ {0} (overwritten, {1})" },
    { L"batch.line.no_change", L"• {0} (không có thay đổi — bỏ qua)", L"• {0} (no changes — skipped)" },
    { L"batch.line.error", L"✗ {0}: {1}", L"✗ {0}: {1}" },
    { L"batch.detail.replacements", L"{0} vị trí đã sửa", L"{0} replacements" },
    { L"batch.detail.layout", L"có áp thể thức", L"layout applied" },
    { L"batch.confirm_overwrite", L"Ghi đè sẽ thay thế trực tiếp {0} tệp gốc và không thể hoàn tác nếu chưa sao lưu.\r\n\r\nTiếp tục ghi đè?", L"Overwriting will replace {0} original file(s) directly and cannot be undone unless backed up.\r\n\r\nContinue?" },
    { L"batch.err_no_files", L"Hãy thêm ít nhất một tệp .docx hoặc thư mục.", L"Add at least one .docx file or folder." },
    { L"batch.err_no_docx", L"Không tìm thấy tệp .docx nào trong thư mục đã chọn.", L"No .docx files found in the selected folder." },
    { L"batch.err_no_action_file", L"Không có việc để làm với chuẩn đã nhận diện (đang tắt sửa ký tự và chuẩn không áp thể thức).", L"Nothing to do for the detected standard (character fixes are off and the standard has no layout)." },
    { L"batch.err_open_in_word", L"Tệp đang được mở trong Word — hãy đóng tệp trước khi Gọt hàng loạt.", L"The file is open in Word — close it before batch normalizing." },
    { L"batch.err_out_open", L"Tệp bản sao đang được mở trong Word: {0}", L"The copy file is open in Word: {0}" },
    { L"batch.err_not_active", L"Không kích hoạt được tài liệu vừa mở.", L"Could not activate the opened document." },
    { L"batch.err_missing", L"Không tìm thấy tệp.", L"File not found." },
    { L"batch.err_readonly", L"Tệp chỉ đọc — không thể ghi đè (hãy bỏ thuộc tính chỉ đọc hoặc chọn lưu bản sao).", L"The file is read-only — cannot overwrite (clear the read-only attribute or choose copy mode)." },
    { L"batch.err_locked", L"Tệp đang được chương trình khác sử dụng.", L"The file is in use by another program." },
    { L"batch.err_access", L"Không có quyền đọc tệp.", L"No permission to read the file." },
    { L"batch.err_not_docx", L"Không phải tệp .docx hợp lệ (hoặc tệp đã đặt mật khẩu / bị mã hóa).", L"Not a valid .docx file (or the file is password-protected / encrypted)." },
    { L"batch.err_save", L"Không lưu được tệp kết quả: {0}", L"Could not save the result file: {0}" },
    { L"batch.err_open", L"Không mở được tệp: {0}", L"Could not open the file: {0}" },
    { L"rule.v01", L"V01 — gạch dài → gạch ngắn", L"V01 — long dash → short hyphen" },
    { L"rule.v02", L"V02 — nháy thẳng → nháy cong", L"V02 — straight → curly quotes" },
    { L"rule.v03", L"V03 — “&” → “và”", L"V03 — “&” → “và”" },
    { L"rule.v04", L"V04 — bỏ phẩy trước “và”", L"V04 — remove comma before “và”" },
    { L"rule.v05", L"V05 — nháy đơn cong (trích lồng)", L"V05 — curly single quote (nested)" },
    { L"rule.apa", L"APA — khoảng số → gạch en dash", L"APA — number range → en dash" },
    { L"rule.v06", L"V06 — khoảng trắng thừa", L"V06 — extra spaces" },
    { L"rule.v07", L"V07 — dấu ba chấm → …", L"V07 — ellipsis → …" },
    { L"rule.v08", L"V08 — gạch đầu dòng → -", L"V08 — bullet marker → -" },
    { L"rule.v09", L"V09 — vị trí dấu thanh", L"V09 — tone mark placement" },
    { L"rule.v10", L"V10 — ngày tháng NĐ 30", L"V10 — Decree 30 dates" },
    { L"rule.other", L"Khác", L"Other" },
    { L"copy.report_title", L"Gọt Chữ — Báo cáo xem trước", L"Gọt Chữ — Preview report" },
    { L"copy.section_details", L"CHI TIẾT THAY ĐỔI", L"CHANGE DETAILS" },
    { L"copy.section_final", L"VĂN BẢN SAU KHI GỌT", L"TEXT AFTER NORMALIZATION" },
    { L"options.err_no_paragraphs", L"Không tìm thấy đoạn văn nào trong phạm vi đã chọn.", L"No paragraphs found in the selected scope." },
    { L"preview.standard_auto", L"Chuẩn áp dụng: {0} (tự động nhận diện)", L"Standard: {0} (auto-detected)" },
    { L"preview.standard_manual", L"Chuẩn áp dụng: {0} (chọn tay)", L"Standard: {0} (manual)" },
    { L"preview.scope", L"Phạm vi: {0} · {1} đoạn.", L"Scope: {0} · {1} paragraphs." },
    { L"preview.track_on", L"Theo dõi thay đổi: BẬT — các thay đổi sẽ được ghi thành revision của Word để duyệt Accept/Reject.", L"Track changes: ON — changes will be recorded as Word revisions for Accept/Reject review." },
    { L"preview.skipped", L"Bỏ qua: {0} đoạn (tô nền vàng / bookmark gotchu_skip).", L"Skipped: {0} paragraphs (yellow highlight / gotchu_skip bookmark)." },
    { L"preview.protected", L"Từ điển bảo vệ: {0} từ/cụm luôn giữ nguyên.", L"Protected terms: {0} words/phrases kept unchanged." },
    { L"preview.extra_rules", L"Quy tắc thêm: {0}.", L"Extra rules: {0}." },
    { L"preview.extra.tone_old", L"V09 kiểu cũ", L"V09 old style" },
    { L"preview.extra.tone_new", L"V09 kiểu mới", L"V09 new style" },
    { L"preview.signals", L"Dấu hiệu: {0}.", L"Signals: {0}." },
    { L"preview.no_signals", L"Dấu hiệu: không có dấu hiệu hành chính/học thuật rõ ràng — dùng Quy định chung.", L"Signals: no clear administrative or academic signals — using General rules." },
    { L"preview.text_prefix", L"Ký tự & dấu câu: ", L"Characters & punctuation: " },
    { L"preview.text_none", L"không có gì cần sửa.", L"nothing to fix." },
    { L"preview.text_off", L"đang tắt.", L"disabled." },
    { L"preview.changes", L"{0} thay đổi: {1}.", L"{0} changes: {1}." },
    { L"preview.layout_heading", L"Thể thức dự kiến ({0}):", L"Expected formatting ({0}):" },
    { L"preview.layout_note", L"Lưu ý: ước tính thể thức dựa trên đoạn thật (canh giữa/in đậm) nhưng chỉ chính xác hoàn toàn khi Áp dụng.", L"Note: the estimate uses real paragraphs (centred/bold) but is only fully accurate once applied." },
    { L"preview.truncated", L"… (còn {0} ký tự; bản xem trước đã rút gọn)", L"… ({0} more characters; preview truncated)" },

    // --- mô tả chuẩn ---
    { L"guide.admin.short", L"A4 · lề T/D 2 cm, trái 3 cm, phải 1,6 cm · Times New Roman 14 · giãn dòng 1,5 · thụt đầu dòng 1 cm", L"A4 · margins T/B 2 cm, left 3 cm, right 1.6 cm · Times New Roman 14 · 1.5 line spacing · 1 cm first-line indent" },
    { L"guide.apa.short", L"A4 · lề 2,54 cm · Times New Roman 12 · giãn dòng đôi · thụt đầu dòng 1,27 cm · canh trái", L"A4 · 2.54 cm margins · Times New Roman 12 · double spacing · 1.27 cm first-line indent · left-aligned" },
    { L"guide.general.short", L"Gạch dài → “-” · nháy thẳng → nháy cong · “&” → “và” · bỏ phẩy trước “và” · nháy đơn cong khi trích lồng", L"Dashes → “-” · straight → curly quotes · “&” → “và” · no comma before “và” · curly single quotes for nested quotations" },
    { L"guide.custom.short", L"Thể thức riêng: dùng quy tắc ký tự của Quy định chung (V01–V05) rồi áp đúng khổ giấy, lề, phông, cỡ chữ, giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn và số trang bạn đặt trong tab Thể thức riêng.", L"Custom layout: uses General character rules (V01–V05) and applies exactly the page size, margins, font, font size, line spacing, first-line indent, alignment, paragraph spacing and page numbers set in the Custom layout tab." },
    { L"guide.custom.1", L"Thể thức riêng thay cho NĐ 30 / APA 7: bạn tự quyết định khổ giấy (kể cả khổ ngang), lề, phông, cỡ, giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn, vị trí số trang và ẩn số trang đầu.", L"Custom layout replaces Decree 30 / APA 7: you decide the paper size (including landscape), margins, font, size, line spacing, first-line indent, alignment, paragraph spacing, page-number position and whether to hide it on the first page." },
    { L"guide.custom.2", L"Chỉ áp dụng cho đoạn cấp thân bài (bỏ qua đoạn trong bảng / đoạn tô vàng, bookmark); đoạn đã canh giữa được giữ canh giữa và không thụt đầu dòng; in đậm/nghiêng có sẵn được giữ nguyên.", L"Applied to body-level paragraphs only (table paragraphs and skipped yellow-highlight/bookmark paragraphs are left unchanged); already-centred paragraphs stay centred with no first-line indent; existing bold/italic is preserved." },
    { L"guide.custom.3", L"Số trang: đặt ở đầu hoặc chân trang (trái / giữa / phải) hoặc tắt; có thể ẩn ở trang đầu; phông và cỡ số trang theo phông/cỡ chữ đã chọn. Chỉ thêm số trang khi vùng đầu/chân trang tương ứng đang trống.", L"Page numbers: header or footer (left / centre / right) or off; optionally hidden on the first page; the number uses the selected font and size. Only added when the chosen header/footer area is empty." },
    { L"guide.custom.4", L"Lưu thành nhiều preset riêng (vd. “Đại học X”, “Cơ quan Y”): chỉnh trong tab Thể thức riêng rồi bấm “Lưu thành preset…”. Chọn preset ở thanh PRESET hoặc menu “Áp dụng preset” để Gọt ngay; có thể “Lưu làm mặc định” để Gọt nhanh dùng luôn.", L"Save as many custom presets as you like (e.g. “University X”, “Agency Y”): edit in the Custom layout tab, then click “Save as preset…”. Pick it from the PRESET bar or the “Apply preset” menu to run immediately; “Save as default” makes Quick normalize use it." },
    { L"guide.general.1", L"V01 — gạch dài (—, –), dấu trừ (−) và biến thể gạch ngang → gạch nối ngắn -.", L"V01 — em dash (—), en dash (–), minus (−) and other dash variants → short hyphen -." },
    { L"guide.general.2", L"V02 — nháy kép thẳng \"…\" → nháy kép cong “…”.", L"V02 — straight double quotes \"…\" → curly double quotes “…”." },
    { L"guide.general.3", L"V03 — “&” → “và” trong phần tiếng Việt; giữ trong tên/viết tắt tiếng Anh như R&D, Johnson & Johnson.", L"V03 — “&” → “và” in Vietnamese text; kept in English names/abbreviations such as R&D, Johnson & Johnson." },
    { L"guide.general.4", L"V04 — bỏ phẩy trước “và”: “A, B, và C” → “A, B và C”.", L"V04 — remove the comma before “và”: “A, B, và C” → “A, B và C”." },
    { L"guide.general.5", L"V05 — trích lồng dùng nháy đơn cong ‘…’ bên trong nháy kép.", L"V05 — use curly single quotes ‘…’ for a quotation nested inside double quotes." },
    { L"guide.general.6", L"Không sửa nội dung trích nguyên văn, code, URL hay tiếng Anh; một số tên riêng tiếng Anh được giữ “&” theo quy tắc nhận diện.", L"Verbatim quotations, code, URLs and English text are not rewritten; some English proper names keep “&” under the detection rule." },
    { L"guide.admin.1", L"Khổ A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm (mặc định trong khoảng Nghị định cho phép).", L"A4 paper; top/bottom margins 2 cm, left 3 cm, right 1.6 cm (defaults within the ranges allowed by the Decree)." },
    { L"guide.admin.2", L"Times New Roman, màu đen, cỡ 14; thân bài canh đều hai lề, giãn dòng 1,5, cách đoạn 6 pt, thụt đầu dòng 1 cm.", L"Times New Roman, black, 14 pt; body text justified, 1.5 line spacing, 6 pt after paragraphs, 1 cm first-line indent." },
    { L"guide.admin.3", L"Nhận diện và định dạng: Quốc hiệu (13 đậm), Tiêu ngữ (14 đậm), địa danh ngày tháng (14 nghiêng), Số/Ký hiệu (13), V/v (13), tên loại + trích yếu “Về việc…” (14 đậm), Kính gửi, Nơi nhận (12 đậm nghiêng; danh sách 11), quyền hạn ký (TM./KT./TL./TƯQ./Q. — 14 đậm), Phụ lục.", L"Detects and formats: national header (13 bold), motto (14 bold), place/date (14 italic), number/symbol (13), V/v summary (13), document type + “Về việc…” summary (14 bold), Kính gửi, Nơi nhận (12 bold italic; list 11), signing authority (TM./KT./TL./TƯQ./Q. — 14 bold), appendices." },
    { L"guide.admin.4", L"Số trang: canh giữa lề trên, cỡ 13, bắt đầu từ 1 và ẩn ở trang đầu — chỉ thêm khi header/footer đang trống và tài liệu có một section.", L"Page number: centred in the top margin, 13 pt, starting at 1 and hidden on the first page — only added when headers/footers are empty and the document has a single section." },
    { L"guide.admin.5", L"Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không tự sắp xếp lại bảng/biểu, không tự tạo chỗ ký.", L"Does not draw decorative rules or confidentiality/urgency boxes, does not rebuild tables, and does not create signature blocks." },
    { L"guide.apa.1", L"Khổ A4, lề đều 2,54 cm (1 inch); Times New Roman 12, màu đen.", L"A4 paper, 2.54 cm (1 in) margins on all sides; Times New Roman 12, black." },
    { L"guide.apa.2", L"Thân bài canh trái (không canh đều), giãn dòng đôi, không thêm khoảng cách trước/sau đoạn, thụt đầu dòng 1,27 cm (0,5 inch).", L"Body text left-aligned (not justified), double-spaced, no extra space before/after paragraphs, 1.27 cm (0.5 in) first-line indent." },
    { L"guide.apa.3", L"Đoạn đã canh giữa hoặc in đậm toàn đoạn được xem là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có (chỉ chuẩn hóa phông, giãn dòng, khoảng cách đoạn).", L"Paragraphs already centred or fully bold are treated as headings and keep their existing alignment/indentation (only font, line spacing and paragraph spacing are normalised)." },
    { L"guide.apa.4", L"Mục “Tài liệu tham khảo” / “References”: canh giữa, in đậm; các mục sau đó thụt treo 1,27 cm (hanging indent), canh trái, giãn dòng đôi.", L"“Tài liệu tham khảo” / “References” heading: centred, bold; following entries get a 1.27 cm hanging indent, left-aligned, double-spaced." },
    { L"guide.apa.5", L"Số trang ở góc trên bên phải, cỡ 12, có ở mọi trang — chỉ thêm khi header/footer đang trống và tài liệu có một section.", L"Page number at top right, 12 pt, on every page — only added when headers/footers are empty and the document has a single section." },
    { L"guide.apa.6", L"Không tự dựng trang bìa, không tự phân cấp tiêu đề, không tự đánh số bảng/hình, không tự sửa nội dung danh mục tài liệu tham khảo.", L"Does not build the title page, heading levels, tables/figures, or the reference list content." },

    // --- Trợ lý APA 7 ---
    { L"apa.window_title", L"Gọt Chữ — Trợ lý APA 7", L"Gọt Chữ — APA 7 assistant" },
    { L"apa.title", L"Trợ lý APA 7", L"APA 7 assistant" },
    { L"apa.subtitle", L"Tạo trang bìa, gán Heading 1–5 và kiểm tra danh mục tham khảo theo APA 7.", L"Build a title page, assign Heading 1–5 and check the reference list for APA 7." },
    { L"apa.tab.titlepage", L"Trang bìa", L"Title page" },
    { L"apa.tab.headings", L"Gán Heading 1–5", L"Assign Heading 1–5" },
    { L"apa.tab.references", L"Danh mục tham khảo", L"Reference list" },
    { L"apa.btn_close", L"Đóng", L"Close" },
    { L"apa.tp.heading", L"TẠO TRANG BÌA APA 7 (SINH VIÊN)", L"CREATE AN APA 7 STUDENT TITLE PAGE" },
    { L"apa.tp.note", L"Trang bìa được chèn vào đầu tài liệu hiện tại (Times New Roman 12, canh giữa, giãn dòng đôi, tiêu đề in đậm), có ngắt trang trước nội dung cũ; đặt khổ A4, lề 2,54 cm và thêm số trang góc trên phải nếu header còn trống. Ctrl+Z hoàn tác toàn bộ.", L"The title page is inserted at the top of the current document (Times New Roman 12, centred, double-spaced, bold title), with a page break before the existing content; it sets A4 paper, 2.54 cm margins and adds the page number at the top right when the header is empty. Ctrl+Z undoes the whole action." },
    { L"apa.tp.title", L"Tiêu đề bài/đề tài", L"Title of the paper" },
    { L"apa.tp.author", L"Tác giả", L"Author" },
    { L"apa.tp.affiliation", L"Đơn vị / Khoa / Trường", L"Affiliation / Department / Institution" },
    { L"apa.tp.course", L"Mã và tên môn học", L"Course code and name" },
    { L"apa.tp.instructor", L"Giảng viên", L"Instructor" },
    { L"apa.tp.date", L"Ngày nộp", L"Date" },
    { L"apa.tp.btn_create", L"Tạo trang bìa", L"Create title page" },
    { L"apa.tp.err_title", L"Hãy nhập tiêu đề bài/đề tài.", L"Enter the paper title." },
    { L"apa.tp.err_author", L"Hãy nhập tên tác giả.", L"Enter the author name." },
    { L"apa.tp.done", L"Đã tạo trang bìa APA 7 ở đầu tài liệu. Nhấn Ctrl+Z để hoàn tác.", L"APA 7 title page created at the top of the document. Press Ctrl+Z to undo." },
    { L"apa.tp.done_pagenum_note", L" Đã thêm số trang góc trên phải.", L" Page number added at the top right." },
    { L"apa.tp.done_no_pagenum", L" Lưu ý: không tự thêm số trang vì tài liệu nhiều section hoặc header đã có nội dung.", L" Note: page number not added because the document has multiple sections or the header already has content." },
    { L"apa.tp.err", L"Không tạo được trang bìa: {0}", L"Could not create the title page: {0}" },
    { L"apa.hd.heading", L"GÁN HEADING 1–5 THEO APA 7", L"ASSIGN APA 7 HEADING 1–5" },
    { L"apa.hd.note", L"Gợi ý các dòng có thể là tiêu đề (in đậm/nghiêng/canh giữa, in hoa, đánh số 1., 1.1… hoặc từ khóa như “Phương pháp nghiên cứu”). Chọn dòng trong danh sách rồi chọn cấp; dòng để “Bỏ qua” sẽ không bị đổi.", L"Suggests lines that may be headings (bold/italic/centred, uppercase, numbered 1., 1.1… or keywords such as “Phương pháp nghiên cứu”). Pick a line in the list, then choose its level; lines set to “Skip” are left unchanged." },
    { L"apa.hd.selected_label", L"Cấp cho dòng đang chọn:", L"Level for the selected line:" },
    { L"apa.hd.skip", L"Bỏ qua (không đổi)", L"Skip (leave unchanged)" },
    { L"apa.hd.level", L"Cấp {0}", L"Level {0}" },
    { L"apa.hd.item_level", L"[Cấp {0}] {1}", L"[Level {0}] {1}" },
    { L"apa.hd.item_skip", L"[Bỏ qua] {0}", L"[Skip] {0}" },
    { L"apa.hd.hint", L"Đổi cấp ở đây cập nhật ngay dòng đang chọn. Cấp 4–5 là tiêu đề chạy cùng dòng (thụt đầu dòng 1,27 cm, kết thúc bằng dấu chấm); Gọt Chữ thêm dấu chấm nếu thiếu.", L"Changing the level here updates the selected line immediately. Levels 4–5 are run-in headings (1.27 cm first-line indent, ending with a period); Gọt Chữ adds the period if missing." },
    { L"apa.hd.btn_rescan", L"Quét lại gợi ý", L"Rescan suggestions" },
    { L"apa.hd.btn_apply", L"Áp dụng Heading 1–5", L"Apply Heading 1–5" },
    { L"apa.hd.format_note", L"Định dạng APA 7: Cấp 1 — canh giữa, in đậm; Cấp 2 — canh trái, in đậm; Cấp 3 — canh trái, in đậm nghiêng; Cấp 4 — thụt đầu dòng 1,27 cm, in đậm, kết thúc bằng dấu chấm; Cấp 5 — thụt đầu dòng 1,27 cm, in đậm nghiêng, kết thúc bằng dấu chấm. Tất cả Times New Roman 12, đen, giãn dòng đôi, khoảng cách trước/sau 0.", L"APA 7 format: Level 1 — centred, bold; Level 2 — flush left, bold; Level 3 — flush left, bold italic; Level 4 — 1.27 cm first-line indent, bold, ending with a period; Level 5 — 1.27 cm first-line indent, bold italic, ending with a period. All Times New Roman 12, black, double-spaced, 0 space before/after." },
    { L"apa.hd.empty", L"Không tìm thấy dòng tiêu đề nào để gợi ý. Bạn vẫn có thể in đậm/canh giữa tiêu đề rồi bấm “Quét lại gợi ý”.", L"No heading lines found to suggest. You can still bold/centre headings and click “Rescan suggestions”." },
    { L"apa.hd.scanned", L"Đã quét: {0} dòng tiêu đề được gợi ý.", L"Scanned: {0} heading line(s) suggested." },
    { L"apa.hd.scan_error", L"Không đọc được tài liệu: {0}", L"Could not read the document: {0}" },
    { L"apa.hd.applied", L"Đã gán Heading APA cho {0} đoạn (Ctrl+Z để hoàn tác).", L"Applied APA Heading to {0} paragraph(s) (Ctrl+Z to undo)." },
    { L"apa.hd.err_none", L"Chưa chọn dòng nào để áp dụng (tất cả đang “Bỏ qua”).", L"No lines selected to apply (all are set to “Skip”)." },
    { L"apa.hd.err_apply", L"Không gán được Heading: {0}", L"Could not apply Heading: {0}" },
    { L"apa.ref.heading", L"KIỂM TRA DANH MỤC THAM KHẢO APA 7", L"CHECK THE APA 7 REFERENCE LIST" },
    { L"apa.ref.note", L"Công cụ chỉ đọc và báo cáo — KHÔNG tự sửa nội dung tài liệu. Tìm mục “Tài liệu tham khảo”/“References”, kiểm tra thứ tự ABC (bỏ dấu tiếng Việt, không phân biệt hoa/thường), rồi đối chiếu trích dẫn trong bài dạng (Tác giả, năm) / Tác giả (năm) với danh mục (thiếu, sai năm, không được trích dẫn).", L"Read-only check — it reports only and NEVER edits the document. It finds the “Tài liệu tham khảo”/“References” heading, checks ABC order (Vietnamese diacritics ignored, case-insensitive), then matches in-text citations in (Author, year) / Author (year) form against the list (missing, year mismatch, uncited entries)." },
    { L"apa.ref.btn_check", L"Kiểm tra danh mục & trích dẫn", L"Check references & citations" },
    { L"apa.ref.btn_copy", L"Sao chép báo cáo", L"Copy report" },
    { L"apa.ref.copied", L"Đã sao chép báo cáo vào clipboard.", L"Report copied to the clipboard." },
    { L"apa.ref.copy_failed", L"Không sao chép được vào clipboard.", L"Could not copy to the clipboard." },
    { L"apa.ref.copy_empty", L"Chưa có báo cáo — hãy bấm “Kiểm tra danh mục & trích dẫn” trước.", L"No report yet — click “Check references & citations” first." },
    { L"apa.ref.read_error", L"Không đọc được tài liệu: {0}", L"Could not read the document: {0}" },
    { L"apa.ref.placeholder", L"Bấm “Kiểm tra danh mục & trích dẫn” để xem báo cáo (chỉ báo cáo, không sửa tài liệu).", L"Click “Check references & citations” to see the report (report only, no document changes)." },
    { L"apa.ref.checked", L"Đã kiểm tra xong (chỉ báo cáo — tài liệu không bị sửa).", L"Check complete (report only — the document was not modified)." },
    { L"apa.report.title", L"BÁO CÁO KIỂM TRA APA 7 — CHỈ BÁO CÁO, KHÔNG SỬA TÀI LIỆU", L"APA 7 CHECK REPORT — REPORT ONLY, NO DOCUMENT CHANGES" },
    { L"apa.report.heading", L"Mục tham khảo: đoạn {0} — “{1}”.", L"Reference heading: paragraph {0} — “{1}”." },
    { L"apa.report.no_heading", L"Không tìm thấy mục “Tài liệu tham khảo” / “References” / “Danh mục tài liệu tham khảo”.", L"No “Tài liệu tham khảo” / “References” / “Danh mục tài liệu tham khảo” heading found." },
    { L"apa.report.entry_count", L"Số mục trong danh mục: {0}.", L"Entries in the reference list: {0}." },
    { L"apa.report.section_sort", L"A. THỨ TỰ ABC", L"A. ABC ORDER" },
    { L"apa.report.sort_ok", L"✓ Đã đúng thứ tự ABC.", L"✓ The list is already in ABC order." },
    { L"apa.report.sort_bad", L"✗ Chưa đúng thứ tự ABC — thứ tự đề xuất (chỉ báo cáo, không tự sửa):", L"✗ Not in ABC order — suggested order (report only, no auto-fix):" },
    { L"apa.report.sort_item", L"  {0}. {1}", L"  {0}. {1}" },
    { L"apa.report.sort_empty", L"Không có mục nào để sắp xếp.", L"No entries to sort." },
    { L"apa.report.more", L"  … và {0} mục khác (rút gọn danh sách).", L"  … and {0} more item(s) (list truncated)." },
    { L"apa.report.entry_invalid", L"  ⚠ Mục #{0} không nhận diện được năm: {1}", L"  ⚠ Entry #{0}: year not recognised: {1}" },
    { L"apa.report.section_citations", L"B. TRÍCH DẪN TRONG BÀI ↔ DANH MỤC", L"B. IN-TEXT CITATIONS ↔ REFERENCE LIST" },
    { L"apa.report.citations_found", L"Đã nhận diện {0} trích dẫn trong bài (trước mục tham khảo).", L"Detected {0} in-text citation(s) before the reference list." },
    { L"apa.report.no_citations", L"Không nhận diện được trích dẫn dạng (Tác giả, năm) hoặc Tác giả (năm) trong bài.", L"No (Author, year) or Author (year) citations detected in the body." },
    { L"apa.report.warn_missing", L"  ✗ Thiếu trong danh mục: {0} (đoạn {1}).", L"  ✗ Missing from the reference list: {0} (paragraph {1})." },
    { L"apa.report.warn_year", L"  ✗ Không khớp năm: {0} — danh mục có {1}.", L"  ✗ Year mismatch: {0} — the reference list has {1}." },
    { L"apa.report.warn_uncited", L"  ⚠ Có trong danh mục nhưng không thấy trích dẫn trong bài: {0} ({1}).", L"  ⚠ In the reference list but not cited in the body: {0} ({1})." },
    { L"apa.report.all_match", L"✓ Không phát hiện trích dẫn thiếu, sai năm hay mục không được trích dẫn.", L"✓ No missing citations, year mismatches or uncited entries found." },
    { L"apa.report.entry_no_year", L"không rõ năm", L"no year" },
    { L"apa.report.section_notes", L"C. GHI CHÚ & GIỚI HẠN", L"C. NOTES & LIMITS" },
    { L"apa.report.note_heuristic", L"• Kết quả mang tính heuristic: trích dẫn trong ngoặc/kể chuyện, tên tác giả tổ chức, tên tiếng Việt có/không dấu, “et al.”, “&”/“và”/“and”; một số cách ghi khác có thể bị bỏ sót. Hãy kiểm tra thủ công các cảnh báo.", L"• Results are heuristic: parenthetical/narrative citations, organisation authors, Vietnamese names with/without diacritics, “et al.”, “&”/“và”/“and”; some other styles may be missed. Review the warnings manually." },
    { L"apa.report.note_report_only", L"• Công cụ chỉ báo cáo, KHÔNG tự sửa thứ tự, nội dung hay trích dẫn — hãy tự sửa trong Word theo báo cáo.", L"• This tool reports only and does NOT change order, content or citations — edit the document in Word yourself using this report." },
    { L"apa.report.note_apa", L"• Danh mục được tách theo từng đoạn sau tiêu đề mục (mỗi mục một đoạn, đến “Phụ lục”/“Appendix” nếu có). Thứ tự ABC xếp theo họ/tên tác giả đầu tiên (bỏ dấu tiếng Việt), sau đó theo năm tăng dần.", L"• References are read as paragraphs after the heading (one entry per paragraph, stopping at “Phụ lục”/“Appendix” if present). ABC order uses the first author’s surname/name (Vietnamese diacritics ignored), then year ascending." },

    // --- nhãn khối thể thức ---
    { L"style.body", L"thân bài", L"body text" },
    { L"style.centered", L"đoạn canh giữa", L"centred paragraph" },
    { L"style.quoc-hieu", L"Quốc hiệu", L"national header" },
    { L"style.tieu-ngu", L"Tiêu ngữ", L"national motto" },
    { L"style.ngay-thang", L"địa danh, ngày tháng", L"place, date" },
    { L"style.so-ky-hieu", L"Số, ký hiệu", L"number, symbol" },
    { L"style.v-v", L"trích yếu V/v", L"V/v summary" },
    { L"style.ten-loai", L"tên loại văn bản", L"document type" },
    { L"style.trich-yeu", L"trích yếu “Về việc…”", L"“Về việc…” summary" },
    { L"style.kinh-gui", L"Kính gửi", L"Kính gửi (recipients)" },
    { L"style.kinh-gui-item", L"dòng nơi nhận của Kính gửi", L"Kính gửi recipient line" },
    { L"style.noi-nhan", L"Nơi nhận", L"Nơi nhận (distribution)" },
    { L"style.noi-nhan-item", L"dòng danh sách Nơi nhận", L"Nơi nhận list line" },
    { L"style.quyen-han", L"quyền hạn người ký", L"signing authority" },
    { L"style.phu-luc", L"Phụ lục", L"Appendix" },
    { L"style.phu-luc-tieu-de", L"tên phụ lục", L"appendix title" },
    { L"style.phu-luc-ghi-chu", L"ghi chú phụ lục", L"appendix note" },
    { L"style.apa-body", L"đoạn thân bài APA", L"APA body paragraph" },
    { L"style.apa-heading", L"tiêu đề (giữ canh lề)", L"heading (alignment kept)" },
    { L"style.apa-ref-heading", L"tiêu đề danh mục tham khảo", L"reference list heading" },
    { L"style.apa-ref-entry", L"mục tài liệu tham khảo", L"reference entry" },

    // --- 3.0.0: ngôn ngữ trong Tùy chọn, xuất/nhập thiết lập, chèn thêm số trang ---
    { L"options.language_label", L"Ngôn ngữ giao diện (áp dụng sau khi mở lại Word):", L"Interface language (applies after reopening Word):" },
    { L"options.language.vi", L"Tiếng Việt", L"Tiếng Việt" },
    { L"options.language.en", L"English", L"English" },
    { L"options.check_add_page_number", L"Chèn thêm số trang (giữ nội dung cũ)", L"Add page number (keep existing content)" },
    { L"note.page_number_appended", L"Đầu/chân trang đang có nội dung; đã chèn thêm số trang vào vùng đích và giữ nguyên nội dung cũ (theo tùy chọn “Chèn thêm số trang (giữ nội dung cũ)”).", L"The header/footer already has content; a page number was added to the target area and the existing content was kept (per the “Add page number (keep existing content)” option)." },
    { L"options.settings.export", L"Xuất…", L"Export…" },
    { L"options.settings.import", L"Nhập…", L"Import…" },
    { L"options.settings.export_title", L"Xuất thiết lập & preset", L"Export settings & presets" },
    { L"options.settings.import_title", L"Nhập thiết lập & preset", L"Import settings & presets" },
    { L"options.settings.filter_gotchu", L"Tệp thiết lập Gọt Chữ (*.gotchu)", L"Gọt Chữ settings files (*.gotchu)" },
    { L"options.settings.filter_text", L"Tệp văn bản (*.txt)", L"Text files (*.txt)" },
    { L"options.settings.filter_all", L"Tất cả tệp (*.*)", L"All files (*.*)" },
    { L"options.settings.export_done", L"Đã xuất thiết lập mặc định và {0} preset ra:\r\n{1}", L"Exported the default settings and {0} presets to:\r\n{1}" },
    { L"options.settings.export_failed", L"Không ghi được tệp thiết lập:\r\n{0}", L"Could not write the settings file:\r\n{0}" },
    { L"options.settings.import_confirm", L"Nhập thiết lập từ tệp “{0}” và thay thế thiết lập mặc định + toàn bộ preset hiện tại?", L"Import settings from “{0}” and replace the current default settings + all presets?" },
    { L"options.settings.import_invalid", L"Tệp không phải tệp thiết lập Gọt Chữ hợp lệ (thiếu mục [default] hoặc [preset]).", L"This is not a valid Gọt Chữ settings file (missing a [default] or [preset] section)." },
    { L"options.settings.import_too_large", L"Tệp quá lớn (giới hạn 512 KB).", L"File is too large (512 KB limit)." },
    { L"options.settings.import_read_failed", L"Không đọc được tệp thiết lập:\r\n{0}", L"Could not read the settings file:\r\n{0}" },
    { L"options.settings.import_done", L"Đã nhập thiết lập mặc định và {0} preset từ tệp.", L"Imported the default settings and {0} presets from the file." },

    // --- 3.0.0 / 3.2.0: kiểm tra & tự cập nhật từ add-in ---
    { L"update.dialog_title", L"Gọt Chữ — Kiểm tra cập nhật", L"Gọt Chữ — Check for updates" },
    { L"update.heading", L"Kiểm tra cập nhật", L"Check for updates" },
    { L"update.subtitle", L"Tự động khi mở Word hoặc kiểm tra thủ công — tự tải và cài bản mới", L"Automatic on Word startup or manual check — downloads and installs new versions" },
    { L"update.current_version", L"Phiên bản hiện tại: Gọt Chữ {0}", L"Current version: Gọt Chữ {0}" },
    { L"update.auto_check", L"Tự động kiểm tra và cập nhật khi mở Word", L"Automatically check and update when Word starts" },
    { L"update.checking", L"Đang kiểm tra bản mới nhất trên GitHub…", L"Checking the latest release on GitHub…" },
    { L"update.found", L"Đã có phiên bản mới {0} (bạn đang dùng {1}). Bấm “Cập nhật ngay” để tải và cài bản mới.", L"Version {0} is available (you are using {1}). Click “Update now” to download and install it." },
    { L"update.latest", L"Bạn đang dùng bản mới nhất ({0}).", L"You are using the latest version ({0})." },
    { L"update.notes_label", L"Có gì mới:", L"What's new:" },
    { L"update.btn_update", L"Cập nhật ngay", L"Update now" },
    { L"update.btn_releases", L"Mở trang Releases trên GitHub", L"Open the Releases page on GitHub" },
    { L"update.downloading", L"Đang tải và cài đặt bản {0}…", L"Downloading and installing version {0}…" },
    { L"update.err_check", L"Không kiểm tra được cập nhật.", L"Could not check for updates." },
    { L"update.failed_check_manual", L"Không kiểm tra được cập nhật: {0}", L"Could not check for updates: {0}" },
    { L"update.failed_download", L"Không tải/cài được bản mới: {0}", L"Could not download/install the new version: {0}" },
    { L"update.no_notes", L"Không có ghi chú phát hành.", L"No release notes." },
    { L"update.err_no_asset", L"Bản phát hành không có tệp bộ cài để tải.", L"The release has no installer file to download." },
    { L"update.err_checksum", L"Tệp tải về không khớp mã kiểm tra SHA-256.", L"The downloaded file does not match its SHA-256 checksum." },
    { L"update.err_extract", L"Không đọc được DLL của bản mới từ bộ cài.", L"Could not read the new add-in DLLs from the installer." },
    { L"update.auto_done_title", L"Gọt Chữ — Đã cập nhật", L"Gọt Chữ — Updated" },
    { L"update.auto_done_text", L"Đã tải và cài Gọt Chữ {0} vào Word.\r\n\r\nCó gì mới:\r\n{1}\r\n\r\nHãy lưu tất cả tài liệu đang mở, đóng hẳn Word rồi mở lại để dùng bản mới. Khi mở lại, Gọt Chữ sẽ thông báo cập nhật thành công.", L"Gọt Chữ {0} has been downloaded and installed into Word.\r\n\r\nWhat's new:\r\n{1}\r\n\r\nSave all open documents, close Word completely and reopen it to use the new version. On restart, Gọt Chữ will confirm the successful update." },
    { L"update.done_title", L"Gọt Chữ — Cập nhật thành công", L"Gọt Chữ — Update complete" },
    { L"update.done_text", L"Gọt Chữ đã được cập nhật thành công lên phiên bản {0}.\r\n\r\nCó gì mới:\r\n{1}", L"Gọt Chữ was successfully updated to version {0}.\r\n\r\nWhat's new:\r\n{1}" },
    { L"update.open_failed", L"Không mở được trang GitHub: {0}", L"Could not open the GitHub page: {0}" },

    // --- 3.0.0: tài liệu PDF nhúng offline ---
    { L"err.pdf_resource_missing", L"thiếu tài nguyên PDF trong add-in", L"PDF resource is missing from the add-in" },
    { L"docs.open_failed", L"Không mở được tài liệu PDF nhúng sẵn: {0}", L"Could not open the embedded PDF document: {0}" },
    { L"docs.write_failed", L"Không ghi được tài liệu PDF vào thư mục ứng dụng: {0}", L"Could not write the embedded PDF to the app folder: {0}" },

    // --- 3.0.0: hộp thoại báo lỗi / đề xuất ---
    { L"report.window_title", L"Gọt Chữ — Báo lỗi / đề xuất", L"Gọt Chữ — Report an issue / request" },
    { L"report.heading", L"Báo lỗi / đề xuất", L"Report an issue / request" },
    { L"report.subtitle", L"Gửi tới GitHub Issues — kể cả khi bạn chưa quen dùng GitHub", L"Send to GitHub Issues — even if you are new to GitHub" },
    { L"report.note", L"Điền thông tin bên dưới; Gọt Chữ sẽ mở trang tạo issue trên GitHub với nội dung được điền sẵn. Bạn chỉ cần đăng nhập GitHub (nếu chưa), kiểm tra lại rồi bấm “Submit new issue”. Không đăng thông tin cá nhân hoặc nội dung tài liệu nhạy cảm.", L"Fill in the fields below; Gọt Chữ opens the GitHub new-issue page with your content prefilled. Just sign in to GitHub (if needed), review it and click “Submit new issue”. Do not post personal or sensitive document content." },
    { L"report.email_label", L"Email liên hệ (không bắt buộc):", L"Contact email (optional):" },
    { L"report.email_invalid", L"Email không hợp lệ. Hãy nhập đúng địa chỉ email hoặc để trống.", L"Invalid email address. Enter a valid email or leave it blank." },
    { L"report.title_label", L"Tên issue (tiêu đề ngắn gọn):", L"Issue title (short summary):" },
    { L"report.title_empty", L"Hãy nhập tên issue.", L"Enter an issue title." },
    { L"report.details_label", L"Chi tiết issue (mô tả lỗi, thao tác, điều mong muốn):", L"Issue details (what happened, steps, expected result):" },
    { L"report.details_empty", L"Hãy nhập chi tiết issue.", L"Enter the issue details." },
    { L"report.image_label", L"Hình ảnh đính kèm (không bắt buộc):", L"Image attachment (optional):" },
    { L"report.image_browse", L"Chọn ảnh…", L"Choose image…" },
    { L"report.image_clear", L"Bỏ ảnh", L"Clear" },
    { L"report.image_filter", L"Ảnh (*.png;*.jpg;*.jpeg;*.gif;*.bmp)", L"Images (*.png;*.jpg;*.jpeg;*.gif;*.bmp)" },
    { L"report.image_note", L"Ảnh sẽ được sao chép vào clipboard để bạn dán (Ctrl+V) vào issue trên GitHub sau khi trang mở ra.", L"The image is copied to the clipboard so you can paste it (Ctrl+V) into the GitHub issue after the page opens." },
    { L"report.image_missing", L"Không tìm thấy tệp ảnh:\r\n{0}", L"Image file not found:\r\n{0}" },
    { L"report.image_copy_failed", L"Không sao chép được ảnh vào clipboard (định dạng ảnh có thể không hỗ trợ). Bạn vẫn có thể kéo-thả ảnh vào issue trên GitHub.", L"Could not copy the image to the clipboard (the format may be unsupported). You can still drag and drop the image into the GitHub issue." },
    { L"report.send", L"Gửi tới GitHub", L"Send to GitHub" },
    { L"report.cancel", L"Hủy", L"Cancel" },
    { L"report.browser_failed", L"Không mở được trình duyệt: {0}", L"Could not open the browser: {0}" },
    { L"report.after_send", L"Trang tạo issue trên GitHub đã mở trong trình duyệt.\r\n\r\nĐăng nhập GitHub (nếu được yêu cầu), kiểm tra nội dung và bấm “Submit new issue” để gửi.", L"The GitHub new-issue page has been opened in your browser.\r\n\r\nSign in to GitHub (if required), review the content and click “Submit new issue” to send it." },
    { L"report.after_send_image", L"Trang tạo issue trên GitHub đã mở trong trình duyệt.\r\n\r\nẢnh đã được sao chép vào clipboard: bấm vào ô nội dung issue, nhấn Ctrl+V để dán ảnh, rồi bấm “Submit new issue”.\r\n\r\nĐăng nhập GitHub (nếu được yêu cầu) trước khi gửi.", L"The GitHub new-issue page has been opened in your browser.\r\n\r\nThe image has been copied to the clipboard: click inside the issue body, press Ctrl+V to paste it, then click “Submit new issue”.\r\n\r\nSign in to GitHub (if required) before submitting." },
    { L"report.body.heading", L"Mô tả lỗi / đề xuất", L"Issue details" },
    { L"report.body.email", L"Email liên hệ", L"Contact email" },
    { L"report.body.system", L"Thông tin hệ thống", L"System information" },
    { L"report.body.app_version", L"Phiên bản Gọt Chữ", L"Gọt Chữ version" },
    { L"report.body.word_version", L"Microsoft Word", L"Microsoft Word" },
    { L"report.body.ui_language", L"Ngôn ngữ giao diện", L"Interface language" },
    { L"report.body.truncated", L"… (nội dung bị rút gọn do giới hạn độ dài URL)", L"… (content truncated due to URL length limit)" },

    // --- 3.1.0: Tiện ích bổ sung (cảm hứng từ add-in Chuẩn hóa thể thức — Nguyễn Ngọc Tiến, ngoctien.id.vn) ---
    { L"money.window_title", L"Gọt Chữ — Đọc số tiền", L"Gọt Chữ — Read amount" },
    { L"money.heading", L"Đọc số tiền", L"Read amount in words" },
    { L"money.subtitle", L"Chèn cách đọc số tiền bằng chữ ngay sau số đang chọn", L"Insert the amount in Vietnamese words right after the selected number" },
    { L"money.number_label", L"Số tiền (gõ hoặc dán số; hỗ trợ dấu . , và ký hiệu đ/₫/VNĐ):", L"Amount (type or paste; supports . , separators and đ/₫/VNĐ):" },
    { L"money.preview_label", L"CÁCH ĐỌC", L"READING" },
    { L"money.invalid", L"Không đọc được số tiền. Hãy nhập một số hợp lệ (tối đa 18 chữ số phần nguyên, tối đa 2 chữ số thập phân).", L"Could not read the amount. Enter a valid number (up to 18 integer digits and 2 decimal digits)." },
    { L"money.invalid_preview", L"(Chưa phải số tiền hợp lệ)", L"(Not a valid amount yet)" },
    { L"money.preview_hint", L"(Nhập số tiền để xem cách đọc)", L"(Enter an amount to preview the reading)" },
    { L"money.chk_tu", L"Đọc 4 là “tư” (hai mươi tư)", L"Read 4 as “tư” (hai mươi tư)" },
    { L"money.chk_le", L"Đọc “lẻ” thay “linh” (một trăm lẻ năm)", L"Use “lẻ” instead of “linh” (một trăm lẻ năm)" },
    { L"money.chk_ngan", L"Đọc “ngàn” thay “nghìn” (hai ngàn)", L"Use “ngàn” instead of “nghìn” (hai ngàn)" },
    { L"money.insert", L"Chèn sau số đang chọn", L"Insert after selection" },
    { L"money.cancel", L"Hủy", L"Cancel" },
    { L"money.insert_failed", L"Không chèn được vào tài liệu: {0}", L"Could not insert into the document: {0}" },
    { L"tools.title", L"Gọt Chữ — Tiện ích", L"Gọt Chữ — Tools" },
    { L"tools.confirm_tables", L"Tìm thấy {0} bảng. Căn giữa và AutoFit theo cửa sổ cho các bảng này?", L"Found {0} table(s). Center them and AutoFit to window?" },
    { L"tools.no_tables", L"Không tìm thấy bảng nào trong tài liệu.", L"No tables found in the document." },
    { L"tools.done_tables", L"Đã căn giữa {0} bảng.", L"Centered {0} table(s)." },
    { L"tools.confirm_images", L"Tìm thấy {0} ảnh nội tuyến. Căn giữa và thu vừa chiều ngang trang?", L"Found {0} inline image(s). Center them and fit to page width?" },
    { L"tools.no_images", L"Không tìm thấy ảnh nội tuyến nào trong tài liệu.", L"No inline images found in the document." },
    { L"tools.done_images", L"Đã căn giữa {0} ảnh.", L"Centered {0} image(s)." },
    { L"tools.done_header_rows", L"Đã lặp dòng tiêu đề cho {0} bảng.", L"Repeated the header row for {0} table(s)." },
    { L"tools.need_table_selection", L"Hãy đặt con trỏ vào một bảng (hoặc bôi đen bảng) rồi thử lại.", L"Place the cursor inside a table (or select a table) and try again." },
    { L"tools.done_cells_center", L"Đã căn giữa chữ trong {0} bảng.", L"Centered the cell contents in {0} table(s)." },
    { L"tools.done_cells_top", L"Đã căn chữ lên trên cho {0} bảng.", L"Top-aligned the cells in {0} table(s)." },
    { L"tools.done_keep", L"Đã đặt “Giữ cùng đoạn sau” cho {0} đoạn.", L"Set “Keep with next” for {0} paragraph(s)." },
    { L"tools.no_paragraphs", L"Không tìm thấy đoạn văn nào để áp dụng.", L"No paragraphs found to format." },
    { L"tools.confirm_highlight", L"Tìm thấy {0} chỗ còn để dấu ba chấm (... hoặc …). Tô vàng các chỗ này?", L"Found {0} placeholder(s) with ellipsis (... or …). Highlight them in yellow?" },
    { L"tools.no_placeholders", L"Không tìm thấy chỗ nào còn để dấu ba chấm (... hoặc …).", L"No ellipsis placeholders (... or …) found." },
    { L"tools.done_highlight", L"Đã tô vàng {0} chỗ chưa điền.", L"Highlighted {0} unfilled placeholder(s)." },
    { L"menu.tools.center_tables", L"Căn giữa bảng", L"Center tables" },
    { L"menu.tools.center_images", L"Căn giữa ảnh", L"Center images" },
    { L"menu.tools.repeat_header", L"Lặp dòng tiêu đề bảng", L"Repeat table header rows" },
    { L"menu.tools.align_cells_center", L"Căn giữa ô", L"Center cell contents" },
    { L"menu.tools.align_cells_top", L"Căn trên ô", L"Top-align cells" },
    { L"menu.tools.keep_with_next", L"Giữ cùng đoạn sau", L"Keep with next" },
    { L"menu.tools.highlight_placeholders", L"Tô vàng chỗ trống (...)", L"Highlight placeholders (...)" },

    // --- 3.2.0: menu Thông tin, đổi ngôn ngữ, Thông tin Add-in ---
    { L"menu.info.rules", L"Quy tắc & giới hạn", L"Rules & limits" },
    { L"menu.info.guide", L"Hướng dẫn sử dụng", L"User guide" },
    { L"menu.info.lang_vi", L"Tiếng Việt", L"Tiếng Việt" },
    { L"menu.info.lang_en", L"English", L"English" },
    { L"menu.info.update", L"Kiểm tra cập nhật…", L"Check for updates…" },
    { L"menu.info.issue", L"Báo lỗi / đề xuất…", L"Report an issue…" },
    { L"menu.info.about", L"Thông tin Add-in", L"About" },
    { L"lang.switched_title", L"Gọt Chữ — Đổi ngôn ngữ", L"Gọt Chữ — Language" },
    { L"lang.switched", L"Đã chuyển ngôn ngữ giao diện sang {0}. Hãy lưu tài liệu, đóng hẳn Word rồi mở lại để áp dụng.", L"Interface language switched to {0}. Save your documents, close Word completely and reopen it to apply." },
    { L"about.title", L"Gọt Chữ — Thông tin Add-in", L"Gọt Chữ — About" },
    { L"about.heading", L"Thông tin Add-in", L"About" },
    { L"about.subtitle", L"Phiên bản, môi trường Word/Windows và giấy phép", L"Version, Word/Windows environment and license" },
    { L"about.info", L"Gọt Chữ — Add-in chuẩn hóa văn bản tiếng Việt cho Microsoft Word\r\n\r\nPhiên bản: {0}\r\nMicrosoft Word: {1} ({2})\r\nHệ điều hành: {3}\r\nNgôn ngữ giao diện: {4}\r\nĐường dẫn: {5}\r\n\r\nBản quyền © 2026 Bé Sữa (BeSuaIT)\r\nGiấy phép: CC BY-NC 4.0 (phi thương mại)\r\nDự án: https://github.com/BeSuaIT/gotchu\r\nPhát hành: https://github.com/BeSuaIT/gotchu/releases", L"Gọt Chữ — Vietnamese text normalizer add-in for Microsoft Word\r\n\r\nVersion: {0}\r\nMicrosoft Word: {1} ({2})\r\nOperating system: {3}\r\nInterface language: {4}\r\nPath: {5}\r\n\r\nCopyright © 2026 Bé Sữa (BeSuaIT)\r\nLicense: CC BY-NC 4.0 (non-commercial)\r\nProject: https://github.com/BeSuaIT/gotchu\r\nReleases: https://github.com/BeSuaIT/gotchu/releases" },
    { L"about.btn_copy", L"Sao chép thông tin", L"Copy info" },
    { L"about.btn_project", L"Trang dự án", L"Project page" },
    { L"about.copied", L"Đã sao chép thông tin vào clipboard.", L"Info copied to the clipboard." },

    // --- 3.3.0: Kiểm tra thể thức, bố cục, trang giấy, chữ & dấu ---
    { L"check.comment.pagesize", L"Khổ giấy chưa đúng A4 (21 × 29,7 cm). Cách sửa: bấm Định dạng trang giấy.", L"Page size is not A4 (21 × 29.7 cm). Fix: click Page setup." },
    { L"check.comment.margins", L"Lề trang chưa đúng chuẩn NĐ 30 (trên/dưới 2–2,5 cm, trái 3–3,5 cm, phải 1,5–2 cm). Cách sửa: bấm Định dạng trang giấy.", L"Page margins do not match Decree 30 (top/bottom 2–2.5 cm, left 3–3.5 cm, right 1.5–2 cm). Fix: click Page setup." },
    { L"check.comment.qh", L"Thiếu Quốc hiệu “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” ở phần đầu văn bản.", L"Missing national title “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” at the top of the document." },
    { L"check.comment.td", L"Thiếu Tiêu ngữ “Độc lập - Tự do - Hạnh phúc” ở phần đầu văn bản.", L"Missing motto “Độc lập - Tự do - Hạnh phúc” at the top of the document." },
    { L"check.comment.font", L"Phông chữ chưa phải Times New Roman. Cách sửa: Gọt theo chuẩn Hành chính (NĐ 30) hoặc đổi phông Times New Roman.", L"Font is not Times New Roman. Fix: normalize with Administrative (Decree 30) or set the font to Times New Roman." },
    { L"check.comment.size", L"Cỡ chữ chưa đúng 13–14 pt (đang {0} pt). Cách sửa: Gọt theo chuẩn Hành chính (NĐ 30).", L"Font size is not 13–14 pt (currently {0} pt). Fix: normalize with Administrative (Decree 30)." },
    { L"check.comment.spacing", L"Giãn dòng chưa đúng 1,5 dòng. Cách sửa: Gọt theo chuẩn Hành chính (NĐ 30).", L"Line spacing is not 1.5 lines. Fix: normalize with Administrative (Decree 30)." },
    { L"check.comment.indent", L"Thụt đầu dòng chưa đúng 1 cm. Cách sửa: Gọt theo chuẩn Hành chính (NĐ 30).", L"First-line indent is not 1 cm. Fix: normalize with Administrative (Decree 30)." },
    { L"check.clean_title", L"Gọt Chữ — Xóa chú thích kiểm tra", L"Gọt Chữ — Remove check comments" },
    { L"check.cleared", L"Đã xóa {0} chú thích kiểm tra của Gọt Chữ.", L"Removed {0} Gọt Chữ check comment(s)." },
    { L"check.cleared_none", L"Không có chú thích kiểm tra nào của Gọt Chữ để xóa.", L"No Gọt Chữ check comments to remove." },
    { L"check.none", L"Không phát hiện lỗi thể thức nào (khổ giấy, lề, phông, cỡ chữ, giãn dòng, thụt đầu dòng, Quốc hiệu/Tiêu ngữ).", L"No formatting issues found (page, margins, font, size, line spacing, first-line indent, national title/motto)." },
    { L"check.summary", L"Đã kiểm tra {0} đoạn thân bài và thêm {1} chú thích:\r\n• Khổ giấy/lề: {2}\r\n• Quốc hiệu/Tiêu ngữ: {3}\r\n• Phông chữ: {4}\r\n• Cỡ chữ: {5}\r\n• Giãn dòng: {6}\r\n• Thụt đầu dòng: {7}\r\n\r\nMỗi chú thích ghi rõ cách sửa. Dùng “Xóa chú thích kiểm tra” để xóa các chú thích của Gọt Chữ.", L"Checked {0} body paragraph(s) and added {1} comment(s):\r\n• Page/margins: {2}\r\n• National title/motto: {3}\r\n• Font: {4}\r\n• Font size: {5}\r\n• Line spacing: {6}\r\n• First-line indent: {7}\r\n\r\nEach comment explains how to fix it. Use “Remove check comments” to remove Gọt Chữ comments." },
    { L"tool.page_setup_done", L"Đã định dạng {0} section: A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm.", L"Formatted {0} section(s): A4, top/bottom margins 2 cm, left 3 cm, right 1.6 cm." },
    { L"tool.page_numbers_done", L"Đã chèn số trang vào chân trang của {0} section (giữa trang; ẩn trang đầu; Phụ lục đánh số lại từ 1).", L"Inserted page numbers in the footer of {0} section(s) (centered; hidden on first page; appendices restart at 1)." },
    { L"tool.page_landscape_already", L"Vị trí con trỏ đang ở trang ngang.", L"The cursor is already on a landscape page." },
    { L"tool.page_portrait_already", L"Vị trí con trỏ đang ở trang dọc.", L"The cursor is already on a portrait page." },
    { L"tool.blank_removed", L"Đã xóa trang trống thừa ở cuối tài liệu.", L"Removed the trailing blank page." },
    { L"tool.blank_none", L"Tài liệu không có trang trống thừa ở cuối.", L"The document has no trailing blank page." },
    { L"tool.blank_failed", L"Không xử lý được trang trống thừa (đã khôi phục định dạng cũ). Hãy kiểm tra thủ công.", L"Could not remove the trailing blank page (formatting restored). Please check manually." },
    { L"tool.divider_done", L"Đã chèn đường kẻ dưới {0} thành phần.", L"Inserted divider lines under {0} element(s)." },
    { L"tool.divider_none", L"Không tìm thấy thành phần phù hợp để chèn đường kẻ (Tiêu ngữ, Cơ quan ban hành, Trích yếu hoặc Phụ lục).", L"No matching element found for a divider line (motto, issuing agency, subject or appendix)." },
    { L"tool.clean_none", L"Không có xuống dòng thủ công, khoảng trắng thừa hay Phụ lục nào cần sửa.", L"Nothing to fix: no manual line breaks, extra spaces or appendix page breaks." },
    { L"tool.clean_confirm", L"Tìm thấy:\r\n• {0} đoạn có khoảng trắng thừa ở đầu/cuối\r\n• {1} chỗ xuống dòng thủ công (Shift+Enter)\r\n• {2} tiêu đề Phụ lục chưa sang trang riêng\r\n\r\nÁp dụng sửa các chỗ này?", L"Found:\r\n• {0} paragraph(s) with extra leading/trailing spaces\r\n• {1} manual line break(s) (Shift+Enter)\r\n• {2} appendix heading(s) not starting on a new page\r\n\r\nApply these fixes?" },
    { L"tool.clean_done", L"Đã sửa khoảng trắng cho {0} đoạn, thay {1} chỗ xuống dòng thủ công và ngắt trang cho {2} Phụ lục.", L"Trimmed spaces in {0} paragraph(s), replaced {1} manual line break(s) and added a page break for {2} appendix heading(s)." },
    { L"layout.header_converted", L"Quốc hiệu – Tiêu ngữ – Cơ quan ban hành: đã chuyển thành bảng.", L"National title – motto – issuing agency: converted to a table." },
    { L"layout.header_not_found", L"Quốc hiệu – Tiêu ngữ – Cơ quan ban hành: không nhận diện được khối này.", L"National title – motto – issuing agency: block not recognized." },
    { L"layout.header_failed", L"Quốc hiệu – Tiêu ngữ – Cơ quan ban hành: không chuyển được khối (đã bỏ qua an toàn).", L"National title – motto – issuing agency: could not convert the block (skipped safely)." },
    { L"layout.signer_converted", L"Nơi nhận – Người ký: đã chuyển thành bảng.", L"Recipients – signer: converted to a table." },
    { L"layout.signer_not_found", L"Nơi nhận – Người ký: không nhận diện được khối này.", L"Recipients – signer: block not recognized." },
    { L"layout.signer_failed", L"Nơi nhận – Người ký: không chuyển được khối (đã bỏ qua an toàn).", L"Recipients – signer: could not convert the block (skipped safely)." },
    { L"tool.fontsize_done", L"Đã đổi cỡ chữ toàn văn bản thành {0} pt cho {1} đoạn (giữ nguyên tiêu đề Heading).", L"Set the document body font size to {0} pt for {1} paragraph(s) (headings kept unchanged)." },
    { L"tool.fontsize_none", L"Không có đoạn văn nào để đổi cỡ chữ.", L"No paragraphs to resize." },
    { L"tool.tone_new_done", L"Đã thống nhất vị trí dấu thanh kiểu oà, uý cho {0} ký tự ({1} đoạn).", L"Unified tone placement to the oà, uý style for {0} character(s) ({1} paragraph(s))." },
    { L"tool.tone_old_done", L"Đã thống nhất vị trí dấu thanh kiểu òa, úy cho {0} ký tự ({1} đoạn).", L"Unified tone placement to the òa, úy style for {0} character(s) ({1} paragraph(s))." },
    { L"tool.tone_none", L"Vị trí dấu thanh đã đúng kiểu đã chọn, không có gì cần đổi.", L"Tone placement already matches the selected style." },
    { L"tool.iy_i_done", L"Đã thống nhất i/y theo kiểu i cho {0} từ ({1} đoạn).", L"Unified i/y spelling to the i style for {0} word(s) ({1} paragraph(s))." },
    { L"tool.iy_y_done", L"Đã thống nhất i/y theo kiểu y cho {0} từ ({1} đoạn).", L"Unified i/y spelling to the y style for {0} word(s) ({1} paragraph(s))." },
    { L"tool.iy_none", L"Cách viết i/y đã đúng kiểu đã chọn, không có gì cần đổi.", L"i/y spelling already matches the selected style." },
    { L"tool.decimal_done", L"Đã đổi {0} số sang kiểu dấu phẩy thập phân (1.234,56).", L"Converted {0} number(s) to comma decimal format (1,234.56 → 1.234,56)." },
    { L"tool.decimal_none", L"Không tìm thấy số nào cần đổi dấu thập phân.", L"No numbers need decimal separator conversion." },
    { L"tool.spacing_need_selection", L"Hãy bôi đen phần văn bản cần giãn/co chữ rồi thử lại.", L"Select the text you want to condense/expand, then try again." },
    { L"spacing_opts.window_title", L"Gọt Chữ — Tùy chọn giãn chữ", L"Gọt Chữ — Character spacing options" },
    { L"spacing_opts.heading", L"Tùy chọn giãn chữ", L"Character spacing options" },
    { L"spacing_opts.subtitle", L"Đặt bước co/giãn mỗi lần bấm nút ◀ hoặc ▶", L"Set the condense/expand step for each ◀ or ▶ click" },
    { L"spacing_opts.condense_label", L"BƯỚC CO CHỮ MỖI LẦN BẤM (PT):", L"CONDENSE STEP PER CLICK (PT):" },
    { L"spacing_opts.expand_label", L"BƯỚC GIÃN CHỮ MỖI LẦN BẤM (PT):", L"EXPAND STEP PER CLICK (PT):" },
    { L"spacing_opts.hint", L"Nhập số từ 0,05 đến 2,0 pt (mặc định 0,1 pt — ví dụ 0,2 hoặc 0,3). Giới hạn co/giãn vẫn là –1,5 pt đến +3 pt. Nút Co vừa đoạn vẫn tự dò từng 0,1 pt. Thiết lập được lưu cho các lần mở Word sau.", L"Enter a number from 0.05 to 2.0 pt (default 0.1 pt — for example 0.2 or 0.3). Limits remain –1.5 pt to +3 pt. Fit paragraphs still steps by 0.1 pt. The setting is saved for future Word sessions." },
    { L"spacing_opts.save", L"Lưu", L"Save" },
    { L"spacing_opts.cancel", L"Hủy", L"Cancel" },
    { L"spacing_opts.invalid", L"Giá trị không hợp lệ. Hãy nhập số từ 0,05 đến 2,0 (ví dụ 0,2 hoặc 0,3).", L"Invalid value. Enter a number from 0.05 to 2.0 (for example 0.2 or 0.3)." },
    { L"tool.fit_no_selection", L"Hãy bôi đen (chọn) các đoạn văn cần co vừa đoạn rồi thử lại.", L"Select the paragraph(s) you want to fit, then try again." },
    { L"tool.fit_result", L"Co vừa đoạn: đã co {0} đoạn; {1} đoạn không có chữ lẻ; {2} đoạn không co được trong mức cho phép (giữ nguyên); {3} đoạn bỏ qua do có nhiều mức giãn chữ khác nhau.", L"Fit paragraph: condensed {0} paragraph(s); {1} had no orphan line; {2} could not fit within the limit (kept unchanged); {3} skipped due to mixed character spacing." },
    { L"tool.excel_need_table", L"Hãy đặt con trỏ vào một bảng (hoặc bôi đen bảng) rồi thử lại.", L"Place the cursor inside a table (or select a table) and try again." },
    { L"tool.excel_none", L"Bảng đã sạch, không có ký tự thừa cần xóa.", L"The table is clean; no extra characters to remove." },
    { L"tool.excel_done", L"Đã xóa ký tự thừa cho {0} ô trong bảng.", L"Cleaned extra characters in {0} table cell(s)." },
    { L"about.copy_failed", L"Không sao chép được vào clipboard.", L"Could not copy to the clipboard." },
    { L"qr.window_title", L"Gọt Chữ — Chèn mã QR", L"Gọt Chữ — Insert QR code" },
    { L"qr.heading", L"Chèn mã QR", L"Insert QR code" },
    { L"qr.subtitle", L"Tạo mã QR 3,5 cm từ URL hoặc văn bản và chèn vào tài liệu", L"Create a 3.5 cm QR code from a URL or text and insert it into the document" },
    { L"qr.label", L"Nội dung mã QR (URL, văn bản…):", L"QR content (URL, text…):" },
    { L"qr.hint", L"Mã QR được chèn thành ảnh tại vị trí con trỏ (hoặc ngay sau vùng chọn).", L"The QR code is inserted as an inline image at the cursor (or right after the selection)." },
    { L"qr.ok", L"Chèn mã QR", L"Insert QR code" },
    { L"qr.cancel", L"Hủy", L"Cancel" },
    { L"qr.empty", L"Hãy nhập nội dung cho mã QR.", L"Enter QR code content first." },
    { L"qr.too_long", L"Nội dung quá dài để tạo mã QR (tối đa khoảng 600 ký tự).", L"Content is too long for a QR code (about 600 characters max)." },
    { L"qr.failed", L"Không tạo được mã QR: {0}", L"Could not create the QR code: {0}" },
    { L"tool.unicode_done", L"Đã chuyển {0} đoạn sang Unicode (Times New Roman): {1} ký tự.", L"Converted {0} paragraph(s) to Unicode (Times New Roman): {1} character(s)." },
    { L"tool.unicode_none", L"Không tìm thấy đoạn nào dùng bảng mã cũ (.VnTime, VNI-Times…) cần chuyển.", L"No paragraphs using legacy encodings (.VnTime, VNI-Times…) were found." },
};

const Entry* findEntry(const std::wstring& key)
{
    for (size_t i = 0; i < _countof(kEntries); i++)
        if (key == kEntries[i].key) return &kEntries[i];
    return nullptr;
}

} // namespace

bool isEn() { return g_lang == L"en"; }

void applyFromRegistry()
{
    std::wstring lang;
    std::wstring env = trim(util::getEnv(L"GOTCHU_LANG"));
    if (!env.empty()) lang = toLower(env);
    if (lang != L"vi" && lang != L"en")
    {
        bool found = false;
        std::wstring reg = util::getRegString(HKEY_CURRENT_USER, L"Software\\BeSuaIT\\Gotchu", L"Language", 0, &found);
        if (found) lang = toLower(trim(reg));
    }
    if (lang != L"vi" && lang != L"en")
    {
        LANGID uiLang = GetUserDefaultUILanguage();
        lang = ((uiLang & 0x3FF) == 0x2A) ? L"vi" : L"en";
    }
    g_lang = lang;
}

const wchar_t* t(const wchar_t* key)
{
    const Entry* e = findEntry(key);
    if (!e) return key;
    return isEn() ? e->en : e->vi;
}

std::wstring t(const std::wstring& key)
{
    return t(key.c_str());
}

std::wstring f(const wchar_t* key, const std::vector<std::wstring>& args)
{
    return formatString(t(key), args);
}

std::wstring standard(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return t(L"std.admin");
    case StandardId::Apa: return t(L"std.apa");
    case StandardId::Custom: return t(L"std.custom");
    default: return t(L"std.general");
    }
}

std::wstring shortStandard(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return t(L"short.admin");
    case StandardId::Apa: return t(L"short.apa");
    case StandardId::Custom: return t(L"short.custom");
    default: return t(L"short.general");
    }
}

std::wstring countLabel(const std::wstring& key)
{
    if (key == L"dash") return t(L"count.dash");
    if (key == L"quote") return t(L"count.quote");
    if (key == L"ampersand") return t(L"count.ampersand");
    if (key == L"commaBeforeVa") return t(L"count.comma");
    if (key == L"pageRange") return t(L"count.pageRange");
    if (key == L"spaces") return t(L"count.spaces");
    if (key == L"ellipsis") return t(L"count.ellipsis");
    if (key == L"bullet") return t(L"count.bullet");
    if (key == L"tone") return t(L"count.tone");
    if (key == L"date") return t(L"count.date");
    return key;
}

std::wstring styleKind(const std::wstring& key)
{
    std::wstring full = L"style." + key;
    const Entry* e = findEntry(full);
    if (e) return isEn() ? e->en : e->vi;
    if (const wchar_t* vi = styleKindLabel(key)) return vi;
    return key;
}

std::wstring guideShort(StandardId standard)
{
    switch (standard)
    {
    case StandardId::Admin: return t(L"guide.admin.short");
    case StandardId::Apa: return t(L"guide.apa.short");
    case StandardId::Custom: return t(L"guide.custom.short");
    default: return t(L"guide.general.short");
    }
}

std::vector<std::wstring> guideBullets(StandardId standard)
{
    const wchar_t* prefix = standard == StandardId::Admin ? L"guide.admin." :
                            (standard == StandardId::Apa ? L"guide.apa." :
                            (standard == StandardId::Custom ? L"guide.custom." : L"guide.general."));
    std::vector<std::wstring> out;
    for (int i = 1; i <= 12; i++)
    {
        std::wstring key = std::wstring(prefix) + std::to_wstring(i);
        if (!findEntry(key)) break;
        out.push_back(t(key));
    }
    return out;
}

std::wstring reason(const std::wstring& label)
{
    if (!isEn()) return label;
    static const Entry map[] = {
        { L"Quốc hiệu Việt Nam", nullptr, L"Vietnamese national header" },
        { L"Tiêu ngữ \"Độc lập - Tự do - Hạnh phúc\"", nullptr, L"National motto \"Độc lập - Tự do - Hạnh phúc\"" },
        { L"dòng \"Số:\"", nullptr, L"\"Số:\" line" },
        { L"\"Kính gửi:\"", nullptr, L"\"Kính gửi:\" line" },
        { L"\"Nơi nhận:\"", nullptr, L"\"Nơi nhận:\" line" },
        { L"tên loại văn bản hành chính", nullptr, L"administrative document type" },
        { L"cụm từ hành chính", nullptr, L"administrative wording" },
        { L"mục \"Tài liệu tham khảo\"", nullptr, L"\"Tài liệu tham khảo\" section" },
        { L"mục \"References\"", nullptr, L"\"References\" section" },
        { L"DOI", nullptr, L"DOI" },
        { L"\"et al.\"", nullptr, L"\"et al.\"" },
        { L"trích dẫn (Tác giả, năm)", nullptr, L"(Author, year) citation" },
        { L"từ khóa học thuật", nullptr, L"academic keyword" },
        { L"\"pp.\" + số trang", nullptr, L"\"pp.\" + page number" }
    };
    for (size_t i = 0; i < _countof(map); i++)
        if (label == map[i].key) return map[i].en;
    return label;
}

std::wstring noteText(const std::wstring& vietnameseNote)
{
    if (!isEn()) return vietnameseNote;
    static const Entry map[] = {
        { L"Không tự vẽ đường kẻ ngang dưới Quốc hiệu, Tiêu ngữ, tên cơ quan, trích yếu.", nullptr, L"Does not draw horizontal rules under the national header, motto, agency name or summary." },
        { L"Không tự tạo khung độ mật / mức độ khẩn và không sắp xếp lại bảng, biểu.", nullptr, L"Does not create confidentiality/urgency boxes and does not rebuild tables." },
        { L"Các khối không nhận diện được (ví dụ trích yếu không bắt đầu bằng “Về việc”) giữ kiểu thân bài.", nullptr, L"Unrecognised blocks (for example a summary not starting with “Về việc”) keep body formatting." },
        { L"Trang bìa, phân cấp tiêu đề, bảng, hình và nội dung danh mục tài liệu tham khảo không được tự động dàn trang.", nullptr, L"Title pages, heading levels, tables, figures and reference-list content are not reformatted automatically." },
        { L"Đoạn đã canh giữa hoặc in đậm được coi là tiêu đề và giữ nguyên canh lề/thụt dòng hiện có.", nullptr, L"Centred or bold paragraphs are treated as headings and keep their existing alignment/indentation." },
        { L"Mục “Tài liệu tham khảo” / “References” được nhận diện theo đúng tên mục; các mục sau đó được thụt treo đến khi gặp “Phụ lục” / “Appendix”.", nullptr, L"The “Tài liệu tham khảo” / “References” heading is matched by name; following entries get a hanging indent until “Phụ lục” / “Appendix”." },
        { L"Đã bật Theo dõi thay đổi nhưng Word không ghi nhận revision nào (có thể lần Gọt chỉ đổi thiết lập trang hoặc định dạng mà Word không theo dõi).", nullptr, L"Track Changes was enabled but Word recorded no revisions (the run may only have changed page setup or formatting that Word does not track)." },
        { L"Header/footer đang có nội dung nên phần thể thức giữ nguyên, không tự thêm số trang để tránh trùng hoặc ghi đè (chỉ sửa ký tự nếu bật tùy chọn “Sửa chữ trong đầu/chân trang có sẵn”).", nullptr, L"The document already has header/footer content, so layout leaves it unchanged and does not add a page number to avoid duplicates or overwriting (characters are fixed only when “Fix text in existing headers/footers” is enabled)." },
        { L"Vùng đầu/chân trang dành cho số trang đang có nội dung nên giữ nguyên, không tự thêm số trang (thể thức riêng chỉ kiểm tra vùng sẽ chèn số trang).", nullptr, L"The header/footer area chosen for the page number already has content, so it is left unchanged and no page number is added (custom layout only checks the area where the number would be inserted)." },
        { L"Thể thức riêng: đoạn đã canh giữa được giữ canh giữa và không thụt đầu dòng; các đoạn khác theo thiết lập (không đổi in đậm/nghiêng).", nullptr, L"Custom layout: already-centred paragraphs stay centred with no first-line indent; other paragraphs follow your settings (bold/italic is kept)." },
        { L"Đoạn trong bảng và đoạn được bỏ qua (tô vàng / bookmark) không bị áp thể thức; không tự tạo tiêu đề, đường kẻ, khung hay dàn lại bảng.", nullptr, L"Table paragraphs and skipped paragraphs (yellow highlight / bookmark) are left unformatted; no headings, rules, frames or table layout are created." }
    };
    for (size_t i = 0; i < _countof(map); i++)
        if (vietnameseNote == map[i].key) return map[i].en;
    return vietnameseNote;
}

std::vector<std::wstring> reasons(const DetectionResult& detection)
{
    std::vector<std::wstring> source = reasonsFor(detection);
    std::vector<std::wstring> out;
    for (const auto& s : source) out.push_back(reason(s));
    return out;
}

std::wstring joinReasons(const DetectionResult& detection, int maxCount)
{
    std::vector<std::wstring> list = reasons(detection);
    if (list.empty()) return L"";
    int count = std::min<int>(maxCount, (int)list.size());
    std::wstring out;
    for (int i = 0; i < count; i++)
    {
        if (i > 0) out += L"; ";
        out += list[(size_t)i];
    }
    return out;
}

} // namespace loc
