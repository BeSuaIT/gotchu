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

### 2.1. Bộ cài `Gotchu-Setup-<version>.exe` (khuyên dùng)

1. Tải `Gotchu-Setup-1.0.0.exe` (và tệp `Gotchu-Setup-1.0.0.exe.sha256` nếu muốn kiểm tra) từ **GitHub Releases**.
2. Chạy `Gotchu-Setup-1.0.0.exe`. Đây là ứng dụng WinForms một tệp, đã nhúng sẵn add-in; không cần cài thêm gì.
   - Bộ cài **chưa được ký số code-signing**, nên Windows SmartScreen có thể hiện cảnh báo. Chọn **More info → Run anyway** nếu bạn tải tệp từ trang Releases chính thức.
   - Có thể đối chiếu mã SHA-256 với nội dung tệp `.sha256` trước khi chạy.
3. Ở góc trên bên phải bộ cài, chọn ngôn ngữ giao diện **Tiếng Việt** hoặc **English**. Lựa chọn này áp dụng cho cả bộ cài lẫn giao diện Gọt Chữ trong Word (lưu trong registry, xem mục 2.4).
4. Bấm **Cài đặt** (hoặc **Cài đặt lại** nếu máy đã có bản cũ). Bộ cài sẽ:
   - từ chối nếu **Microsoft Word đang mở** (hãy đóng hẳn Word rồi thử lại);
   - từ chối nếu máy dùng **Office 32-bit (x86)**;
   - sao chép add-in vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll` và ghi đăng ký COM + COM Add-in vào `HKCU`.
5. Bấm **Đóng**, rồi mở Microsoft Word.

Khi mở, bộ cài tự kiểm tra bản phát hành mới nhất trên GitHub (xem mục 3.1). Muốn gỡ cài đặt, mở lại bộ cài và bấm **Gỡ cài đặt** (đóng Word trước nếu đang mở).

### 2.2. Cài bằng script (dự phòng)

Nếu không chạy được bộ cài, dùng gói zip `Gotchu-1.0.0-win-x64.zip` (cũng có trong Releases):

1. Giải nén vào một thư mục bất kỳ, ví dụ `C:\Gotchu`. Trong thư mục có:

   ```text
   Gotchu-Setup-1.0.0.exe
   Gotchu-Setup-1.0.0.exe.sha256
   Gotchu.AddIn.dll
   install.ps1
   uninstall.ps1
   HUONG-DAN.txt
   LICENSE
   NOTICE.md
   ```

2. Mở PowerShell tại thư mục đó và chạy:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1
   ```

   Có thể chọn sẵn ngôn ngữ giao diện add-in:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1 -Language en   # hoặc vi
   ```

   Không cần `-ExecutionPolicy Bypass` nếu máy đã cho phép chạy script. Script không cài bộ cài tự cập nhật; muốn nhận cập nhật tự động, hãy dùng `Gotchu-Setup-<version>.exe`.

3. Đóng hẳn Word nếu đang mở, rồi mở lại Word.
4. Gỡ bằng script: `powershell -ExecutionPolicy Bypass -File .\uninstall.ps1` (thêm `-KeepFiles` nếu muốn giữ `%LOCALAPPDATA%\Gotchu`).

### 2.3. Từ mã nguồn

```powershell
cd D:\VibeCoding\gotchu
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\test.ps1
powershell -ExecutionPolicy Bypass -File scripts\install.ps1
```

- `build.ps1` dùng `csc.exe` của .NET Framework 4.x, tìm PIAs Office trong GAC và biên dịch `src\Gotchu.Core`, `src\Gotchu.AddIn`, `src\Gotchu.Tests` thành `dist\Gotchu.AddIn.dll` và `dist\Gotchu.Tests.exe`.
- `install.ps1` sao chép DLL vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll` rồi ghi đăng ký COM + COM Add-in vào `HKCU`.
- Muốn tạo bộ cài: `powershell -ExecutionPolicy Bypass -File scripts\build-setup.ps1` → `dist\Gotchu-Setup-<version>.exe` + `.sha256`.
- Muốn đóng gói đầy đủ: `powershell -ExecutionPolicy Bypass -File scripts\package.ps1` → `dist\Gotchu-Setup-<version>.exe`, `.sha256` và `dist\Gotchu-<version>-win-x64.zip`.
- Phiên bản được khai báo tập trung tại `src\SharedInfo.cs` (dùng chung cho add-in và bộ cài).

### 2.4. Bộ cài ghi những gì?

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

HKCU\Software\BeSuaIT\Gotchu
    Language         = vi | en          (ngôn ngữ giao diện add-in; thiếu khóa thì theo ngôn ngữ Windows)
    InstalledVersion = 1.0.0
```

Tệp trên đĩa:

```text
%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll      # bản add-in đang dùng
%LOCALAPPDATA%\Gotchu\addin.log             # log chẩn đoán (chỉ sự kiện, không có nội dung tài liệu)
```

Khi tự cập nhật, bộ cài mới được tải về **cùng thư mục** với bộ cài đang chạy (ví dụ `Gotchu-Setup-1.1.0.exe`, nếu không ghi được thì dùng `%TEMP%\Gotchu\Updates`); sau đó bộ cài cũ tự xóa và mở bộ cài mới. Muốn đổi ngôn ngữ sau khi cài: mở lại bộ cài, chọn ngôn ngữ khác rồi bấm **Cài đặt lại** (hoặc sửa giá trị `Language` trong registry rồi khởi động lại Word).

### 2.5. Kiểm tra sau khi cài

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

### 2.6. Gỡ cài đặt

- **Bộ cài:** mở `Gotchu-Setup-<version>.exe`, bấm **Gỡ cài đặt**, xác nhận. Bộ cài không tự xóa chính nó; bạn có thể xóa tệp `.exe` sau đó.
- **Script:** `powershell -ExecutionPolicy Bypass -File .\uninstall.ps1` (xóa 3 khóa registry COM/Add-in, khóa `HKCU\Software\BeSuaIT\Gotchu` và thư mục `%LOCALAPPDATA%\Gotchu`).

Đóng hẳn Word rồi mở lại để thay đổi có hiệu lực.

## 3. Cập nhật / nâng cấp

### 3.1. Tự cập nhật qua bộ cài

- Mỗi khi mở, bộ cài gọi GitHub API `https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` và so sánh phiên bản với bộ cài hiện tại.
- Nếu có bản mới hơn **và** bản phát hành có tệp `Gotchu-Setup-<version>.exe`:
  1. bộ cài thông báo phiên bản mới;
  2. tải ngầm tệp cài mới **vào cùng thư mục với bộ cài hiện tại** (nếu không ghi được thì dùng `%TEMP%\Gotchu\Updates`);
  3. nếu bản phát hành có kèm `<tên-tệp>.sha256`, bộ cài đối chiếu SHA-256 và hủy cập nhật nếu không khớp;
  4. bộ cài khởi động một tiến trình PowerShell ẩn: chờ bản cũ thoát → **tự xóa bộ cài cũ** → **mở bộ cài mới**; sau đó bản cũ tự đóng.
- Có thể kiểm tra thủ công bằng liên kết **Kiểm tra cập nhật** trong bộ cài.
- Nếu không có mạng hoặc GitHub không phản hồi, bộ cài bỏ qua và vẫn dùng bình thường.

> Để tự cập nhật hoạt động, bản phát hành trên GitHub phải có tag dạng `v<version>` (ví dụ `v1.1.0`) và đính kèm `Gotchu-Setup-<version>.exe` (nên kèm `<tệp>.sha256`).

### 3.2. Cập nhật thủ công

- Tải bộ cài mới từ Releases, chạy và bấm **Cài đặt lại** (nhớ đóng Word trước).
- Hoặc từ mã nguồn: đóng hẳn Word → `build.ps1` → `install.ps1` → mở lại Word. (Nếu Word còn chạy, tệp DLL trong `%LOCALAPPDATA%\Gotchu` bị khóa nên bước sao chép sẽ lỗi; hãy đóng Word trước.)

## 4. Xử lý sự cố

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
| --- | --- | --- |
| Không thấy nhóm **Gọt Chữ** trên ribbon | Add-in chưa được bật, bị Word tắt do lỗi trước đó, hoặc Word đang ở Safe Mode | Vào **File → Options → Add-ins → Manage: COM Add-ins → Go…**, tích **Gọt Chữ** rồi OK. Khởi động lại Word. Kiểm tra `LoadBehavior` trong `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` phải là `3`. |
| Word hiện “Word is running into problems with the 'gotchu.wordaddin' add-in…” | Word ghi nhận add-in từng gây lỗi (thường do bản build lỗi thời điểm thử nghiệm hoặc DLL bị khóa/ghi đè dở) | Chọn **No** để không tắt add-in; đóng Word, chạy lại bộ cài (hoặc `install.ps1`), mở lại Word. Nếu vẫn lỗi: **File → Options → Add-ins → Manage: Disabled Items → Go…**, bật lại **Gọt Chữ** (hoặc gỡ rồi cài lại). |
| Add-in nằm trong **Inactive Application Add-ins** | `LoadBehavior` khác 3 hoặc bị tắt | Mở **Manage: COM Add-ins → Go…**, tích **Gọt Chữ**, OK, khởi động lại Word. |
| Ribbon có tab **Gọt Chữ** nhưng Home không thấy nhóm | Cửa sổ Word hẹp, ribbon bị thu gọn | Bấm tab **Gọt Chữ**; hoặc bấm mũi tên/mở rộng ribbon; kéo rộng cửa sổ Word. |
| Bộ cài báo “Microsoft Word đang mở…” | Tiến trình `WINWORD.EXE` còn chạy | Đóng hẳn mọi cửa sổ Word (kiểm tra Task Manager không còn `WINWORD.EXE`) rồi bấm **Cài đặt lại** / **Gỡ cài đặt** lại. |
| Báo “Máy đang dùng Microsoft Office 32-bit (x86)…” khi cài | Bản 1.0.0 chỉ hỗ trợ Office 64-bit | Cài Office 64-bit hoặc mở issue để yêu cầu bản 32-bit. |
| Windows SmartScreen cảnh báo khi chạy bộ cài | Bộ cài chưa được ký số code-signing | Chọn **More info → Run anyway** nếu tải từ trang Releases chính thức; có thể đối chiếu SHA-256 với tệp `.sha256`. |
| Bộ cài báo “Không kiểm tra được cập nhật…” | Không có mạng, GitHub API bị chặn/giới hạn tần suất, hoặc proxy | Bỏ qua (bộ cài vẫn cài/gỡ bình thường) hoặc tải bộ cài mới thủ công từ Releases. Có thể trỏ tới nguồn cập nhật khác bằng biến môi trường `GOTCHU_UPDATE_FEED` (URL trả JSON cùng định dạng GitHub Releases API). |
| Cập nhật tải về nhưng không mở bộ cài mới | Chính sách PowerShell/hạn chế thư mục tạm chặn tiến trình thay thế | Mở thủ công tệp `Gotchu-Setup-<version-mới>.exe` nằm cạnh bộ cài cũ (hoặc trong `%TEMP%\Gotchu\Updates`). |
| Build báo không tìm thấy PIA (`office.dll`, `Microsoft.Office.Interop.Word.dll`, `extensibility.dll`, `stdole.dll`) | Máy chưa cài Office hoặc thiếu PIAs .NET | Cài/repair Microsoft Office trên máy build, hoặc dùng gói phát hành (không cần build). |
| Không đổi được khổ giấy/lề hoặc không thấy số trang | Header/footer đang có nội dung; tài liệu nhiều section; hoặc đang ở chế độ chỉ vùng chọn | Đọc mục **GHI CHÚ** trong hộp thoại kết quả. Gọt Chữ cố ý giữ nguyên header/footer có sẵn và không tự thêm số trang khi tài liệu nhiều section. |
| Báo lỗi “Không xác định được đúng vị trí ký tự cần sửa…” | Đoạn chứa field/content control/theo dõi thay đổi làm lệch vị trí ký tự | Gọt Chữ dừng trước khi ghi để tránh sửa nhầm. Chuyển field/content control liên quan thành văn bản thường hoặc sửa tay, rồi chạy lại. |
| Câu có `&` tiếng Anh bị đổi thành “và” (hoặc ngược lại) | Quy tắc nhận diện tên riêng tiếng Anh là heuristic | Dùng **Tùy chọn & Xem trước** để kiểm tra; sửa tay trường hợp đặc biệt; báo lỗi kèm câu ví dụ đã ẩn thông tin nhạy cảm. |
| Dấu nháy bị đóng/mở sai trong đoạn trích lồng phức tạp | Trạng thái nháy là heuristic theo ngữ cảnh | Xem trước đoạn đó; tách câu hoặc sửa tay; báo lỗi. |
| Bấm **Gọt nhanh** nhưng báo “Chưa có vùng chọn nào…” | Nút **Chỉ vùng chọn** đang bật (pressed) | Bôi đen đoạn cần xử lý, hoặc bấm lại **Chỉ vùng chọn** để tắt (chuyển sang toàn bộ tài liệu). |
| Nút không phản hồi / có lỗi lạ | Xem log chẩn đoán | Mở `%LOCALAPPDATA%\Gotchu\addin.log` (chỉ ghi thời điểm nạp, lỗi; không có nội dung tài liệu) và gửi kèm khi báo lỗi. |
| Giao diện vẫn là tiếng Việt (hoặc tiếng Anh) dù đã đổi ngôn ngữ | Đổi ngôn ngữ lúc Word đang mở, hoặc registry chưa đổi | Đóng hẳn Word rồi mở lại. Kiểm tra `HKCU\Software\BeSuaIT\Gotchu\Language` là `vi` hoặc `en`; hoặc mở bộ cài, chọn ngôn ngữ rồi bấm **Cài đặt lại**. |
| Sau khi cập nhật mã nguồn, hành vi vẫn như cũ | DLL cũ còn trong `%LOCALAPPDATA%\Gotchu` do Word đang chạy lúc cài | Đóng hẳn Word (kiểm tra Task Manager không còn `WINWORD.EXE`), chạy lại bộ cài hoặc `install.ps1`, mở lại Word. |

## 5. Quyền riêng tư & bảo mật

- Add-in chạy hoàn toàn trong tiến trình Word trên máy bạn; **không có backend, không telemetry, không gửi nội dung tài liệu ra ngoài**.
- Add-in không tự kết nối mạng. Chỉ khi bạn bấm các nút **Quy tắc & giới hạn / Hướng dẫn cài đặt / Báo lỗi**, add-in mới mở URL tương ứng trên GitHub bằng trình duyệt mặc định.
- **Bộ cài** có kết nối mạng duy nhất: kiểm tra bản phát hành mới nhất trên GitHub API và (nếu có bản mới) tải bộ cài mới cùng tệp `.sha256` từ GitHub Releases (hoặc từ URL trong biến môi trường `GOTCHU_UPDATE_FEED`). Bộ cài không gửi dữ liệu tài liệu; yêu cầu chỉ gồm `User-Agent` và header HTTP thông thường.
- Log `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi thời điểm nạp/ngắt add-in và thông báo lỗi kỹ thuật; **không ghi văn bản tài liệu**.
- Add-in không đọc/ghi tệp ngoài thư mục `%LOCALAPPDATA%\Gotchu` và registry `HKCU` của chính nó.
- Khi báo lỗi trên GitHub Issues, hãy xóa thông tin cá nhân, bí mật công vụ và nội dung nhạy cảm khỏi văn bản mẫu.

## 6. Ghi chú cho nhà phát triển

- Kiến trúc và luồng dữ liệu: [KIEN-TRUC.md](KIEN-TRUC.md).
- Quy tắc và giới hạn: [QUY-TAC.md](QUY-TAC.md).
- Quy trình build/test/package: xem `scripts/build.ps1`, `scripts/build-setup.ps1`, `scripts/test.ps1`, `scripts/package.ps1`. Khi thêm tệp `.cs` mới trong `src\Gotchu.Core`, `src\Gotchu.AddIn` hoặc `src\Gotchu.Setup`, không cần sửa danh sách biên dịch (script tự gom `*.cs`); nếu thêm tài nguyên nhúng (ảnh, XML), cập nhật danh sách `/resource:` trong `build.ps1` và hằng tiền tố trong `RibbonResources.cs`.
- Phiên bản khai báo một lần tại `src\SharedInfo.cs`; `build.ps1`, `build-setup.ps1`, `package.ps1`, `install.ps1` đều đọc từ đây.
- Khi sửa `ribbon.xml` / `ribbon.en.xml`, giữ đúng tên callback trong `AddIn.cs` và giữ nguyên `id` của control giữa hai ngôn ngữ:
  - button: `OnAction(IRibbonControl control)`
  - toggleButton: `OnToggle(IRibbonControl control, bool pressed)` + `GetPressed(IRibbonControl control)`
  - ảnh: `GetImage(IRibbonControl control)` trả `stdole.IPictureDisp`
  - `onLoad`: `OnRibbonLoaded(IRibbonUI ribbon)`
- Chuỗi giao diện add-in nằm trong `src\Gotchu.AddIn\Localization.cs`; chuỗi giao diện bộ cài nằm trong `src\Gotchu.Setup\SetupStrings.cs`. Thêm ngôn ngữ mới = thêm một bảng chuỗi và một mục trong combobox ngôn ngữ của bộ cài.
- Khi thử nghiệm, dùng tài liệu nháp và lưu bản sao trước. `Ctrl+Z` sau mỗi lần Gọt phải trả lại nguyên trạng toàn bộ (một bước “Gọt Chữ”).
