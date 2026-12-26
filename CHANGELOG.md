# Changelog

Mọi thay đổi đáng chú ý của Gọt Chữ được ghi ở đây. Định dạng dựa trên [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/); dự án dùng phiên bản theo [Semantic Versioning](https://semver.org/lang/vi/).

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
