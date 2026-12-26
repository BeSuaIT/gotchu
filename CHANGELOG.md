# Changelog

Mọi thay đổi đáng chú ý của Gọt Chữ được ghi ở đây. Định dạng dựa trên [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/); dự án dùng phiên bản theo [Semantic Versioning](https://semver.org/lang/vi/).

## [1.0.0] — 2026-12-27

### Thêm mới

- **Word add-in Gọt Chữ** (Office Add-in tĩnh, không backend, không dependency runtime):
  - Chọn chuẩn **Tự động nhận diện**, **Quy định chung**, **Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP)** hoặc **Học thuật (APA 7)**.
  - Phạm vi toàn bộ tài liệu hoặc vùng chọn; tùy chọn sửa ký tự & dấu câu và/hoặc áp dụng thể thức; xem trước trước khi áp dụng.
  - Quy tắc ký tự & dấu câu: V01 gạch dài → `-`; V02 nháy thẳng → nháy cong; V03 `&` → “và” trong phần tiếng Việt (giữ trong R&D, AT&T, Johnson & Johnson…); V04 bỏ phẩy trước “và”; V05 nháy đơn cong cho trích lồng.
  - APA 7: giữ `&`, giữ phẩy trước “và”, đổi khoảng số/trang sang en dash `–` (bỏ qua số điện thoại), nháy cong.
  - Thể thức NĐ 30: A4, lề 2,0/2,0/3,0/1,6 cm, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm; định dạng các khối Quốc hiệu, Tiêu ngữ, địa danh ngày tháng, Số/Ký hiệu, V/v, tên loại, trích yếu “Về việc…”, Kính gửi, Nơi nhận, quyền hạn ký, Phụ lục; số trang giữa lề trên, ẩn trang đầu.
  - Thể thức APA 7: A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, canh trái, thụt đầu dòng 1,27 cm; giữ canh lề đoạn tiêu đề hiện có; thụt treo mục tài liệu tham khảo; số trang góc trên bên phải.
  - Sửa đúng đoạn ký tự đích bằng `Word.Range.search` + thay thế/xóa, giữ định dạng xung quanh; dừng trước khi ghi nếu không tìm thấy range.
  - Không ghi đè header/footer đang có nội dung; không tự thêm số trang cho tài liệu nhiều section; bỏ qua định dạng bố cục cho đoạn trong bảng.
  - Tự suy giảm tính năng khi thiếu `WordApi 1.5` hoặc `WordApiDesktop 1.3`, kèm ghi chú rõ trong kết quả.
  - Trang xem trước ngoài Word (chế độ demo) với 3 mẫu văn bản và sao chép kết quả.
  - Giao diện tiếng Việt, biểu tượng riêng, banner cảnh báo lưu bản sao trước khi Gọt.
- **Skill văn bản độc lập** trong `skill/` (chỉ Markdown, không script):
  - `SKILL.md`: phạm vi, chọn chuẩn, V01–V05, cách rà trước khi giao.
  - `references/nghi-dinh-30.md`: thể thức, mẫu, viết hoa, chữ viết tắt, bản sao.
  - `references/apa-7.md`: hướng dẫn APA 7 chi tiết cho định dạng, trích dẫn, danh mục tham khảo, số, bảng/hình và ghi chú cho tác giả Việt Nam.
- **Hạ tầng mã nguồn mở:**
  - 50+ kiểm thử Node (`node --test`) cho quy tắc, nhận diện, diff, thể thức.
  - Kiểm tra kiểu TypeScript cho lõi và Word adapter với `@types/office-js`.
  - Build tĩnh kiểm tra URL manifest và tham chiếu nội bộ.
  - Workflow CI và Deploy GitHub Pages; mẫu issue, hướng dẫn đóng góp, changelog, chính sách bảo mật.
  - Tài liệu: README, `docs/CAI-DAT.md`, `docs/QUY-TAC.md`, `docs/KIEN-TRUC.md`, `NOTICE.md`.
  - Script phát triển: máy chủ HTTP/HTTPS local, sinh manifest local cho sideload.

### Ghi công & giấy phép

- Phát hành theo **CC BY-NC 4.0** (phi thương mại, ghi công).
- Skill văn bản phỏng theo [`viet-style`](https://github.com/sefxvn16/viet-style) của Sefxvn16 (CC BY-NC 4.0); xem `NOTICE.md` để biết chi tiết thay đổi.
- Tác giả: **Bé Sữa (BeSuaIT)**.

### Giới hạn đã biết

- Không xử lý footnote, endnote, hộp văn bản, shape, comment, tracked changes, header/footer.
- Nhận diện tên riêng tiếng Anh, trạng thái nháy, nhận diện chuẩn và nhận diện khối thể thức là heuristic; luôn xem trước với văn bản phức tạp.
- Không tự vẽ đường kẻ trang trí, khung mật/khẩn, không dàn lại bảng biểu, không tự tạo trang bìa/phân cấp tiêu đề/danh mục tham khảo.
- `Ctrl+Z` không hoàn tác đáng tin cậy mọi thay đổi thể thức; cần lưu bản sao trước khi Gọt.
- Máy thiếu API Word sẽ bỏ qua phần trang/lề/số trang và ghi chú.
