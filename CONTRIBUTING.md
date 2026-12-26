# Đóng góp cho Gọt Chữ

Cảm ơn bạn quan tâm! Mọi đóng góp — báo lỗi, đề xuất quy tắc, sửa chính tả, cải thiện giao diện ribbon/hộp thoại, thêm kiểm thử — đều được hoan nghênh.

## Trước khi bắt đầu

- Đọc [`docs/QUY-TAC.md`](docs/QUY-TAC.md) để nắm Gọt Chữ **tự động** làm gì và **cố ý không** làm gì.
- Kiểm tra [Issues](https://github.com/BeSuaIT/gotchu/issues) xem vấn đề đã được báo chưa.
- Không đăng thông tin cá nhân, bí mật công vụ hoặc văn bản nhạy cảm trong issue/PR. Dùng ví dụ giả lập.

## Báo lỗi

Dùng mẫu **Bug report** khi tạo issue. Ghi rõ:

- Hệ điều hành và phiên bản Word (ví dụ Word desktop Microsoft 365 64-bit trên Windows 11); add-in đã cài đúng chưa (kiểm tra **File → Options → Add-ins → Manage: COM Add-ins → Go…**).
- Chuẩn đang chọn (Tự động / Quy định chung / Hành chính NĐ 30 / APA 7), phạm vi (toàn bộ / vùng chọn — nút **Chỉ vùng chọn** đang bật hay tắt), các tùy chọn bật/tắt.
- Văn bản đầu vào **đã ẩn thông tin nhạy cảm** (đoạn ngắn), kết quả mong đợi và kết quả thực tế; thông báo lỗi/toast (nếu có).
- Nếu có thể, đính kèm các dòng cuối của `%LOCALAPPDATA%\Gotchu\addin.log` (log chỉ có sự kiện nạp và lỗi kỹ thuật, không có nội dung tài liệu).

## Đề xuất quy tắc hoặc tính năng

Dùng mẫu **Feature request**. Với quy tắc mới hoặc sửa quy tắc, ghi rõ:

- Quy tắc thuộc chuẩn nào (Quy định chung Vxx, Nghị định 30 Hxx, APA 7).
- Nguồn: điều/khoản/phụ lục của Nghị định 30/2020/NĐ-CP, hướng dẫn chính thức của APA Style, hoặc quy định của trường/tạp chí (kèm liên kết).
- Ví dụ **trước → sau** (ít nhất 2–3 câu, gồm cả trường hợp tiếng Anh/trích dẫn nếu liên quan).
- Quy tắc có nên tự động hóa trong add-in không, hay chỉ nên hướng dẫn trong skill văn bản? Nguyên tắc: chỉ tự động hóa khi xác định được chắc chắn từ ký tự/dấu câu; việc cần ngữ cảnh (viết hoa tên riêng, bố cục bảng, nội dung trích dẫn) để cho skill/người dùng.

## Quy trình phát triển

Môi trường: Windows có .NET Framework 4.x và Microsoft Office (để build add-in); không cần Visual Studio, Node.js hay Internet. Chỉ chạy kiểm thử lõi thì không cần Office.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1              # DLL + test exe (cần PIAs Office)
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -CoreOnly    # chỉ test exe (không cần Office)
powershell -ExecutionPolicy Bypass -File scripts\test.ps1               # 40 kiểm thử lõi
powershell -ExecutionPolicy Bypass -File scripts\install.ps1            # cài thử vào Word (HKCU)
powershell -ExecutionPolicy Bypass -File scripts\package.ps1            # đóng gói zip
```

- **Không thêm dependency runtime** nếu có thể viết bằng C#/.NET Framework thuần; dự án ưu tiên nhẹ, dễ kiểm toán, không tải mã từ xa.
- **Khi sửa quy tắc ký tự/dấu câu:** cập nhật đồng thời:
  1. `src/Gotchu.Core/Normalizer.cs`
  2. `src/Gotchu.Tests/Program.cs` (thêm ca đúng, ca biên, ca idempotent)
  3. Bảng quy tắc trong `skill/SKILL.md`, `docs/QUY-TAC.md` và (nếu là APA) `skill/references/apa-7.md`.
- **Khi sửa thể thức:** cập nhật `src/Gotchu.Core/FormatPlanner.cs`, `src/Gotchu.Tests/Program.cs`, `docs/QUY-TAC.md`, và tài liệu tương ứng trong `skill/references/`.
- **Khi sửa `WordAdapter.cs` hoặc ribbon:** giữ nguyên nguyên tắc an toàn:
  - đọc và kiểm tra toạ độ `Range` trước khi ghi (fail-closed);
  - mọi thay đổi nằm trong một `UndoRecord` “Gọt Chữ”;
  - không đụng header/footer có nội dung; không tự thêm số trang nếu nhiều section;
  - trạng thái dùng chung giữa các callback ribbon phải là `static` (Word có thể tạo nhiều instance COM);
  - toggleButton dùng callback `OnToggle(IRibbonControl, bool pressed)` + `GetPressed(IRibbonControl)`.
- **Khi sửa giao diện WinForms:** kiểm tra ở 100% và 125% DPI nếu có thể; giữ chữ tiếng Việt rõ ràng, không dùng `&` trong text nếu không muốn thành phím tắt (`UseMnemonic = false`).
- **Tệp `.ps1` chứa tiếng Việt phải lưu UTF-8 có BOM** để Windows PowerShell 5.1 đọc đúng; tệp C# lưu UTF-8 (không cần BOM) và giữ cú pháp tương thích csc .NET Framework (C# 5).
- **Không** commit `dist/`, tệp cá nhân hoặc dữ liệu người dùng thật.
- **Commit message:** mô tả ngắn gọn ở thể mệnh lệnh hoặc Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`…), không bắt buộc.

## Thử nghiệm trong Word

1. Đóng hẳn Word trước khi chạy `install.ps1` (DLL trong `%LOCALAPPDATA%\Gotchu` bị khóa nếu Word đang mở).
2. Mở lại Word; kiểm tra tab **Home → nhóm Gọt Chữ** và tab **Gọt Chữ**.
3. Dùng tài liệu nháp; thử ít nhất: Gọt nhanh trên văn bản hành chính, APA 7 trên bài mẫu, Quy định chung trên văn bản có bảng, bật/tắt **Chỉ vùng chọn**, Tùy chọn & Xem trước, và `Ctrl+Z` sau mỗi lần Gọt (phải trả lại nguyên trạng trong một lần).
4. Ghi lại kết quả kiểm chứng vào `docs/KIEN-TRUC.md` mục 6 nếu bạn thêm hành vi mới.

## Giấy phép đóng góp

Khi gửi pull request, bạn đồng ý đóng góp của mình được phát hành theo **CC BY-NC 4.0** như toàn bộ dự án. Nếu đóng góp chứa nội dung phỏng theo nguồn khác, hãy ghi rõ nguồn và giấy phép tương thích.

## Ghi công

Người đóng góp sẽ được ghi nhận trong lịch sử commit/PR và (nếu đóng góp đáng kể) trong `NOTICE.md` hoặc phần ghi công của bản phát hành.
