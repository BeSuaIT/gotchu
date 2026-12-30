# Changelog

Mọi thay đổi chính của Gọt Chữ (tóm tắt, gạch đầu dòng). Định dạng dựa trên [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/), phiên bản theo [Semantic Versioning](https://semver.org/lang/vi/).

## [3.4.0] — 2026-12-30

### Thêm mới
- **Tùy chọn giãn chữ…** (nhóm **Giãn chữ**): đặt riêng bước co chữ và bước giãn chữ cho mỗi lần bấm nút ◀ / ▶ — mặc định 0,1 pt, chỉnh được từ 0,05 đến 2,0 pt (ví dụ 0,2 hoặc 0,3); lưu registry `CharSpacingStepCondense` / `CharSpacingStepExpand`, chặn giá trị sai; **Co vừa đoạn** vẫn tự dò 0,1 pt.

### Thay đổi
- **Hộp thoại Chèn mã QR** làm lại theo giao diện Fluent đồng bộ với Đọc số tiền/Thông tin Add-in/Kiểm tra cập nhật (tiêu đề xanh + logo + phụ đề, nền kem, footer nút Chèn mã QR/Hủy, ô nhập tự chọn nội dung).
- Cập nhật ảnh giao diện (Việt + Anh), Hướng dẫn sử dụng, Quy tắc & giới hạn, README, CAI-DAT, KIEN-TRUC và 4 PDF offline.

### Kiểm thử
- Lõi 62/62; automation Word `test-feature14.ps1` **13/13** (hộp thoại QR kiểu Fluent + điền sẵn + tạo ảnh 3,5 cm; Tùy chọn giãn chữ mặc định 0,1; chặn giá trị sai; lưu 0,2/0,3; áp dụng ◀ ▶ ⬤; mở lại giữ giá trị); `test-feature13.ps1` **33/33**; bộ cài `test-setup34.ps1` **57/57**.

## [3.3.0] — 2026-12-30

### Thêm mới
- **Ribbon chia nhóm theo việc:** tab Gọt Chữ gọn còn 4 nhóm **Gọt văn bản**, **Kiểm tra**, **Bố cục và trang**, **Tiện ích** (cùng menu **Thông tin**); tích **Hiện đủ công cụ** để hiện thêm **Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị**, **Chèn mã QR**.
- **Kiểm tra thể thức:** rà soát khổ giấy/lề NĐ 30, Quốc hiệu/Tiêu ngữ, phông, cỡ chữ, giãn dòng, thụt đầu dòng và thêm chú thích kèm cách sửa (không tự sửa); **Xóa chú thích kiểm tra**.
- **Bố cục và trang:** **Định dạng trang giấy**; **Chuẩn hóa bố cục** (Quốc hiệu – Tiêu ngữ – Cơ quan ban hành, Nơi nhận – Người ký thành bảng 2 cột; sửa xuống dòng và khoảng trắng); **Chèn đường kẻ**; **Chèn số trang**; **Chèn trang ngang/dọc**; **Xóa trang thừa**.
- **Chữ và dấu:** **Cỡ chữ 13/14/15**; **Bỏ dấu** kiểu oà, uý / òa, úy; **i/y** kiểu i / y; **Dấu phẩy thập phân**; **Chuyển Unicode** (.VnTime/VNI → Times New Roman).
- **Giãn chữ & hiển thị:** co/giãn/normal khoảng cách ký tự; **Co vừa đoạn**; bật/tắt **Ranh giới văn bản**, **Dấu góc**, **Ký hiệu soạn thảo**.
- **Bảng và ảnh & tiện ích:** tách thao tác Trình bày thành nút riêng; thêm **Xóa ký tự thừa (Excel)** và **Chèn mã QR** (ảnh 3,5 cm).

### Thay đổi
- Bỏ mục **Ngôn ngữ giao diện** khỏi **Tùy chọn** (đổi tại **Thông tin → Tiếng Việt / English**); ô thông tin bên trái cao hơn.
- Cập nhật tài liệu song ngữ (Hướng dẫn, Quy tắc), README, ảnh giao diện (thêm ảnh chế độ đủ công cụ và menu Thông tin) và 4 PDF offline.
- Dùng thư viện mã nguồn mở `qrcodegen` (Project Nayuki, MIT) cho mã QR.

### Sửa lỗi
- Menu **Thông tin → Quy tắc & giới hạn** hiển thị đúng dấu `&`, không bị gạch chân.

### Kiểm thử
- Lõi 62/62; automation Word `test-feature13.ps1` **33/33** (ribbon/Info/Options, định dạng trang giấy, kiểm tra thể thức, chuẩn hóa bố cục, đường kẻ, số trang, trang ngang, cỡ chữ, bỏ dấu, i/y, dấu phẩy thập phân, Unicode, giãn chữ, co vừa đoạn, Excel, tô vàng, QR, hiển thị, Hiện đủ công cụ); bộ cài `test-setup33.ps1` **57/57**.

## [3.2.0] — 2026-12-30

### Thêm mới
- **Menu Thông tin duy nhất:** gom Quy tắc & giới hạn, Hướng dẫn sử dụng, đổi ngôn ngữ Tiếng Việt/English, Kiểm tra cập nhật…, Báo lỗi / đề xuất… và **Thông tin Add-in** (mục mới: phiên bản, Word/Windows, đường dẫn, giấy phép, sao chép thông tin, trang dự án) vào một menu **Thông tin** trên ribbon.
- **Tài liệu offline song ngữ:** thêm bản tiếng Anh cho Quy tắc & giới hạn và Hướng dẫn sử dụng (PDF nhúng, ảnh minh họa dùng giao diện tiếng Anh); tài liệu mở theo ngôn ngữ giao diện đang đặt trong add-in.
- **Cập nhật ở bộ cài:** kiểm tra cả phiên bản bộ cài và Add-in đang cài; có bộ cài mới thì khóa Cài đặt/Gỡ cài đặt, hiện **Có gì mới** và bắt bấm **Cập nhật bộ cài** trước (tải về cùng thư mục, xóa bản cũ, mở bản mới); sau đó mới kiểm tra và gợi ý **Cập nhật Add-in**.

### Thay đổi
- **Cập nhật trong Word:** tự động (1 lần/24 giờ) tải và ghi đè DLL mới vào Word, hiện changelog và nhắc lưu tài liệu, đóng hẳn Word rồi mở lại; lần mở kế tiếp báo cập nhật thành công. Kiểm tra thủ công hiện phiên bản mới + **Có gì mới**, bấm **Cập nhật ngay** để cài như tự động.
- **Changelog ngắn gọn:** mọi thông báo cập nhật đều tóm tắt ghi chú phát hành thành các gạch đầu dòng chính; CHANGELOG trên GitHub viết lại theo cùng kiểu.

### Sửa lỗi
- About hiển thị đúng đường dẫn DLL của add-in (trước đây là đường dẫn WINWORD.EXE).
- Hiển thị đúng “phiên bản mới nhất” khi bản đang chạy cao hơn bản phát hành trên GitHub (bản dev).

### Kiểm thử
- Lõi 62/62; automation Word `test-feature12.ps1` 44/44 (VI + EN: menu Thông tin, About, tài liệu song ngữ, cập nhật thủ công/tự động, thông báo thành công); `test-feature11.ps1` 61/61, `test-feature11-en.ps1` 19/19; bộ cài `test-setup32.ps1` 57/57.

## [3.1.0] — 2026-12-30

### Thêm mới
- **Nhóm Tiện ích:** **Đọc số tiền** (tùy chọn tư/lẻ/ngàn, chèn ngay sau số đang chọn) và menu **Trình bày** (căn giữa bảng/ảnh, lặp dòng tiêu đề bảng, căn giữa ô, căn trên ô, giữ cùng đoạn sau, tô vàng chỗ trống `...`).
- **Ribbon dùng biểu tượng gốc của Word** (`imageMso`) cho cả 16 nút.
- **Bộ cài có nút Mở Word** sau khi cài xong.
- Ghi công tác giả ý tưởng nhóm Tiện ích (chỉ ở chân bộ cài và tài liệu).

### Thay đổi
- Giao diện Fluent mới cho toàn bộ hộp thoại và bộ cài (tiêu đề Segoe UI, vạch nhấn xanh, nền trung tính).
- README viết lại ngắn gọn cho người dùng văn phòng; Hướng dẫn sử dụng offline thêm ảnh minh họa từng nội dung.

### Sửa lỗi
- Icon nút Tùy chọn & Xem trước hiển thị đúng; ô nhập tab Thể thức riêng hiện rõ viền; bỏ dòng ghi công khỏi ribbon/menu/hộp thoại.

## [3.0.0] — 2026-12-29

### Thêm mới
- **Một tab ribbon Gọt Chữ duy nhất** (bỏ nhóm nút trên tab Home).
- **Đổi ngôn ngữ Việt/Anh trong Tùy chọn** (áp dụng sau khi mở lại Word).
- **Ghi nhớ chuẩn theo từng tài liệu** (`GotchuStandard`).
- **Xuất/Nhập thiết lập & preset** ra tệp `.gotchu`.
- **Chèn thêm số trang (giữ nội dung cũ)** khi đầu/chân trang đã có nội dung.
- **Tài liệu offline PDF nhúng**, **Kiểm tra cập nhật**, **Báo lỗi / đề xuất lên GitHub**, **cài đặt im lặng `/silent`**.

## [2.9.0] — 2026-12-29

### Thêm mới
- **Trợ lý APA 7:** tạo trang bìa từ biểu mẫu, gợi ý và gán Heading 1–5, kiểm tra danh mục tham khảo (chỉ báo cáo).

## [2.8.0] — 2026-12-29

### Thêm mới
- **Thể thức riêng:** tự định nghĩa khổ giấy, lề, phông, giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn, vị trí số trang; lưu thành nhiều preset.

## [2.7.0] — 2026-12-29

### Thêm mới
- **Gọt hàng loạt:** xử lý nhiều tệp `.docx` hoặc cả thư mục, lưu bản sao `-gotchu` hoặc ghi đè có xác nhận, báo cáo từng tệp.

## [2.6.0] — 2026-12-29

### Thêm mới
- **Vùng mở rộng:** sửa ký tự/dấu câu trong footnote, endnote, hộp chữ/hình khối; tùy chọn sửa chữ trong đầu/chân trang có sẵn.

## [2.5.0] — 2026-12-29

### Thêm mới
- **Quy tắc tùy chọn V06–V10** (mặc định tắt): khoảng trắng thừa, `...` → `…`, thống nhất gạch đầu dòng, vị trí dấu thanh cũ/mới, ngày tháng NĐ 30.

## [2.4.0] — 2026-12-28

### Thêm mới
- **Xem trước tô màu**, tab **Chi tiết thay đổi** (Trước → Sau theo đoạn và quy tắc), **Sao chép báo cáo**.

## [2.3.0] — 2026-12-28

### Thêm mới
- **Thiết lập mặc định & preset:** lưu mặc định, tạo/nạp/xóa preset, menu Áp dụng preset trên ribbon.

## [2.2.0] — 2026-12-28

### Thêm mới
- **Từ điển bảo vệ** (từ/cụm luôn giữ nguyên) và **vùng bỏ qua** (đoạn tô nền vàng hoặc bookmark `gotchu_skip`).

## [2.1.0] — 2026-12-28

### Thêm mới
- **Theo dõi thay đổi (Track Changes):** ghi thay đổi thành revision của Word để Accept/Reject, khôi phục trạng thái Track Changes sau khi Gọt.

## [2.0.0] — 2026-12-27

### Thay đổi lớn
- **Viết lại hoàn toàn bằng C++ / Win32 COM** — không cần .NET Framework hay VC++ Runtime; chạy trên Word 2007–365 (32/64-bit) và Windows 7+.
- **Bộ cài native một tệp** kèm **tự cập nhật** (có TLS nội bộ dự phòng cho Windows 7/8 cũ) và **giao diện Win32 native**.
- Bỏ mã nguồn C#/.NET cũ; giữ tiếng Việt/Anh, gói zip, script cài dự phòng.

## [1.0.0] — 2026-12-27

### Thêm mới
- **COM Add-in đầu tiên** chuẩn hóa ký tự, dấu câu và thể thức tiếng Việt (Quy định chung, NĐ 30, APA 7), bộ cài không cần Admin, build & đóng gói, kiểm thử, skill văn bản độc lập và tài liệu.
- Phát hành theo **CC BY-NC 4.0**; phỏng theo `viet-style` của Sefxvn16; tác giả **Bé Sữa (BeSuaIT)**.
