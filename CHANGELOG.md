# Changelog

Mọi thay đổi đáng chú ý của Gọt Chữ được ghi ở đây. Định dạng dựa trên [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/); dự án dùng phiên bản theo [Semantic Versioning](https://semver.org/lang/vi/).

## [2.8.0] — 2026-12-29

### Thêm mới

- **Thể thức riêng (custom layout) — tự định nghĩa thể thức trường/cơ quan ngoài NĐ 30 và APA 7:**
  - Chuẩn mới **`Thể thức riêng (tùy chỉnh)`** (`StandardId::Custom`, `StandardChoice::Custom`, khóa `standard=custom` trong `presets.txt`): dùng quy tắc ký tự của **Quy định chung** (V01–V05 + V06–V10 đang bật) rồi áp đúng thể thức người dùng tự đặt.
  - **Tab mới “Thể thức riêng”** (tab thứ 5 trong **Tùy chọn & Xem trước**): khổ giấy (A4 / A5 / Letter / Legal / tùy chỉnh Rộng × Cao theo cm — đặt Rộng > Cao để xoay ngang), lề trên/dưới/trái/phải (cm), khoảng cách đầu/chân trang (cm), phông chữ (chọn từ danh sách hoặc tự nhập), cỡ chữ (pt), giãn dòng (lần: 1.0 / 1.5 / 2.0 dùng rule chuẩn của Word, các mức khác như 1.15 / 1.25 dùng bội số `LineSpacing = 12 × lần`), thụt đầu dòng (cm; âm = thụt treo), canh lề (Trái / Giữa / Phải / Đều hai bên), khoảng cách trước/sau đoạn (pt), vị trí số trang (Không đánh số / Đầu trang hoặc Chân trang — trái / giữa / phải) và **Ẩn số trang ở trang đầu**.
  - **Tự chuyển chuẩn:** chọn “Thể thức riêng (tùy chỉnh)” ở ô chuẩn hoặc sửa bất kỳ ô nào trong tab Thể thức riêng → chuẩn tự chuyển sang Thể thức riêng, bật ô áp thể thức, xóa bản xem trước cũ và cập nhật bảng “Chuẩn này làm gì?” kèm tóm tắt thể thức đang dùng. Chọn combo khổ giấy tự điền Rộng/Cao; sửa Rộng/Cao về đúng A4/A5/Letter/Legal tự chọn lại combo.
  - **Kiểm tra dữ liệu:** ô số phải là số trong khoảng cho phép (rộng/cao 5–60 cm, lề 0–10 cm, phông 6–72 pt, giãn dòng 0,8–5,0 lần, thụt dòng −5…5 cm, khoảng cách đoạn 0–100 pt, khoảng cách đầu/chân trang 0–10 cm; chấp nhận dấu chấm hoặc phẩy thập phân); lề trái + phải (hoặc trên + dưới) phải chừa ít nhất 1 cm nội dung; phông chữ không được rỗng. Giá trị sai bị chặn khi Xem trước / Áp dụng / Lưu preset / Lưu mặc định kèm thông báo tiếng Việt/Anh và đưa con trỏ về đúng ô.
  - **Áp dụng vào Word (`word_adapter.cpp`, `planCustom`, `PageLayoutSpec::fromCustom`):** đặt `Orientation` theo khổ (kể cả khổ ngang), `PageWidth/Height`, 4 lề, `HeaderDistance`/`FooterDistance` cho mọi section; mọi đoạn cấp thân bài (trừ đoạn trong bảng và đoạn bỏ qua do tô vàng/bookmark) nhận phông/cỡ/màu đen, canh lề, thụt dòng, giãn dòng (kể cả `LineSpacingRule = 5` + `LineSpacing` cho bội số), khoảng cách trước/sau đoạn; **đoạn đã canh giữa được giữ canh giữa và không thụt đầu dòng**; in đậm/nghiêng có sẵn được giữ nguyên; đoạn trong bảng/đoạn bỏ qua không bị đổi thể thức.
  - **Số trang:** chèn field `PAGE` vào đầu trang hoặc chân trang theo đúng vị trí/canh lề, dùng phông và cỡ chữ đã chọn; `DifferentFirstPageHeaderFooter` bật khi chọn ẩn trang đầu; có thể tắt hẳn. Với Thể thức riêng, chỉ kiểm tra vùng sẽ chèn số trang (đầu HOẶC chân trang) — nếu vùng đó đang có nội dung thì giữ nguyên và ghi chú riêng `note.page_number_area_present`, không ghi đè; vẫn giữ quy tắc chỉ thêm số trang khi tài liệu có một section và vùng đó trống.
  - **Xem trước / Chi tiết / Kết quả:** tóm tắt Xem trước có dòng `Thể thức riêng: khổ … × … cm, lề T/B/Tr/P …, phông … pt, giãn dòng … lần, thụt đầu dòng … cm, canh …, trước đoạn … pt, sau đoạn … pt, số trang: …[, ẩn số trang ở trang đầu].`; Chi tiết thay đổi có mục `Thể thức dự kiến (Thể thức riêng):` (đoạn thân bài / đoạn canh giữa); hộp thoại Kết quả có mục `THỂ THỨC — Thể thức riêng (tùy chỉnh)` kèm dòng `→ Thiết lập: …` và ghi chú riêng; bảng thông tin chuẩn có tóm tắt thể thức hiện tại.
  - **Lưu thành nhiều preset:** `Profile.custom` (`CustomLayout`) được lưu cùng mọi profile/preset trong `presets.txt` với các khóa `customPageWidth/Height`, `customMarginTop/Bottom/Left/Right`, `customHeaderDistance/FooterDistance`, `customFont`, `customFontSize`, `customLineSpacing`, `customFirstLineIndent`, `customAlign`, `customSpaceBefore/After`, `customPageNumber`, `customHideFirstPage`; thiếu khóa (tệp cũ) = `CustomLayout` mặc định; đọc chịu lỗi (kẹp khoảng/giữ mặc định, chấp nhận số dùng phẩy). Có thể tạo nhiều preset riêng như “Đại học X”, “Cơ quan Y”, “Lưu làm mặc định”, chọn từ thanh PRESET hoặc menu **Áp dụng preset**; **Gọt nhanh** và **Gọt hàng loạt** (mục chuẩn thứ 5 “Thể thức riêng (tùy chỉnh)”, dùng thể thức hiện tại) đều áp dụng đúng.
  - **Hồi quy & tương thích:** NĐ 30 / APA 7 / Quy định chung giữ nguyên hành vi; `word_adapter` đặt `Orientation` tường minh cho mọi chuẩn (Admin/APA vẫn dọc); `options.check_layout` đổi nhãn thành “Áp dụng thể thức (NĐ 30 / APA 7 / riêng)”; thêm hàm thuần `standardHasLayout`, `planCustom`, `PageLayoutSpec::fromCustom`, `CustomLayout` + toán tử so sánh.
- **Kiểm thử & tài liệu:** thêm 2 kiểm thử lõi (tổng **57/57 đạt**): preset roundtrip `standard=custom` + đủ 17 khóa `custom*` + tương thích tệp cũ + kẹp/parse số dấu phẩy; `planCustom` (thân bài/canh giữa/bảng/bỏ qua, giãn dòng 1.0/1.5/2.0/1.15/1.25, thụt treo), `PageLayoutSpec::fromCustom`, quy tắc ký tự Custom = General. Automation Word 365 64-bit: kịch bản Thể thức riêng tiếng Việt **59/59 mục đạt**, tiếng Anh **15/15 mục đạt** — UI 5 tab/điền sẵn/tự chuyển chuẩn/đồng bộ combo khổ giấy, Xem trước/Chi tiết/Kết quả có tóm tắt thể thức, Áp dụng 2 bộ thể thức khác nhau (chân trang phải ẩn trang đầu, khổ 16×24; khổ ngang 29,7×21, đầu trang trái, giãn 1.15, thụt treo −1 cm) kiểm tra `PageSetup`, phông/cỡ/canh lề/thụt dòng/giãn dòng/khoảng cách đoạn, bảng & đoạn tô vàng giữ nguyên, một `Undo(1)` khôi phục toàn bộ; lưu 2 preset vào `presets.txt` rồi mở lại chọn đúng; kiểm tra dữ liệu sai (số không hợp lệ, lề vượt khổ giấy, phông rỗng); không đánh số trang; **Gọt nhanh** và **Gọt hàng loạt** dùng thể thức riêng hiện tại; giao diện tiếng Anh đủ nhãn/tóm tắt/kết quả; ảnh mới `options-custom.png`, `options-custom-preview.png` và làm mới ảnh Tùy chọn (5 tab) + bộ cài; cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 15 + checklist), `docs/KIEN-TRUC.md`, `docs/CAI-DAT.md`, `HUONG-DAN.txt`.

## [2.7.0] — 2026-12-29

### Thêm mới

- **Gọt hàng loạt tệp `.docx` và cả thư mục:**
  - Nút **Gọt hàng loạt…** trên tab **Gọt Chữ** mở hộp thoại mới (`IDD_BATCH`, `src/native/addin/batch.cpp`): chọn nhiều tệp qua hộp thoại Open đa chọn (**Thêm tệp…**) và/hoặc cả thư mục qua `IFileOpenDialog` (`FOS_PICKFOLDERS`, **Thêm thư mục…**, tùy chọn **Gồm cả thư mục con**); chỉ nhận `.docx`, bỏ qua tệp tạm `~$…`, `.doc`, `.docm`, `.pdf`, chống trùng theo đường dẫn (không phân biệt hoa/thường), tối đa 2000 tệp.
  - Chọn chuẩn **Tự động nhận diện / Quy định chung / Hành chính NĐ 30 / APA 7**, bật/tắt **Sửa ký tự & dấu câu**, **Áp dụng thể thức**, **Sửa chữ trong đầu/chân trang có sẵn**, 4 quy tắc V06/V07/V08/V10 và V09 (giữ nguyên / kiểu cũ / kiểu mới), điền sẵn từ thiết lập hiện tại (không đổi thiết lập hiện tại hay mặc định/preset).
  - Hai kiểu lưu: **Lưu bản sao cạnh tệp gốc** (`<tên>-gotchu.docx` cùng thư mục) hoặc **Ghi đè tệp gốc (có xác nhận)** — hộp thoại xác nhận nêu rõ số tệp sẽ bị thay thế; chọn **No** không thay đổi gì. Tệp không có thay đổi được bỏ qua (không tạo bản sao/không ghi đè). Tệp đang mở trong Word, tệp bản sao đang mở, tệp chỉ đọc (khi ghi đè), tệp bị chiếm dụng, tệp không phải gói OOXML `.docx` (hỏng/mật khẩu) được kiểm tra trước và báo lỗi riêng.
  - Mỗi tệp được xử lý tuần tự qua `Documents.Open` → `wd::readSnapshot`/`wd::apply` (đúng chuẩn/quy tắc, tôn trọng Từ điển bảo vệ và tô vàng/bookmark `gotchu_skip`) → `Save`/`SaveAs` (tương thích Word 2007) → `Close`; tạm tắt `ScreenUpdating`/`DisplayAlerts`, tắt `TrackRevisions` trên tài liệu đang mở để tệp kết quả không kèm revision mới, rồi kích hoạt lại tài liệu gốc của người dùng và khôi phục trạng thái Word.
  - **Báo cáo từng tệp** trong khung KẾT QUẢ và dòng trạng thái: `✓ <nguồn> → <bản sao> (N vị trí đã sửa[, có áp thể thức])`, `✓ <tệp> (đã ghi đè, …)`, `• <tệp> (không có thay đổi — bỏ qua)`, `✗ <tệp>: <lý do>`, cuối cùng `Xong: N tệp — X thành công, Y lỗi.`; trong lúc chạy, các điều khiển bị khóa và dòng trạng thái hiển thị `Đang xử lý i/N: <tên>`.
  - Giao diện Việt/Anh đầy đủ (`batch.*` trong `localization.cpp`), ghi chú trong `HUONG-DAN.txt`; nút **Xóa hết**, **Đóng**; khi đang chạy, nút Đóng/Alt+F4 bị chặn để không đóng hộp thoại giữa chừng.
- **Kiểm thử & tài liệu:** automation Word 365 64-bit cho Gọt hàng loạt: **55/55 mục đạt** (tiếng Việt) và **11/11 mục đạt** (tiếng Anh) — trạng thái ban đầu, thêm nhiều tệp một lần, lọc đuôi, thêm thư mục không/có đệ quy, chống trùng, chạy sao chép với Tự động nhận diện (01-general → Quy định chung, 02-apa → APA 7 + Times New Roman 12 + en dash, 11-admin → Hành chính + Times New Roman 14), tệp không đổi bị bỏ qua, tệp hỏng/đang mở/chỉ đọc báo lỗi đúng, tệp gốc không bị đổi khi sao chép, ghi đè có xác nhận (No không đổi gì; Yes ghi đè + áp quy tắc V06–V10 + bật đầu/chân trang, giữ định dạng header), tài liệu người dùng không bị ảnh hưởng; 55/55 kiểm thử lõi vẫn đạt; ảnh mới `batch.png`, `batch-en.png`; cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 14), `docs/KIEN-TRUC.md`, `docs/CAI-DAT.md`, `HUONG-DAN.txt`.

## [2.6.0] — 2026-12-29

### Thêm mới

- **Mở rộng phạm vi sửa ký tự/dấu câu sang footnote, endnote và hộp chữ/hình khối** (đặc biệt hữu ích cho APA 7 — trích dẫn trong footnote/endnote cũng được chuyển nháy cong, en dash khoảng số, bỏ phẩy…):
  - **Footnote** (`doc.Footnotes`) và **endnote** (`doc.Endnotes`): mọi đoạn trong từng chú thích (kể cả chú thích nhiều đoạn) được áp dụng quy tắc ký tự/dấu câu V01–V05/APA và quy tắc tùy chọn V06–V10 đang bật, tôn trọng Từ điển bảo vệ và tô vàng (bỏ qua). Không áp thể thức (phông/cỡ/canh lề/giãn dòng) cho chú thích.
  - **Hộp chữ/hình khối** (`doc.Shapes` có `TextFrame.HasText`, kể cả text box nằm trong nhóm `GroupItems`): sửa ký tự/dấu câu cho từng đoạn trong hộp, giữ nguyên định dạng chữ; không áp thể thức.
  - **Tùy chọn mới “Sửa chữ trong đầu/chân trang có sẵn”** (mặc định **tắt**, lưu trong profile/preset với khóa `headersFooters`): khi bật, sửa ký tự/dấu câu trong header/footer đã có nội dung (cả 3 loại primary / first page / even pages của từng section, bỏ qua header/footer đang `LinkToPrevious` để không xử lý trùng; header/footer trống vẫn để cho phần số trang tự động của NĐ 30/APA). **Chỉ sửa chữ, không đổi bố cục** (phông, cỡ, in đậm/nghiêng, canh lề, giãn dòng… giữ nguyên), không chèn thêm số trang/không đổi PageSetup.
  - **Cơ chế toạ độ & hoàn tác giữ nguyên:** mọi hunk trong mọi story đều được kiểm tra `Range.Text` khớp văn bản cũ trước khi ghi (fail-closed; nếu lệch thì dừng và không sửa gì), rồi ghi trong cùng `UndoRecord` theo thứ tự ngược từ cuối về đầu; `Ctrl+Z` một lần hoàn tác cả bài chính lẫn footnote/endnote/hộp chữ/header/footer.
  - **Xử lý ký tự ẩn (footnote/endnote reference mark, neo hình nội tuyến…)** trong cùng đoạn: dựng lại văn bản với ký hiệu ẩn giữ chỗ (`U+FFFC`) để toạ độ 1:1 với Word, nên sửa được cả đoạn có chèn footnote/endnote mà không làm mất dấu tham chiếu (trước đây các đoạn đó bị lệch toạ độ và dừng với lỗi “Không xác định được dùng vị trí ký tự…”); ký hiệu ẩn được lọc khỏi Xem trước/Chi tiết/báo cáo.
  - **Xem trước / Chi tiết / Kết quả:** thêm dòng “Vùng mở rộng: chú thích chân trang: N đoạn, chú thích cuối trang: N đoạn, hộp chữ/hình khối: N, đầu/chân trang: N đoạn (bỏ qua: N đoạn).” khi có; tab **Chi tiết thay đổi** ghi tiêu đề theo nguồn (`Chú thích chân trang 1 — …`, `Chú thích cuối trang 1 — …`, `Hộp chữ/hình khối 1 — …`, `Đầu trang (mục 1) — …`, `Chân trang (mục 1) — …`) cùng nhãn quy tắc; hộp thoại **Kết quả** có mục **VÙNG MỞ RỘNG (CHÚ THÍCH, HÌNH KHỐI, ĐẦU/CHÂN TRANG)**; báo cáo Sao chép nối phần văn bản sau khi Gọt của các vùng mở rộng sau bài chính.
  - **Phạm vi & giới hạn:** khi chọn **Chỉ vùng chọn** chỉ xử lý đoạn được chọn trong bài chính (không đụng chú thích/hộp chữ/header/footer); bookmark `gotchu_skip` áp dụng cho bài chính, còn đoạn trong vùng mở rộng bị bỏ qua khi **tô vàng** (không sửa ký tự); không xử lý comment, tracked changes có sẵn, hộp chữ nằm trong header/footer hay hình nội tuyến; header/footer chỉ được sửa ký tự khi bật tùy chọn, không áp thể thức/số trang cho vùng mở rộng.
  - **Ghi chú chung trong Kết quả** và thông báo “Header/footer đang có nội dung…” được cập nhật cho đúng hành vi mới.
- **Kiểm thử & tài liệu:** bổ sung kiểm tra preset cho `headersFooters` (tổng **55/55 đạt**); automation Word 365 64-bit: **36/36 mục đạt** (tiếng Việt) và **6/6 mục đạt** (tiếng Anh) cho: mặc định tắt tùy chọn header/footer, Xem trước/Chi tiết có footnote (kể cả footnote 2 đoạn)/endnote/text box/nhóm hình, áp dụng thật + kiểm tra nội dung từng story, giữ nguyên định dạng chữ của footnote (8 pt) & header/footer (font/cỡ/canh lề) khi bật tùy chọn, **một `Undo(1)` khôi phục toàn bộ mọi story** (cả khi bật/tắt tùy chọn), APA 7 (endnote `45-67` → `45–67`, giữ `&`; footnote/header/footer không bị áp thể thức trong khi bài chính thành Times New Roman 12); các kịch bản tính năng 4 (29/29 + 7/7) và 5 (30/30 + 7/7) vẫn đạt; ảnh mới `options-extras.png`/`options-extras-preview.png`, làm mới ảnh Tùy chọn (thêm checkbox) & bộ cài; cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 13 + mục 10/11), `docs/KIEN-TRUC.md`, `docs/CAI-DAT.md`, `HUONG-DAN.txt`.

## [2.5.0] — 2026-12-29

### Thêm mới

- **Quy tắc tùy chọn V06–V10 (mặc định tắt):** thêm tab **Quy tắc thêm** trong **Tùy chọn & Xem trước** với 5 quy tắc bật riêng — không bật thì hành vi V01–V05/APA giữ nguyên như trước:
  - **V06 — Khoảng trắng thừa:** bỏ space/tab thừa trước dấu câu (`. , ; : ! ? …`) và trước dấu đóng ngoặc `) ] }`, sau dấu mở ngoặc `( [ {`, gộp nhiều space/tab liền nhau thành một space, bỏ khoảng trắng cuối đoạn; giữ nguyên khoảng trắng thụt lề đầu đoạn (và đầu dòng sau ngắt dòng mềm).
  - **V07 — Dấu ba chấm:** `...` → `…` (mỗi cụm 3 dấu chấm; `..` giữ nguyên; idempotent).
  - **V08 — Gạch đầu dòng:** thống nhất `•`, `▪`, `+` ở đầu đoạn (sau thụt lề) thành `-`; dấu `+` chỉ đổi khi theo sau là khoảng trắng/chữ cái (giữ `+84…`, `+5`, phép cộng giữa dòng).
  - **V09 — Vị trí dấu thanh kiểu cũ/mới:** chọn **Giữ nguyên (mặc định)** / **Kiểu cũ** (`hoà, thuỷ, khoẻ` — dấu trên nguyên âm thứ hai) / **Kiểu mới** (`hòa, thủy, khỏe` — dấu trên nguyên âm thứ nhất) cho vần mở `oa`, `oe`, `uy`; giữ nguyên `qu` (`quý`, `quỳ`) và vần có phụ âm cuối (`hoàn`, `hoàng`); xử lý cả chữ hoa.
  - **V10 — Ngày tháng NĐ 30:** `ngày 5 tháng 1 năm 2026` → `ngày 05 tháng 01 năm 2026` (đệm `0` cho ngày/tháng 1 chữ số; không phân biệt hoa/thường `Ngày/Tháng/Năm`; kiểm tra ngày 1–31, tháng 1–12, năm 4 chữ số; giữ nguyên khoảng trắng gốc giữa các từ).
  - Mọi quy tắc tôn trọng **Từ điển bảo vệ** và đoạn bỏ qua (tô vàng / bookmark `gotchu_skip`), chạy sau V01–V05/APA và áp dụng cho cả 3 chuẩn (Quy định chung, Hành chính, APA 7).
  - Lưu trong cùng profile/preset: `v06Spaces`, `v07Ellipsis`, `v08Bullets`, `v09Tone` (`keep|old|new`), `v10Dates` trong `presets.txt`; thiếu khóa = tắt (tương thích `presets.txt` cũ). Preset mẫu vẫn để tắt cả 5 quy tắc; **Lưu thành preset…** / **Lưu làm mặc định** / **Khôi phục mặc định** / menu **Áp dụng preset** / **Gọt nhanh** / các nút Gọt theo chuẩn đều áp dụng đúng quy tắc đang bật.
  - **Xem trước & Chi tiết thay đổi:** bật/tắt bất kỳ quy tắc nào (hoặc đổi V09) sẽ xóa bản xem trước cũ và tắt nút Sao chép; tóm tắt ghi rõ “Quy tắc thêm: V06, V07, …” và đếm riêng từng loại (`khoảng trắng thừa`, `dấu ba chấm → …`, `gạch đầu dòng → -`, `vị trí dấu thanh`, `ngày tháng → 05/01`); hộp thoại **Kết quả** cũng liệt kê các loại này.
  - **Chi tiết thay đổi dễ đọc hơn:** danh sách Trước → Sau chuyển sang **diff theo token** (từ/số/cụm khoảng trắng/dấu câu) — `[V09] Trước: [hoà] → Sau: [hòa]`, `[V10] Trước: [5] → Sau: [05]`, `[V06] Trước: [··] → Sau: [·]` — thay vì các mảnh ký tự rời; gộp các thay đổi sát nhau (cách nhau 1–2 khoảng trắng) thành một dòng; khoảng trắng đơn độc hiển thị bằng `·` (tab bằng `→`).
  - **Áp dụng vào Word:** `word_adapter` hỗ trợ hunk **chèn thuần** (V10 đệm `0` trước ngày/tháng) và xoá sát cuối đoạn bằng `Range.Text = ""` để Word không để sót một space cuối đoạn (lỗi gặp với V06).
- **Kiểm thử & tài liệu:** thêm 8 kiểm thử lõi cho V06–V10, kết hợp APA + Từ điển bảo vệ, idempotent và preset (tổng **55/55 đạt**); automation Word 365 64-bit: **30/30 mục đạt** (tiếng Việt) và **7/7 mục đạt** (tiếng Anh) cho tab Quy tắc thêm, mặc định tắt, bật/tắt + xóa xem trước, tóm tắt/chi tiết, sao chép báo cáo, V09 kiểu cũ/mới, đổi preset về tắt, **Áp dụng** thật vào tài liệu (kể cả đệm `0` và xoá space cuối đoạn) và giữ thiết lập khi mở lại Tùy chọn; ảnh minh họa mới `options-rules.png`, `options-details-rules.png`, cập nhật `options-details.png`/`options-preview.png`/`options-presets.png`/`options-protected.png`/`setup-vi.png`/`setup-en.png`; cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 12 + bảng profile mục 10), `docs/KIEN-TRUC.md`, `docs/CAI-DAT.md`, `HUONG-DAN.txt`.

## [2.4.0] — 2026-12-28

### Thêm mới

- **Xem trước trực quan hơn:** vùng bên phải hộp thoại **Tùy chọn & Xem trước** giờ là thanh tab gồm **Xem trước**, **Chi tiết thay đổi** và **Từ điển bảo vệ** (tab điều khiển bằng chuột hoặc `Ctrl+Tab`).
  - **Tab Xem trước — tô màu thay đổi ngay trong văn bản:** khung xem trước dùng **RichEdit** (`Msftedit.dll` → `RICHEDIT50W`, fallback `Riched20.dll` → `RichEdit20W`, cuối cùng là ô `EDIT` văn bản thuần). Phần ký tự bị bỏ tô **đỏ + gạch ngang**, phần được thêm tô **xanh đậm**, phần giữ nguyên không đổi màu; dòng chú thích quy ước màu nằm ngay trên khung. Bản xem trước vẫn tôn trọng **Từ điển bảo vệ**, đoạn bỏ qua (tô vàng / bookmark `gotchu_skip`), chuẩn đang chọn và nút **Sửa ký tự & dấu câu**; giới hạn 30.000 ký tự kèm dòng “còn … ký tự; bản xem trước đã rút gọn”; nếu hệ thống không có RichEdit, khung tự lùi về văn bản thuần và dòng chú thích đổi theo.
  - **Tab Chi tiết thay đổi:** liệt kê từng thay đổi **Trước → Sau** theo đoạn (`Đoạn N — X thay đổi:`) kèm nhãn quy tắc **V01–V05 / APA / Khác** (ví dụ `[V03 — “&” → “và”] Trước: [&] → Sau: [và]`, `[V04 — bỏ phẩy trước “và”] Trước: [,] → Sau: [(trống)]`). Khi lần xem trước có áp thể thức, thêm mục **Thể thức dự kiến** liệt kê từng đoạn theo kiểu khối (thân bài, Quốc hiệu, Nơi nhận, mục tham khảo APA…). Tối đa 500 thay đổi ký tự + 500 dòng thể thức, phần dư ghi rõ số còn lại; khi tắt **Sửa ký tự & dấu câu**, danh sách chỉ còn phần thể thức.
  - **Nút Sao chép báo cáo** (cạnh nút **Áp dụng**): bật sau khi **Xem trước** thành công; bấm để sao chép vào clipboard báo cáo văn bản thuần gồm tiêu đề `Gọt Chữ — Báo cáo xem trước`, phần tóm tắt, **CHI TIẾT THAY ĐỔI** và **VĂN BẢN SAU KHI GỌT** (văn bản cuối, không chứa phần cũ bị gạch ngang) kèm thông báo “Đã sao chép báo cáo vào clipboard.”. Báo cáo tiện để dán vào email/ghi chú hoặc kiểm tra chéo trước khi Áp dụng.
  - **Tự xóa bản xem trước cũ:** đổi bất kỳ thiết lập nào (preset, chuẩn, phạm vi, sửa ký tự/thể thức, Theo dõi thay đổi, tùy chọn bỏ qua, nội dung Từ điển bảo vệ, Khôi phục mặc định) sẽ trả ô tóm tắt/chi tiết về gợi ý mặc định, xóa khung xem trước và tắt nút **Sao chép báo cáo** cho tới khi bấm **Xem trước** lại.
  - **Từ điển bảo vệ** chuyển vào tab riêng cùng tên (vẫn lưu tự động vào `%LOCALAPPDATA%\Gotchu\protected-terms.txt` khi đóng hộp thoại như trước).
- **Kiểm thử & tài liệu:** 47/47 kiểm thử lõi vẫn đạt; bổ sung kịch bản automation trên Word 365 64-bit cho toàn bộ tính năng — **29/29 mục đạt** (tiếng Việt) và **7/7 mục đạt** (tiếng Anh): lớp RichEdit, click đổi 3 tab, nội dung diff nội tuyến, danh sách Trước → Sau + nhãn quy tắc, thể thức dự kiến theo đoạn, nút Sao chép + nội dung clipboard, xóa xem trước khi đổi preset/từ điển/checkbox, chế độ chỉ thể thức; ảnh minh họa mới `options-preview.png` (xem trước tô màu), `options-details.png`, `options-presets.png`, `options-protected.png`, `setup-vi.png`/`setup-en.png`; cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 11), `docs/KIEN-TRUC.md`, `docs/CAI-DAT.md`, `HUONG-DAN.txt`.

## [2.3.0] — 2026-12-28

### Thêm mới

- **Thiết lập mặc định & preset:** mỗi profile lưu 6 lựa chọn — chuẩn áp dụng (`auto`/`general`/`admin`/`apa`), phạm vi (`document`/`selection`), bật/tắt sửa ký tự & dấu câu, bật/tắt áp thể thức, 2 tùy chọn bỏ qua (tô nền vàng / bookmark `gotchu_skip`). **Theo dõi thay đổi** và **Từ điển bảo vệ** vẫn là thiết lập riêng, không nằm trong preset.
  - Thanh **PRESET** trên đầu hộp thoại **Tùy chọn & Xem trước**: `— Tùy chỉnh —`, `Mặc định`, các preset đã lưu; chọn để nạp vào các ô, sửa bất kỳ ô nào sẽ tự chuyển về `— Tùy chỉnh —`.
  - **Lưu làm mặc định** — đặt thiết lập hiện tại làm mặc định (khởi tạo thiết lập hiện tại mỗi lần mở Word; **Gọt nhanh** dùng đúng chuẩn ưa dùng, phạm vi, bật/tắt sửa ký tự/thể thức và quy tắc bỏ qua đã lưu).
  - **Khôi phục mặc định** — trả mặc định về ban đầu (Tự động nhận diện, Toàn bộ tài liệu, bật cả 3 tùy chọn sửa/thể thức, bật cả 2 tùy chọn bỏ qua); các preset đã lưu được giữ nguyên.
  - **Lưu thành preset…** (dialog đặt tên riêng, tối đa 60 ký tự, tối đa 30 preset; chống tên rỗng/tên dành riêng, hỏi ghi đè nếu trùng) và **Xóa preset** (có xác nhận). Tạo sẵn 2 preset mẫu khi chưa có tệp: **Văn bản cơ quan** (Hành chính NĐ 30) và **Tiểu luận APA** (APA 7).
  - **Menu động “Áp dụng preset”** trên tab **Gọt Chữ**: *Áp dụng thiết lập mặc định*, các preset đã lưu, *Quản lý preset…* (mở Tùy chọn). Chọn preset → Gọt ngay theo đúng profile của preset (kể cả phạm vi vùng chọn) và đặt làm thiết lập hiện tại của phiên.
  - Nút **Áp dụng** trong Tùy chọn chỉ áp dụng cho lần Gọt hiện tại + đặt làm thiết lập hiện tại của phiên, **không** tự đổi mặc định đã lưu.
  - Lưu trong `%LOCALAPPDATA%\Gotchu\presets.txt` (UTF-8, khối `[default]` / `[preset]` + `key=value`, đọc chịu lỗi; tự tạo khi thiếu, đồng bộ tùy chọn bỏ qua từ registry khi nâng cấp từ 2.2.0).
- **Kiểm thử & tài liệu:** thêm 3 kiểm thử lõi cho preset (tổng **47/47 đạt**); cập nhật README (VN/EN) và ảnh minh họa, `docs/QUY-TAC.md` (mục 10), `docs/CAI-DAT.md`, `docs/KIEN-TRUC.md`, `SECURITY.md`, `HUONG-DAN.txt` trong gói zip.

## [2.2.0] — 2026-12-28

### Thêm mới

- **Từ điển bảo vệ:** ô nhập nhiều dòng trong **Tùy chọn & Xem trước** — mỗi dòng một từ/cụm luôn được giữ nguyên (tên riêng, thương hiệu, tiêu đề đặc biệt… như `ACME & CO`, `eBay & PayPal`, `Works Cited`, `A, B, và C`, `2020-2025`); khớp chuỗi con **không phân biệt hoa/thường**, gộp cụm chồng lấn; mọi quy tắc V01–V05/APA (gạch, nháy, `&`, phẩy trước “và”, en dash) không sửa ký tự bên trong vùng bảo vệ, phần ngoài vẫn được Gọt bình thường. Dòng trống bị bỏ qua, dòng bắt đầu bằng `#` là ghi chú.
  - Lưu tự động vào `%LOCALAPPDATA%\Gotchu\protected-terms.txt` (UTF-8 có BOM, mỗi dòng một mục) ngay khi đóng hộp thoại Tùy chọn — kể cả bấm **Đóng**/Esc, không cần **Áp dụng**.
  - Xem trước và Kết quả phản ánh đúng từ điển bảo vệ (số thay đổi chỉ tính phần thực sự được sửa; Xem trước hiển thị “Từ điển bảo vệ: N từ/cụm”).
- **Vùng bỏ qua:** hai tùy chọn trong nhóm **BỎ QUA** của **Tùy chọn & Xem trước** (mặc định bật, ghi nhớ trong registry `SkipYellowHighlight`, `SkipBookmark`):
  - **Bỏ qua đoạn tô nền vàng** — đoạn được tô vàng cả đoạn hoặc có phần được tô vàng (kể cả khi đoạn nhiều màu) không bị sửa ký tự và không bị áp thể thức (giữ nguyên phông, cỡ, canh lề, giãn dòng, thụt dòng…).
  - **Bỏ qua đoạn có bookmark `gotchu_skip`** — đoạn giao với bookmark `gotchu_skip` (không phân biệt hoa/thường) được bỏ qua hoàn toàn như trên. *Lưu ý:* Word không cho dấu `-` trong tên bookmark (“Bad bookmark name”), nên tên đúng là `gotchu_skip`; add-in vẫn nhận `gotchu-skip` nếu tài liệu có sẵn.
  - Đoạn bị bỏ qua không tham gia nhận diện chuẩn, không được tính vào layout counts; hộp thoại Kết quả ghi “Đã bỏ qua N đoạn…”. Nếu mọi đoạn trong phạm vi đều bị bỏ qua → báo lỗi “Tất cả đoạn trong phạm vi đã chọn đều bị bỏ qua…” và không sửa gì.
  - Khi áp thể thức, phông nền giờ được đặt theo từng đoạn **sẽ định dạng** thay vì toàn bộ `Content.Font`, nhờ vậy đoạn bị bỏ qua và đoạn trong bảng hoàn toàn không bị đổi phông.
- **Kiểm thử & tài liệu:** thêm 4 kiểm thử lõi (tổng **44/44 đạt**) cho Từ điển bảo vệ và planner bỏ qua đoạn; cập nhật README (VN/EN) với ảnh minh họa mới (`word-skip.png`, `result-skip.png`, `options-preview.png`), `docs/QUY-TAC.md` (mục 9), `docs/CAI-DAT.md`, `docs/KIEN-TRUC.md`, `HUONG-DAN.txt` trong gói zip.

## [2.1.0] — 2026-12-28

### Thêm mới

- **Chế độ Theo dõi thay đổi (Track Changes):** bật nút **Theo dõi thay đổi** trên tab **Gọt Chữ** (hoặc ô **Theo dõi thay đổi (Track Changes)** trong **Tùy chọn & Xem trước** — hai nơi đồng bộ, ghi nhớ lựa chọn trong `HKCU\Software\BeSuaIT\Gotchu\TrackChanges`, mặc định tắt):
  - Khi bật, mọi thay đổi của Gọt Chữ (ký tự lẫn định dạng đoạn/trang/header) được Word ghi thành revision để bạn duyệt **Accept/Reject** trong thẻ **Review** như bình thường.
  - Add-in ghi nhớ trạng thái `TrackRevisions`/`TrackFormatting` của Word, bật trong lúc ghi rồi **khôi phục đúng trạng thái cũ** sau khi Gọt (kể cả khi Word đã bật sẵn hoặc có lỗi giữa chừng); tài liệu đang được bảo vệ thì không đụng thiết lập Track Changes.
  - Nếu Word đang bật Track Changes sẵn (nút của Gọt Chữ tắt), add-in vẫn ghi nhận và báo rõ trong hộp thoại Kết quả.
  - Hộp thoại **Kết quả** có mục **THEO DÕI THAY ĐỔI** ghi số revision đã tạo; footer nhắc duyệt trong thẻ Review và `Ctrl+Z` hoàn tác cả lần Gọt (Word 2010+; Word 2007 không gom `UndoRecord`). Khi không có thay đổi nào, footer báo “Không có thay đổi nào được ghi vào tài liệu.”
  - Tài liệu đang có revision chưa duyệt: Gọt Chữ dừng với thông báo yêu cầu **Accept/Reject** hết trong thẻ Review trước khi Gọt tiếp (không chồng revision / sửa dở dang).
  - Thanh trạng thái Word hiển thị thêm “Theo dõi thay đổi: bật” khi bật; giao diện tiếng Anh có đầy đủ chuỗi tương ứng.
  - Tài liệu: cập nhật README (VN/EN), `docs/QUY-TAC.md` (mục 8), `docs/CAI-DAT.md`, `docs/KIEN-TRUC.md`; cập nhật ảnh minh họa (`ribbon-tab.png`, `options-preview.png`, thêm `word-track.png`, `result-track.png`).

## [2.0.0] — 2026-12-27

### Thay đổi lớn

- **Viết lại add-in sang native C++ / Win32 COM** (`src/native/`): **không còn phụ thuộc .NET Framework**, không cần Visual C++ Runtime (liên kết static CRT), không cần Office PIAs lúc build hay chạy. Toàn bộ logic lõi (Normalizer, Diff, Detector, FormatPlanner) được port sang C++ và kiểm chứng bằng **40 kiểm thử native** (`src/native/tests/tests.cpp`).
- **Hỗ trợ Word cũ và Windows cũ:** chạy trên **Word 2007, 2010, 2013, 2016, 2019, 2021, Microsoft 365** và **Windows 7 SP1 trở lên** — cả bản **32-bit và 64-bit**:
  - Add-in có hai DLL native: `Gotchu.AddIn.x86.dll` (Word 32-bit) và `Gotchu.AddIn.x64.dll` (Word 64-bit).
  - Ribbon dùng customUI 2006/01 + `loadImage` để tương thích Word 2007 (vẫn chạy tốt trên Word 2010–365).
  - Word 2007 không có `UndoRecord`: add-in vẫn áp dụng thay đổi nhưng không gom được một bước hoàn tác; hộp thoại Kết quả hiển thị ghi chú. Word 2010+ giữ nguyên hoàn tác một lần `Ctrl+Z`.
- **Bộ cài native một tệp mới** `Gotchu-Setup-2.0.0.exe` (Win32 x86, static CRT, DPI-aware, giao diện vi/en): nhúng sẵn cả hai DLL, tự nhận biết Word 32/64-bit để hiển thị, cài đặt/sửa registry cho **cả hai view** (64-bit và `WOW6432Node`), từ chối khi Word đang mở, gỡ cài đặt sạch. Một bộ cài duy nhất dùng cho cả Windows/Word cũ và mới — không cần tách hai bản.
- **Tự cập nhật native:** kiểm tra GitHub Releases API qua WinHTTP (TLS 1.2), tải bộ cài mới vào cùng thư mục, xác minh SHA-256 bằng Windows CNG (BCrypt), dùng helper tạm chờ tiến trình cũ thoát → tự xóa bộ cài cũ → mở bộ cài mới → tự xóa helper.
- **Giao diện Win32 native** cho các hộp thoại Kết quả, Tùy chọn & Xem trước và bộ cài, giữ nguyên phong cách màu xanh Gọt Chữ, icon Gọt Chữ, song ngữ Việt/Anh (kể cả ghi chú thể thức ở chế độ tiếng Anh). Các dialog tự scale theo DPI.
- **Script & CI:** `scripts/build.ps1` / `build-setup.ps1` / `package.ps1` chỉ cần Visual Studio Build Tools (MSVC + Windows SDK), không cần Microsoft Office; `install.ps1`/`uninstall.ps1` cập nhật cho DLL native và hai view registry; CI build add-in, bộ cài, zip và upload artifact không cần PIAs Office.
- **Tài liệu:** cập nhật README (VN/EN) — bổ sung mục **Ảnh minh họa** (tab ribbon, Tùy chọn & Xem trước, hộp thoại Kết quả, bộ cài) — cùng `docs/CAI-DAT.md`, `docs/KIEN-TRUC.md`, `docs/QUY-TAC.md`, `CONTRIBUTING.md`, `SECURITY.md`, `NOTICE.md` cho kiến trúc native, yêu cầu Windows 7+/Word 2007+ và giới hạn của Word 2007.

### Sửa lỗi

- **Thông báo lỗi cập nhật rõ ràng:** bộ cài hiển thị cả nội dung lỗi lẫn mã lỗi thay vì chỉ "mã lỗi 12175" — ví dụ lỗi TLS/SSL kèm hướng dẫn cài KB3140245 + bật TLS 1.2 trên Windows 7, không kết nối được máy chủ, hết thời gian chờ, chứng chỉ không hợp lệ, HTTP 403/404 kèm lý do và thông báo `message` từ GitHub. Kiểm tra cập nhật thủ công hoặc tải bộ cài lỗi sẽ hiện hộp thoại đầy đủ; kiểm tra tự động ghi rõ lỗi trong dòng trạng thái.
- **Tự cập nhật không còn bị chặn bởi TLS trên Windows cũ:** bộ cài thử WinHTTP trước; nếu gặp lỗi TLS/kết nối (ví dụ mã 12175 trên Windows 7 chưa có KB3140245), tự động thử lại bằng TLS nội bộ — **mbedTLS 2.28.8** (mã nguồn trong `third_party/mbedtls/`, Apache-2.0) + bộ chứng chỉ CA gốc Mozilla nhúng sẵn (`src/native/setup/resources/cacert.pem`), chỉ TLS 1.2, xác minh chuỗi chứng chỉ và hostname, tự theo redirect. Không cần cài KB3140245 hay bật TLS 1.2 ở Windows; bộ cài lớn hơn ~640 KB. Có biến môi trường `GOTCHU_FORCE_TLS_FALLBACK=1` để ép dùng TLS nội bộ khi kiểm thử.
- **Nhận diện Office đúng phiên bản:** bộ cài hiển thị cả phiên bản lẫn kiến trúc, ví dụ "Microsoft Word: phiên bản 2010 (32-bit)", "Microsoft 365 (64-bit)", "phiên bản 2016 trở lên (64-bit)" — nhận từ Click-to-Run (`Platform` + `VersionToReport` + `ProductReleaseIds`), khóa `InstallRoot` (12/14/15/16), `App Paths\Winword.exe` hoặc chính tệp `WINWORD.EXE` (kèm `ProductName` trong Registration cho Office 2016/2019/2021/365).
- **Đổi ngôn ngữ trong bộ cài tức thì:** khi chọn Tiếng Việt/English, dòng trạng thái kiểm tra cập nhật (đang kiểm tra, dùng bản mới nhất, lỗi…) được dịch lại theo ngôn ngữ mới thay vì giữ nguyên ngôn ngữ cũ.
- **Ảnh minh họa trên GitHub:** thêm `docs/screenshots/` (tab Gọt Chữ, nhóm trên tab Home, Tùy chọn & Xem trước, hộp thoại Kết quả cho NĐ 30 / Quy định chung / APA 7, bộ cài Việt/Anh) và mục **Ảnh minh họa / Screenshots** trong README hai thứ tiếng.

### Đã loại bỏ

- Mã nguồn C#/.NET Framework cũ (`src/Gotchu.Core`, `src/Gotchu.AddIn`, `src/Gotchu.Setup`, `src/Gotchu.Tests`, `src/SharedInfo.cs`) — thay bằng `src/native/` và `src/native/version.h`.

## [1.0.0] — 2026-12-27

### Thêm mới

- **COM Add-in gốc cho Microsoft Word** (C# / .NET Framework 4.8, Windows x64) — hiển thị trong **File → Options → Add-ins → Manage: COM Add-ins → Go…**, không dùng task pane:
  - **Tab Home → nhóm “Gọt Chữ”**: `Gọt nhanh`, `Chỉ vùng chọn`, `Tùy chọn…`.
  - **Tab ribbon riêng “Gọt Chữ”**:
    - Nhóm **Gọt nhanh**: `Gọt nhanh` (tự nhận diện chuẩn), `Chỉ vùng chọn` (toggle), `Tùy chọn & Xem trước…`.
    - Nhóm **Gọt theo chuẩn**: `Quy định chung`, `Hành chính (NĐ 30)`, `APA 7`.
    - Nhóm **Thông tin**: `Quy tắc & giới hạn`, `Hướng dẫn cài đặt`, `Báo lỗi`.
  - Biểu tượng tùy chỉnh trên ribbon (PNG nhúng, chuyển thành `IPictureDisp`); tooltip/screentip tiếng Việt.
  - Hộp thoại **Tùy chọn & Xem trước**: chọn chuẩn (Tự động / Quy định chung / Hành chính NĐ 30 / APA 7), phạm vi (toàn bộ / vùng chọn), bật/tắt sửa ký tự & dấu câu và thể thức; xem trước văn bản sau khi Gọt, thống kê thay đổi, khối thể thức dự kiến; Áp dụng ngay từ hộp thoại.
  - Hộp thoại **Kết quả**: chuẩn đã áp dụng, dấu hiệu nhận diện, thống kê theo từng loại thay đổi, khối thể thức đã định dạng, ghi chú.
  - Quy tắc ký tự & dấu câu: V01 gạch dài → `-`; V02 nháy thẳng → nháy cong; V03 `&` → “và” trong phần tiếng Việt (giữ trong R&D, AT&T, Johnson & Johnson…); V04 bỏ phẩy trước “và”; V05 nháy đơn cong cho trích lồng.
  - APA 7: giữ `&`, giữ phẩy trước “và”, đổi khoảng số/trang sang en dash `–` (bỏ qua số điện thoại), nháy cong.
  - Thể thức NĐ 30: A4, lề 2,0/2,0/3,0/1,6 cm, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm; định dạng các khối Quốc hiệu, Tiêu ngữ, địa danh ngày tháng, Số/Ký hiệu, V/v, tên loại, trích yếu “Về việc…”, Kính gửi, Nơi nhận, quyền hạn ký, Phụ lục; số trang giữa lề trên, ẩn trang đầu.
  - Thể thức APA 7: A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, canh trái, thụt đầu dòng 1,27 cm; giữ canh lề đoạn tiêu đề hiện có; thụt treo mục tài liệu tham khảo; số trang góc trên bên phải.
  - Sửa đúng đoạn ký tự đích bằng Myers diff + kiểm tra toạ độ `Range` tuyệt đối trước khi ghi (fail-closed), giữ định dạng xung quanh.
  - **Hoàn tác một bước**: toàn bộ thay đổi (ký tự, định dạng đoạn, trang, header) nằm trong một `UndoRecord` “Gọt Chữ”; `Ctrl+Z` một lần trả lại nguyên trạng. Khi lỗi giữa chừng, add-in cố gắng `Undo(1)` để không để tài liệu dở dang.
  - Không ghi đè header/footer đang có nội dung; không tự thêm số trang cho tài liệu nhiều section; bỏ qua định dạng bố cục cho đoạn trong bảng.
- **Installer không cần Admin** (`scripts/install.ps1` / `uninstall.ps1`): sao chép DLL vào `%LOCALAPPDATA%\Gotchu`, đăng ký COM + COM Add-in trong `HKCU`, gỡ sạch khi cần; từ chối Office 32-bit với thông báo rõ.
- **Build & đóng gói**: `scripts/build.ps1` (csc.exe .NET Framework, không cần Visual Studio/Node), `scripts/test.ps1`, `scripts/package.ps1` (zip phát hành gồm DLL, installer, hướng dẫn, LICENSE, NOTICE).
- **Kiểm thử**: 40 kiểm thử C# cho Normalizer, Detector, Myers Diff, FormatPlanner, nhãn hiển thị; kiểm chứng thủ công trong Word desktop 64-bit (ribbon, admin, APA, quy định chung + bảng, vùng chọn, header có sẵn, hoàn tác một bước, xem trước).
- **Skill văn bản độc lập** trong `skill/` (chỉ Markdown, không script): `SKILL.md`, `references/nghi-dinh-30.md`, `references/apa-7.md`.
- **Tài liệu & cộng đồng**: README, `docs/CAI-DAT.md`, `docs/QUY-TAC.md`, `docs/KIEN-TRUC.md`, CONTRIBUTING, SECURITY, CHANGELOG, mẫu issue, workflow CI.

### Bộ cài, tự cập nhật & song ngữ

- **Bộ cài một tệp `Gotchu-Setup-<version>.exe`** (WinForms, .NET Framework 4.8, nhúng sẵn `Gotchu.AddIn.dll`, icon Gọt Chữ): chọn ngôn ngữ Tiếng Việt / English, hiển thị trạng thái Word 64-bit và phiên bản đã cài, nút **Cài đặt / Cài đặt lại / Gỡ cài đặt / Đóng**; kiểm tra Word đang chạy và từ chối Office 32-bit; không cần quyền Administrator. Kèm tệp `.sha256` và script `scripts/build-setup.ps1`.
- **Tự kiểm tra cập nhật trong bộ cài:** khi mở (hoặc bấm **Kiểm tra cập nhật**), bộ cài đọc GitHub Releases API; nếu có bản mới thì thông báo, tải ngầm bộ cài mới vào cùng thư mục, xác minh SHA-256 (nếu bản phát hành có `.sha256`), rồi tự đóng, tự xóa bộ cài cũ và tự mở bộ cài mới. Có thể đổi nguồn cập nhật bằng biến môi trường `GOTCHU_UPDATE_FEED` để thử nghiệm.
- **Giao diện tiếng Anh cho add-in:** thêm `ribbon.en.xml`, `Localization.cs` (toàn bộ chuỗi hộp thoại/thông báo/trạng thái), chọn ngôn ngữ theo `HKCU\Software\BeSuaIT\Gotchu\Language` (do bộ cài ghi) hoặc theo ngôn ngữ Windows; `GOTCHU_LANG` để thử nghiệm.
- **Hộp thoại Kết quả & Tùy chọn:** dùng icon Gọt Chữ trên thanh tiêu đề và phần đầu hộp thoại; sửa footer hộp thoại Kết quả để dòng “Nhấn Ctrl+Z…” và ghi chú hoàn tác dài không còn bị khuất dưới; nới footer hộp thoại Tùy chọn để lời nhắc dài hiển thị đủ; rút gọn nhãn “Vùng chọn” tiếng Việt/Anh cho vừa khung.
- **Phiên bản tập trung** tại `src/SharedInfo.cs` (dùng chung cho add-in, bộ cài, script build/package/install).
- **Tài liệu:** viết lại `README.md` ngắn gọn theo hướng người dùng cuối, thêm `README.en.md`; cập nhật `docs/CAI-DAT.md`, `docs/KIEN-TRUC.md`, `docs/QUY-TAC.md`, `CONTRIBUTING.md`, `SECURITY.md`; cập nhật CI để build cả bộ cài và đóng gói.

### Thay đổi so với bản nháp

- Bản nháp đầu tiên dùng **Office Web Add-in + task pane + GitHub Pages**. Theo góp ý, dự án được chuyển sang **COM Add-in gốc với công cụ trực tiếp trên ribbon** (đúng mô hình **Word Options → Add-ins → COM Add-ins**), không còn task pane, manifest XML, Office.js hay GitHub Pages.

### Ghi công & giấy phép

- Phát hành theo **CC BY-NC 4.0** (phi thương mại, ghi công).
- Skill văn bản phỏng theo [`viet-style`](https://github.com/sefxvn16/viet-style) của Sefxvn16 (CC BY-NC 4.0); xem `NOTICE.md` để biết chi tiết thay đổi.
- Tác giả: **Bé Sữa (BeSuaIT)**.

### Giới hạn đã biết

- Chỉ hỗ trợ Windows + Word desktop 64-bit; chưa hỗ trợ Office 32-bit (x86), Word trên web, Word cho Mac.
- Không xử lý footnote, endnote, hộp văn bản, shape, comment, tracked changes, header/footer (trừ thêm số trang khi header/footer trống).
- Nhận diện tên riêng tiếng Anh, trạng thái nháy, nhận diện chuẩn và nhận diện khối thể thức là heuristic; nên xem trước với văn bản phức tạp.
- Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không dàn lại bảng biểu, không tự tạo trang bìa/phân cấp tiêu đề/danh mục tham khảo.
- Build add-in cần bộ PIAs Office trên máy Windows (có sẵn khi cài Microsoft Office); CI chỉ build add-in khi runner có PIAs, còn kiểm thử lõi luôn chạy.
