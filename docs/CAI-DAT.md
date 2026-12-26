# Cài đặt & xử lý sự cố

Gọt Chữ là **COM Add-in gốc cho Microsoft Word** (không phải Office Web Add-in, không dùng task pane). Sau khi cài, add-in xuất hiện trong hộp thoại **File → Options → Add-ins → Manage: COM Add-ins → Go…** và đăng ký công cụ trực tiếp trên ribbon: một nhóm **Gọt Chữ** trên tab **Home** và một tab ribbon riêng **Gọt Chữ**.

## 1. Yêu cầu

| Thành phần | Yêu cầu |
| --- | --- |
| Hệ điều hành | Windows 10 hoặc Windows 11 (64-bit). |
| Microsoft Word | Word desktop **64-bit** (Microsoft 365, Word 2021/2019). Không hỗ trợ Word trên web, Word cho Mac hay Office 32-bit (x86) trong bản 1.0.0. |
| .NET Framework | 4.8 (có sẵn trên Windows 10/11; nếu thiếu, cài từ trang Microsoft). |
| Quyền cài đặt | Không cần quyền Administrator: mọi thứ ghi trong `HKCU` và `%LOCALAPPDATA%\Gotchu`. |
| Chỉ khi build từ mã nguồn | Microsoft Office đã cài (để có bộ PIAs: `office.dll`, `Microsoft.Office.Interop.Word.dll`, `Extensibility.dll`, `stdole.dll`). Không cần Visual Studio, Node.js hay Internet. |

## 2. Cài đặt

### 2.1. Từ gói phát hành

1. Tải `Gotchu-1.0.0-win-x64.zip` từ **GitHub Releases** (hoặc artifact của workflow **CI**).
2. Giải nén vào một thư mục bất kỳ, ví dụ `C:\Gotchu`. Trong thư mục có:

   ```text
   Gotchu.AddIn.dll
   install.ps1
   uninstall.ps1
   HUONG-DAN.txt
   LICENSE
   NOTICE.md
   ```

3. Mở PowerShell tại thư mục đó và chạy:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1
   ```

   Không cần `-ExecutionPolicy Bypass` nếu máy đã cho phép chạy script.

4. Đóng hẳn Word nếu đang mở, rồi mở lại Word.

### 2.2. Từ mã nguồn

```powershell
cd D:\VibeCoding\gotchu
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\test.ps1
powershell -ExecutionPolicy Bypass -File scripts\install.ps1
```

- `build.ps1` dùng `csc.exe` của .NET Framework 4.x, tìm PIAs Office trong GAC và biên dịch `src\Gotchu.Core`, `src\Gotchu.AddIn`, `src\Gotchu.Tests` thành `dist\Gotchu.AddIn.dll` và `dist\Gotchu.Tests.exe`.
- `install.ps1` sao chép DLL vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll` rồi ghi đăng ký COM + COM Add-in vào `HKCU`.
- Nếu muốn đóng gói zip: `powershell -ExecutionPolicy Bypass -File scripts\package.ps1` → `dist\Gotchu-1.0.0-win-x64.zip`.

### 2.3. Installer ghi những gì?

Tất cả trong `HKEY_CURRENT_USER` (không đụng `HKLM`, không cần Admin):

```text
HKCU\Software\Classes\CLSID\{0F317010-C158-4190-AF30-F3203BD84317}\InprocServer32
    (Default)        = mscoree.dll
    ThreadingModel   = Both
    Class            = Gotchu.AddIn.GotchuAddIn
    Assembly         = Gotchu.AddIn, Version=1.0.0.0, Culture=neutral, PublicKeyToken=null
    RuntimeVersion   = v4.0.30319
    CodeBase         = file:///C:/Users/<bạn>/AppData/Local/Gotchu/Gotchu.AddIn.dll

HKCU\Software\Classes\Gotchu.WordAddIn
    (Default)        = {0F317010-C158-4190-AF30-F3203BD84317}
HKCU\Software\Classes\Gotchu.WordAddIn\CLSID
    (Default)        = {0F317010-C158-4190-AF30-F3203BD84317}

HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn
    FriendlyName     = Gọt Chữ
    Description      = Chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt…
    LoadBehavior     = 3   (nạp khi khởi động Word)
    CommandLineSafe  = 0
```

Tệp trên đĩa:

```text
%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll      # bản add-in đang dùng
%LOCALAPPDATA%\Gotchu\addin.log             # log chẩn đoán (chỉ sự kiện, không có nội dung tài liệu)
```

### 2.4. Kiểm tra sau khi cài

1. Mở Word. Trên tab **Home** phải có nhóm **Gọt Chữ** gồm 3 nút: **Gọt nhanh**, **Chỉ vùng chọn**, **Tùy chọn…**.
2. Cạnh tab Home (sau tab Home) có thêm tab ribbon **Gọt Chữ** với 3 nhóm: **Gọt nhanh**, **Gọt theo chuẩn**, **Thông tin**.
3. Vào **File → Options → Add-ins**. Ở mục **Active Application Add-ins** phải thấy **Gọt Chữ** (Location: `…\AppData\Local\Gotchu\Gotchu.AddIn.dll`, Type: **COM Add-in**). Chọn **Manage: COM Add-ins → Go…** sẽ thấy **Gọt Chữ** đã được tích.
4. Thử nhanh: dán vào Word đoạn

   ```text
   Sở Kế hoạch & Đầu tư nói: "Chúng tôi chọn A, B, và C – không phải D".
   ```

   rồi bấm **Gọt Chữ → Quy định chung**. Kết quả phải là:

   ```text
   Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.
   ```

   Hộp thoại **Gọt Chữ — Kết quả** hiện ra với thống kê thay đổi. Nhấn `Ctrl+Z` một lần để hoàn tác.

### 2.5. Gỡ cài đặt

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

Script xóa 3 khóa registry ở trên và (mặc định) xóa `%LOCALAPPDATA%\Gotchu`. Dùng `-KeepFiles` nếu muốn giữ thư mục này. Đóng hẳn Word rồi mở lại để thay đổi có hiệu lực.

## 3. Cập nhật / nâng cấp

- **Từ mã nguồn:** đóng hẳn Word → `build.ps1` → `install.ps1` → mở lại Word. (Nếu Word còn chạy, tệp DLL trong `%LOCALAPPDATA%\Gotchu` bị khóa nên bước sao chép sẽ lỗi; hãy đóng Word trước.)
- **Từ bản phát hành:** chạy `uninstall.ps1` (hoặc chỉ cần đóng Word rồi chạy `install.ps1` bản mới), sau đó mở lại Word.
- Nếu đổi phiên bản trong `AssemblyInfo.cs` / `manifest` tương ứng, cập nhật `Assembly` trong `install.ps1` (hiện là `Version=1.0.0.0`) cho khớp.

## 4. Xử lý sự cố

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
| --- | --- | --- |
| Không thấy nhóm **Gọt Chữ** trên ribbon | Add-in chưa được bật, bị Word tắt do lỗi trước đó, hoặc Word đang ở Safe Mode | Vào **File → Options → Add-ins → Manage: COM Add-ins → Go…**, tích **Gọt Chữ** rồi OK. Khởi động lại Word. Kiểm tra `LoadBehavior` trong `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` phải là `3`. |
| Word hiện “Word is running into problems with the 'gotchu.wordaddin' add-in…” | Word ghi nhận add-in từng gây lỗi (thường do bản build lỗi thời điểm thử nghiệm hoặc DLL bị khóa/ghi đè dở) | Chọn **No** để không tắt add-in; đóng Word, chạy lại `install.ps1`, mở lại Word. Nếu vẫn lỗi: **File → Options → Add-ins → Manage: Disabled Items → Go…**, bật lại **Gọt Chữ** (hoặc chạy `uninstall.ps1` rồi `install.ps1`). |
| Add-in nằm trong **Inactive Application Add-ins** | `LoadBehavior` khác 3 hoặc bị tắt | Mở **Manage: COM Add-ins → Go…**, tích **Gọt Chữ**, OK, khởi động lại Word. |
| Ribbon có tab **Gọt Chữ** nhưng Home không thấy nhóm | Cửa sổ Word hẹp, ribbon bị thu gọn | Bấm tab **Gọt Chữ**; hoặc bấm mũi tên/mở rộng ribbon; kéo rộng cửa sổ Word. |
| Báo “Máy đang dùng Microsoft Office 32-bit (x86)…” khi cài | Bản 1.0.0 chỉ hỗ trợ Office 64-bit | Cài Office 64-bit hoặc mở issue để yêu cầu bản 32-bit. |
| Build báo không tìm thấy PIA (`office.dll`, `Microsoft.Office.Interop.Word.dll`, `extensibility.dll`, `stdole.dll`) | Máy chưa cài Office hoặc thiếu PIAs .NET | Cài/repair Microsoft Office trên máy build, hoặc dùng gói zip phát hành (không cần build). |
| Không đổi được khổ giấy/lề hoặc không thấy số trang | Header/footer đang có nội dung; tài liệu nhiều section; hoặc đang ở chế độ chỉ vùng chọn | Đọc mục **GHI CHÚ** trong hộp thoại kết quả. Gọt Chữ cố ý giữ nguyên header/footer có sẵn và không tự thêm số trang khi tài liệu nhiều section. |
| Báo lỗi “Không xác định được đúng vị trí ký tự cần sửa…” | Đoạn chứa field/content control/theo dõi thay đổi làm lệch vị trí ký tự | Gọt Chữ dừng trước khi ghi để tránh sửa nhầm. Chuyển field/content control liên quan thành văn bản thường hoặc sửa tay, rồi chạy lại. |
| Câu có `&` tiếng Anh bị đổi thành “và” (hoặc ngược lại) | Quy tắc nhận diện tên riêng tiếng Anh là heuristic | Dùng **Tùy chọn & Xem trước** để kiểm tra; sửa tay trường hợp đặc biệt; báo lỗi kèm câu ví dụ đã ẩn thông tin nhạy cảm. |
| Dấu nháy bị đóng/mở sai trong đoạn trích lồng phức tạp | Trạng thái nháy là heuristic theo ngữ cảnh | Xem trước đoạn đó; tách câu hoặc sửa tay; báo lỗi. |
| Bấm **Gọt nhanh** nhưng báo “Chưa có vùng chọn nào…” | Nút **Chỉ vùng chọn** đang bật (pressed) | Bôi đen đoạn cần xử lý, hoặc bấm lại **Chỉ vùng chọn** để tắt (chuyển sang toàn bộ tài liệu). |
| Nút không phản hồi / có lỗi lạ | Xem log chẩn đoán | Mở `%LOCALAPPDATA%\Gotchu\addin.log` (chỉ ghi thời điểm nạp, lỗi; không có nội dung tài liệu) và gửi kèm khi báo lỗi. |
| Sau khi cập nhật mã nguồn, hành vi vẫn như cũ | DLL cũ còn trong `%LOCALAPPDATA%\Gotchu` do Word đang chạy lúc cài | Đóng hẳn Word (kiểm tra Task Manager không còn `WINWORD.EXE`), chạy lại `install.ps1`, mở lại Word. |

## 5. Quyền riêng tư & bảo mật

- Add-in chạy hoàn toàn trong tiến trình Word trên máy bạn; **không có backend, không telemetry, không gửi nội dung tài liệu ra ngoài**.
- Không có kết nối mạng tự động. Chỉ khi bạn bấm các nút **Quy tắc & giới hạn / Hướng dẫn cài đặt / Báo lỗi**, add-in mới mở URL tương ứng trên GitHub bằng trình duyệt mặc định.
- Log `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi thời điểm nạp/ngắt add-in và thông báo lỗi kỹ thuật; **không ghi văn bản tài liệu**.
- Add-in không đọc/ghi tệp ngoài thư mục `%LOCALAPPDATA%\Gotchu` và registry `HKCU` của chính nó.
- Khi báo lỗi trên GitHub Issues, hãy xóa thông tin cá nhân, bí mật công vụ và nội dung nhạy cảm khỏi văn bản mẫu.

## 6. Ghi chú cho nhà phát triển

- Kiến trúc và luồng dữ liệu: [KIEN-TRUC.md](KIEN-TRUC.md).
- Quy tắc và giới hạn: [QUY-TAC.md](QUY-TAC.md).
- Quy trình build/test/package: xem `scripts/build.ps1`, `scripts/test.ps1`, `scripts/package.ps1`. Khi thêm tệp `.cs` mới trong `src\Gotchu.Core` hoặc `src\Gotchu.AddIn`, không cần sửa danh sách biên dịch (script tự gom `*.cs`); nếu thêm tài nguyên nhúng (ảnh, XML), cập nhật danh sách `/resource:` trong `build.ps1` và hằng tiền tố trong `RibbonResources.cs`.
- Khi sửa `ribbon.xml`, giữ đúng tên callback trong `AddIn.cs`:
  - button: `OnAction(IRibbonControl control)`
  - toggleButton: `OnToggle(IRibbonControl control, bool pressed)` + `GetPressed(IRibbonControl control)`
  - ảnh: `GetImage(IRibbonControl control)` trả `stdole.IPictureDisp`
  - `onLoad`: `OnRibbonLoaded(IRibbonUI ribbon)`
- Khi thử nghiệm, dùng tài liệu nháp và lưu bản sao trước. `Ctrl+Z` sau mỗi lần Gọt phải trả lại nguyên trạng toàn bộ (một bước “Gọt Chữ”).
