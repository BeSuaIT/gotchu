# Cài đặt & xử lý sự cố

Gọt Chữ là **COM Add-in native cho Microsoft Word** (C++ / Win32 COM, không dùng .NET), kèm **bộ cài native một tệp** có tự cập nhật. Add-in chạy được với **Word 2007–365**, cả bản **32-bit và 64-bit**, trên **Windows 7 SP1 trở lên** (32-bit hoặc 64-bit). Sau khi cài, add-in xuất hiện trong hộp thoại **File → Options → Add-ins → Manage: COM Add-ins → Go…** và đăng ký công cụ trực tiếp trên ribbon: **một tab ribbon duy nhất “Gọt Chữ”** (từ 3.0.0 đã bỏ nhóm nút trên tab Home).

## 1. Yêu cầu

| Thành phần | Yêu cầu |
| --- | --- |
| Hệ điều hành | Windows 7 SP1, Windows 8/8.1, Windows 10 hoặc Windows 11 — **cả 32-bit và 64-bit** (Windows 10/11 được khuyến nghị). |
| Microsoft Word | Word desktop **2007, 2010, 2013, 2016, 2019, 2021 hoặc Microsoft 365** — cả bản **32-bit và 64-bit**. Không hỗ trợ Word trên web hay Word cho Mac. |
| .NET Framework / VC++ Runtime | **Không cần.** Add-in và bộ cài là ứng dụng native C++, liên kết static CRT. |
| Quyền cài đặt | Không cần quyền Administrator: mọi thứ ghi trong `HKCU` và `%LOCALAPPDATA%\Gotchu` (cả hai view registry 32-bit và 64-bit trên Windows 64-bit). |
| Chỉ khi build từ mã nguồn | Visual Studio Build Tools / Visual Studio 2019–2022 với workload **Desktop development with C++** (MSVC + Windows SDK). **Không cần** cài Microsoft Office hay bộ PIAs. |
| Chỉ khi dùng script dự phòng | Windows PowerShell 5.1 (có sẵn trên Windows 10/11; Windows 7/8 cần cài WMF 5.1 nếu muốn dùng script). |

## 2. Cài đặt

### 2.1. Bộ cài `Gotchu-Setup-<version>.exe` (khuyên dùng)

1. Tải `Gotchu-Setup-3.4.0.exe` (và tệp `Gotchu-Setup-3.4.0.exe.sha256` nếu muốn kiểm tra) từ **GitHub Releases**.
2. Chạy `Gotchu-Setup-3.4.0.exe`. Đây là ứng dụng Win32 native một tệp, đã nhúng sẵn cả add-in 32-bit và 64-bit; không cần cài thêm gì.
   - Bộ cài **chưa được ký số code-signing**, nên Windows SmartScreen có thể hiện cảnh báo. Chọn **More info → Run anyway** nếu bạn tải tệp từ trang Releases chính thức.
   - Có thể đối chiếu mã SHA-256 với nội dung tệp `.sha256` trước khi chạy.
3. Ở góc trên bên phải bộ cài, chọn ngôn ngữ giao diện **Tiếng Việt** hoặc **English**. Lựa chọn này áp dụng cho cả bộ cài lẫn giao diện Gọt Chữ trong Word (lưu trong registry, xem mục 2.4).
4. Bấm **Cài đặt** (hoặc **Cài đặt lại** nếu máy đã có bản cũ). Bộ cài sẽ:
   - từ chối nếu **Microsoft Word đang mở** (hãy đóng hẳn Word rồi thử lại);
   - sao chép **cả hai** phiên bản add-in vào `%LOCALAPPDATA%\Gotchu\`:
     - `Gotchu.AddIn.x64.dll` cho Word 64-bit,
     - `Gotchu.AddIn.x86.dll` cho Word 32-bit;
   - đăng ký COM + COM Add-in cho **cả hai view registry** (64-bit và 32-bit / `WOW6432Node`) để Word 64-bit dùng DLL x64 còn Word 32-bit trên Windows 64-bit dùng DLL x86. Không cần chọn phiên bản theo bitness — cùng một bộ cài chạy cho mọi máy;
   - hiển thị phiên bản và kiến trúc Word nếu nhận diện được, ví dụ "Microsoft Word: phiên bản 2010 (32-bit)", "Microsoft 365 (64-bit)" hoặc "phiên bản 2016 trở lên (64-bit)" (chỉ để tham khảo; không nhận diện được vẫn cài bình thường).
5. Khi cài xong, bấm **Mở Word** ngay trên bộ cài (hoặc **Đóng** rồi tự mở Microsoft Word). Nút **Mở Word** chỉ bật khi Gọt Chữ đã được cài.

Bộ cài dùng chung cho **cả Windows/Word cũ và mới**: không có bản riêng cho Windows 7 hay Windows 11.

Khi mở, bộ cài tự kiểm tra bản phát hành mới nhất trên GitHub (xem mục 3.1). Muốn gỡ cài đặt, mở lại bộ cài và bấm **Gỡ cài đặt** (đóng Word trước nếu đang mở).

Ảnh minh họa giao diện bộ cài, ribbon và các hộp thoại: xem mục **Ảnh minh họa** trong [README](../README.md#ảnh-minh-họa) (hoặc bản tiếng Anh [README.en.md](../README.en.md#screenshots)).

### 2.1b. Cài đặt im lặng / tham số dòng lệnh (3.0.0)

Dùng cho phòng máy hoặc triển khai tự động; **vẫn chỉ ghi HKCU, không cần quyền Administrator**, không hiện giao diện và không tự kiểm tra cập nhật:

```powershell
# Cài đặt (hoặc cài đặt lại) im lặng; /lang=vi hoặc /lang=en
Start-Process .\Gotchu-Setup-3.4.0.exe -ArgumentList '/silent','/lang=vi' -Wait -PassThru

# Gỡ cài đặt im lặng
Start-Process .\Gotchu-Setup-3.4.0.exe -ArgumentList '/uninstall','/silent' -Wait -PassThru
```

| Tham số | Ý nghĩa |
| --- | --- |
| `/silent`, `/s`, `-silent`, `--silent` | Chạy không giao diện; mặc định là **cài đặt** (hoặc cài đặt lại). |
| `/lang=vi`, `/lang=en` (hoặc `/lang vi`) | Chọn ngôn ngữ ghi vào registry `Language`; bỏ trống = giữ ngôn ngữ đang cài, nếu chưa có thì theo ngôn ngữ Windows. `/lang=…` cũng dùng để chọn ngôn ngữ ban đầu cho bản giao diện. |
| `/uninstall`, `/u`, `-uninstall`, `--uninstall` | Gỡ cài đặt; kết hợp `/uninstall /silent` để gỡ im lặng. |

**Mã thoát:** `0` thành công; `1` lỗi cài/gỡ (ví dụ DLL đang bị khóa); `2` Microsoft Word đang mở (hãy đóng hẳn `WINWORD.EXE` rồi chạy lại); `3` tham số không hợp lệ (ví dụ `/lang=fr`, `/silent /help`).

### 2.2. Cài bằng script (dự phòng)

Nếu không chạy được bộ cài, dùng gói zip `Gotchu-3.4.0-win.zip` (cũng có trong Releases):

1. Giải nén vào một thư mục bất kỳ, ví dụ `C:\Gotchu`. Trong thư mục có:

   ```text
   Gotchu-Setup-3.4.0.exe
   Gotchu-Setup-3.4.0.exe.sha256
   Gotchu.AddIn.x86.dll
   Gotchu.AddIn.x64.dll
   install.ps1
   uninstall.ps1
   HUONG-DAN.txt
   LICENSE
   NOTICE.md
   ```

2. Mở PowerShell 5.1 tại thư mục đó và chạy:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1
   ```

   Có thể chọn sẵn ngôn ngữ giao diện add-in:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1 -Language en   # hoặc vi
   ```

   Script sao chép DLL, đăng ký cả hai view registry (64-bit và 32-bit) và không cài bộ cài tự cập nhật; muốn nhận cập nhật tự động, hãy dùng `Gotchu-Setup-<version>.exe`.

3. Đóng hẳn Word nếu đang mở, rồi mở lại Word.
4. Gỡ bằng script: `powershell -ExecutionPolicy Bypass -File .\uninstall.ps1` (thêm `-KeepFiles` nếu muốn giữ `%LOCALAPPDATA%\Gotchu`).

### 2.3. Từ mã nguồn

Yêu cầu: Windows + Visual Studio Build Tools (hoặc Visual Studio 2019/2022) có workload **Desktop development with C++** (MSVC + Windows SDK). Không cần Microsoft Office, không cần .NET SDK, không cần Node.js.

```powershell
cd D:\VibeCoding\gotchu
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\test.ps1
powershell -ExecutionPolicy Bypass -File scripts\install.ps1
```

- `build.ps1` tự tìm `vcvarsall.bat` qua `vswhere.exe` (hoặc đường dẫn cài đặt phổ biến), biên dịch:
  - `src\native\core` (logique thuần C++: Normalizer, Diff, Detector, FormatPlanner),
  - `src\native\addin` + `src\native\common` → `dist\Gotchu.AddIn.x86.dll` (32-bit) và `dist\Gotchu.AddIn.x64.dll` (64-bit),
  - `src\native\tests` → `dist\Gotchu.Tests.exe`.
- `test.ps1` chạy 60 kiểm thử lõi native (không cần Word).
- `install.ps1` sao chép DLL vào `%LOCALAPPDATA%\Gotchu\` và đăng ký COM cho cả hai view registry.
- Muốn tạo bộ cài: `powershell -ExecutionPolicy Bypass -File scripts\build-setup.ps1` → `dist\Gotchu-Setup-<version>.exe` + `.sha256`.
- Muốn đóng gói đầy đủ: `powershell -ExecutionPolicy Bypass -File scripts\package.ps1` → `dist\Gotchu-Setup-<version>.exe`, `.sha256` và `dist\Gotchu-<version>-win.zip`.
- Phiên bản được khai báo tập trung tại `src\native\version.h` (dùng chung cho add-in, bộ cài và script).

### 2.4. Bộ cài ghi những gì?

Tất cả trong `HKEY_CURRENT_USER` (không đụng `HKLM`, không cần Admin). Với mỗi **view registry** (Windows 64-bit: view 64 và view 32; Windows 32-bit: chỉ view mặc định):

```text
HKCU\Software\Classes\CLSID\{0F317010-C158-4190-AF30-F3203BD84317}\InprocServer32
    (Default)        = %LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x64.dll   (view 64-bit)
                       %LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x86.dll   (view 32-bit / WOW6432Node)
    ThreadingModel   = Both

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
    Language            = vi | en          (ngôn ngữ giao diện add-in; đổi tại Thông tin → Tiếng Việt / English; thiếu khóa thì theo ngôn ngữ Windows)
    InstalledVersion    = 3.4.0
    TrackChanges        = 0 | 1             (do add-in tự ghi khi bật/tắt nút “Theo dõi thay đổi”; thiếu khóa = tắt)
    SkipYellowHighlight = 0 | 1             (tùy chọn “Bỏ qua đoạn tô nền vàng” của thiết lập hiện tại — đồng bộ từ presets.txt; thiếu khóa = bật)
    SkipBookmark        = 0 | 1             (tùy chọn “Bỏ qua đoạn có bookmark gotchu_skip” của thiết lập hiện tại; thiếu khóa = bật)
    AutoUpdateCheck     = 0 | 1             (tự động kiểm tra cập nhật khi mở Word; thiếu khóa = bật; đổi trong hộp thoại Kiểm tra cập nhật…)
    LastUpdateCheck     = <unix seconds>    (thời điểm kiểm tra cập nhật tự động gần nhất; tối đa 1 lần/24 giờ)
    FullTools           = 0 | 1             (chế độ Hiện đủ công cụ trên ribbon; thiếu khóa = 0)
    CharSpacingStepCondense = <pt>          (bước co chữ mỗi lần bấm ◀, mặc định 0.1; 0.05–2.0)
    CharSpacingStepExpand   = <pt>          (bước giãn chữ mỗi lần bấm ▶, mặc định 0.1; 0.05–2.0)
```

Các giá trị do add-in tự ghi trong `HKCU\Software\BeSuaIT\Gotchu`: `TrackChanges` (Theo dõi thay đổi); `SkipYellowHighlight`, `SkipBookmark` (đồng bộ theo thiết lập hiện tại để tương thích 2.2.0 — nguồn chính từ 2.3.0 là `presets.txt`); `Language` (từ Tùy chọn); `AutoUpdateCheck`, `LastUpdateCheck` (từ hộp thoại Kiểm tra cập nhật); `FullTools` (ô Hiện đủ công cụ); `CharSpacingStepCondense`, `CharSpacingStepExpand` (hộp thoại Tùy chọn giãn chữ). Gỡ cài đặt sẽ xóa cả khóa này.

Khi cài đè lên bản cũ (kể cả bản .NET 1.x từng dùng `mscoree.dll`/`Assembly`/`CodeBase`), bộ cài xóa khóa CLSID/ProgID/Add-in cũ trước rồi ghi lại giá trị native.

Tệp trên đĩa:

```text
%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x86.dll    # add-in cho Word 32-bit
%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x64.dll    # add-in cho Word 64-bit
%LOCALAPPDATA%\Gotchu\addin.log               # log chẩn đoán (chỉ sự kiện, không có nội dung tài liệu)
%LOCALAPPDATA%\Gotchu\protected-terms.txt     # Từ điển bảo vệ do người dùng nhập (UTF-8, mỗi dòng một từ/cụm; chỉ lưu trên máy)
%LOCALAPPDATA%\Gotchu\presets.txt             # Thiết lập mặc định [default] và các preset [preset] (UTF-8; chỉ lưu trên máy)
%LOCALAPPDATA%\Gotchu\docs\quy-tac.pdf          # PDF nhúng sẵn Quy tắc & giới hạn (trích từ resource DLL khi mở lần đầu)
%LOCALAPPDATA%\Gotchu\docs\huong-dan-su-dung.pdf # PDF nhúng sẵn Hướng dẫn sử dụng (trích từ resource DLL khi mở lần đầu)
```

Khi tự cập nhật, bộ cài mới được tải về **cùng thư mục** với bộ cài đang chạy (ví dụ `Gotchu-Setup-3.4.0.exe`, nếu không ghi được thì dùng `%TEMP%\Gotchu\Updates`); sau đó một bản sao tạm của bộ cài (đặt trong `%TEMP%\Gotchu\`) chờ tiến trình cũ thoát, tự xóa bộ cài cũ, mở bộ cài mới rồi tự xóa chính nó. Muốn đổi ngôn ngữ sau khi cài (từ 3.0.0): mở **Thông tin → Tiếng Việt / English** trên tab **Gọt Chữ** (từ 3.3.0, mục ngôn ngữ trong Tùy chọn đã bỏ), đóng hộp thoại thông báo rồi **đóng hẳn Word và mở lại**; hoặc mở lại bộ cài, chọn ngôn ngữ khác rồi bấm **Cài đặt lại**; hoặc sửa `Language` trong registry rồi khởi động lại Word.

### 2.5. Kiểm tra sau khi cài

1. Mở Word. Tab **Home** **không còn** nhóm nút Gọt Chữ (đã bỏ từ 3.0.0). Cạnh tab Home (sau tab Home) có **một tab ribbon duy nhất “Gọt Chữ”**.
2. Tab **Gọt Chữ** (từ 3.3.0) gồm 4 nhóm gọn theo việc: **Gọt văn bản** (**Gọt nhanh**, **Quy định chung**, **Hành chính NĐ 30**, **APA 7**, **Trợ lý APA 7…**, **Áp dụng preset**, **Tùy chọn…**, **Gọt hàng loạt…**, **Chỉ vùng chọn**, **Theo dõi thay đổi**), **Kiểm tra** (**Kiểm tra thể thức**, **Xóa chú thích kiểm tra**, **Hiện đủ công cụ**), **Bố cục và trang** (**Định dạng trang giấy**, **Chuẩn hóa bố cục**, **Chèn đường kẻ**, **Chèn số trang**, **Chèn trang ngang/dọc**, **Xóa trang thừa**), **Tiện ích** (**Đọc số tiền**) và **Thông tin** (menu **Thông tin**). Tích **Hiện đủ công cụ** để hiện thêm **Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị**, **Chèn mã QR**. Mọi nút dùng biểu tượng gốc của Word (imageMso).
3. Vào **File → Options → Add-ins**. Ở mục **Active Application Add-ins** phải thấy **Gọt Chữ** (Location: `…\AppData\Local\Gotchu\Gotchu.AddIn.x64.dll` với Word 64-bit, hoặc `…\Gotchu.AddIn.x86.dll` với Word 32-bit; Type: **COM Add-in**). Chọn **Manage: COM Add-ins → Go…** sẽ thấy **Gọt Chữ** đã được tích.
4. Thử nhanh: dán vào Word đoạn

   ```text
   Sở Kế hoạch & Đầu tư nói: "Chúng tôi chọn A, B, và C – không phải D".
   ```

   rồi bấm **Gọt Chữ → Quy định chung**. Kết quả phải là:

   ```text
   Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.
   ```

   Hộp thoại **Gọt Chữ — Kết quả** hiện ra với thống kê thay đổi. Nhấn `Ctrl+Z` một lần để hoàn tác (Word 2010 trở lên).

   Thử **Theo dõi thay đổi**: bật nút **Theo dõi thay đổi** trên tab **Gọt Chữ**, chạy Gọt trên một đoạn mới — các thay đổi hiện thành revision trong thẻ **Review** (Accept/Reject), trạng thái Track Changes của Word trở về như trước và nút này tự tắt lại nếu bạn tắt nó. Nhớ **Accept/Reject** hết revision trước khi Gọt tiếp.

   Thử **Từ điển bảo vệ & vùng bỏ qua**: mở **Tùy chọn & Xem trước**, thêm `ACME & CO` vào ô **Từ điển bảo vệ**, bấm **Xem trước** — câu chứa `ACME & CO` giữ nguyên `&`; tô nền vàng một đoạn hoặc đặt bookmark `gotchu_skip` cho đoạn khác — hai đoạn đó giữ nguyên, Kết quả ghi “Đã bỏ qua … đoạn”. Xem chi tiết tại [QUY-TAC.md](QUY-TAC.md) mục 9.

   Thử **Thiết lập mặc định & preset**: mở **Tùy chọn & Xem trước**, ở thanh **PRESET** chọn **Văn bản cơ quan** hoặc **Tiểu luận APA** → các ô bên dưới đổi theo; bấm **Xem trước** để thấy chuẩn được chọn tay. Sửa một ô bất kỳ → thanh chuyển thành **— Tùy chỉnh —**; bấm **Lưu thành preset…** để đặt tên mới, **Lưu làm mặc định** để Gọt nhanh dùng thiết lập này, **Khôi phục mặc định** để trả về ban đầu. Trên tab **Gọt Chữ**, menu **Áp dụng preset** liệt kê *Áp dụng thiết lập mặc định* + các preset + *Quản lý preset…* để Gọt ngay. Chi tiết tại [QUY-TAC.md](QUY-TAC.md) mục 10.

   Thử **Gọt hàng loạt**: sao chép vài tệp `.docx` vào một thư mục thử nghiệm, mở **Gọt Chữ → Gọt hàng loạt…**, bấm **Thêm tệp…** (chọn nhiều tệp một lúc) hoặc **Thêm thư mục…** (bật **Gồm cả thư mục con** nếu cần), chọn chuẩn (mặc định **Tự động nhận diện**), để **Lưu bản sao cạnh tệp gốc (hậu tố -gotchu)** rồi bấm **Gọt hàng loạt**. Mỗi tệp có dòng báo cáo `✓ … → …-gotchu.docx (N vị trí đã sửa)`, `• … (không có thay đổi — bỏ qua)` hoặc `✗ …: lý do`; tệp gốc không bị sửa. Muốn ghi đè thì chọn **Ghi đè tệp gốc (có xác nhận)** — chỉ nên dùng khi đã sao lưu vì không thể hoàn tác bằng `Ctrl+Z`. Chi tiết tại [QUY-TAC.md](QUY-TAC.md) mục 14.

   Thử **Thể thức riêng**: mở **Tùy chọn & Xem trước → Thể thức riêng**, sửa một ô bất kỳ (vd Rộng `16`, Cao `24`, Phông `Arial`, Cỡ `12.5`, Giãn dòng `1.25`, Thụt đầu dòng `0.6`, Canh lề `Phải`, Vị trí số trang `Chân trang — phải`, tích **Ẩn số trang ở trang đầu**) — chuẩn tự chuyển sang **Thể thức riêng (tùy chỉnh)**; bấm **Xem trước** rồi **Áp dụng** để thấy khổ giấy, lề, phông, giãn dòng, thụt dòng, canh lề và số trang đổi theo; `Ctrl+Z` hoàn tác. Bấm **Lưu thành preset…** đặt `Đại học X`, đổi vài ô (vd khổ ngang Rộng `29.7`, Cao `21`, Times New Roman 13, giãn `1.15`, thụt `-1`, số trang `Đầu trang — trái`) rồi lưu tiếp `Cơ quan Y`; chọn lại preset ở thanh PRESET hoặc menu **Áp dụng preset** để Gọt ngay. Chi tiết tại [QUY-TAC.md](QUY-TAC.md) mục 15.

   Thử **Trợ lý APA 7**: bấm **Gọt Chữ → Trợ lý APA 7…**. Tab **Trang bìa**: nhập tiêu đề, tác giả, đơn vị, môn học, giảng viên, ngày rồi bấm **Tạo trang bìa** — trang bìa APA 7 được chèn vào đầu tài liệu, có ngắt trang trước nội dung cũ và số trang góc trên phải (`Ctrl+Z` hoàn tác). Tab **Gán Heading 1–5**: xem danh sách dòng tiêu đề được gợi ý, chọn dòng → đổi **Bỏ qua / Cấp 1–5** → **Áp dụng Heading 1–5**. Tab **Danh mục tham khảo**: bấm **Kiểm tra danh mục & trích dẫn** để xem báo cáo thứ tự ABC, trích dẫn thiếu/sai năm/không được trích dẫn — báo cáo chỉ đọc, **không tự sửa tài liệu**; có nút **Sao chép báo cáo**. Chi tiết tại [QUY-TAC.md](QUY-TAC.md) mục 16.

   Thử **3.0.0 — ngôn ngữ, ghi nhớ chuẩn, chèn thêm số trang, xuất/nhập**:
   - Mở **Thông tin → English**, đóng hộp thoại thông báo, đóng hẳn Word rồi mở lại — giao diện đổi sang tiếng Anh; đổi lại **Thông tin → Tiếng Việt** tương tự.
   - Bấm **Quy định chung** cho một tài liệu có trích dẫn kiểu APA → `GotchuStandard` = `general`; bấm **Gọt nhanh** lần sau vẫn dùng Quy định chung (không tự đổi sang APA). Chọn **Tự động nhận diện** trong Tùy chọn rồi **Áp dụng** để nhận diện lại.
   - Tạo tài liệu đã có chữ ở đầu trang (với Hành chính/APA) hoặc chân trang (với Thể thức riêng), bật ô **Chèn thêm số trang (giữ nội dung cũ)** rồi Áp dụng — nội dung cũ còn nguyên, có thêm tab + số trang; tắt ô thì giữ nguyên và chỉ ghi chú.
   - Bấm **Xuất…** lưu tệp `.gotchu`, sửa preset, rồi **Nhập…** tệp đó để khôi phục mặc định + preset.
   - Bấm **Thông tin → Quy tắc & giới hạn** / **Hướng dẫn sử dụng** khi không có mạng → mở PDF trong `%LOCALAPPDATA%\Gotchu\docs`; bấm **Thông tin → Kiểm tra cập nhật…** để bật/tắt tự động hoặc mở Releases; bấm **Thông tin → Báo lỗi / đề xuất…** điền thử và kiểm tra trang GitHub điền sẵn (không bấm Submit nếu không muốn gửi). Chi tiết tại [HUONG-DAN-SU-DUNG.md](HUONG-DAN-SU-DUNG.md).

   Thử **3.1.0 — Đọc số tiền & Trình bày**:
   - Gõ `1250000`, bôi đen rồi bấm **Gọt Chữ → Đọc số tiền** → hộp thoại điền sẵn số, hiện “Một triệu hai trăm năm mươi nghìn đồng”; thử `24` + tích **Đọc 4 là “tư”** → “Hai mươi tư đồng”, `105` + tích **“lẻ” thay “linh”** → “Một trăm lẻ năm đồng”, `2000` + tích **“ngàn” thay “nghìn”** → “Hai ngàn đồng”; bấm **Chèn sau số đang chọn** → `1250000 (Một triệu … đồng)`.
   - Tạo một bảng và vài ảnh nội tuyến, tích **Hiện đủ công cụ** rồi thử nhóm **Bảng và ảnh**: **Căn giữa bảng**, **Căn giữa ảnh**, **Lặp dòng tiêu đề bảng**, **Căn giữa ô**/**Căn trên ô** (đặt con trỏ trong bảng), **Xóa ký tự thừa (Excel)**, **Giữ cùng đoạn sau**, **Tô vàng chỗ trống (...)**; nhóm **Chữ và dấu**/**Giãn chữ**/**Hiển thị** và **Chèn mã QR**. Chi tiết tại [HUONG-DAN-SU-DUNG.md](HUONG-DAN-SU-DUNG.md) mục 19.

### 2.6. Gỡ cài đặt

- **Bộ cài:** mở `Gotchu-Setup-<version>.exe`, bấm **Gỡ cài đặt**, xác nhận. Bộ cài xóa đăng ký COM/Add-in ở cả hai view registry, xóa `HKCU\Software\BeSuaIT\Gotchu` và thư mục `%LOCALAPPDATA%\Gotchu`. Bộ cài không tự xóa chính nó; bạn có thể xóa tệp `.exe` sau đó.
- **Bộ cài (im lặng):** `Gotchu-Setup-<version>.exe /uninstall /silent` (mã thoát 0 thành công, 1 lỗi, 2 Word đang mở).
- **Script:** `powershell -ExecutionPolicy Bypass -File .\uninstall.ps1`.
- Trước khi gỡ, bấm **Xuất…** trong Tùy chọn nếu muốn giữ thiết lập/preset (gỡ cài đặt xóa `presets.txt`).

Đóng hẳn Word rồi mở lại để thay đổi có hiệu lực.

## 3. Cập nhật / nâng cấp

### 3.1. Tự cập nhật qua bộ cài

- Mỗi khi mở, bộ cài gọi GitHub API `https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` và so sánh phiên bản với bộ cài hiện tại. Bộ cài thử bằng **WinHTTP** trước; nếu gặp lỗi tầng TLS/kết nối (ví dụ Windows 7 chưa có bản cập nhật TLS 1.2 — mã 12175), bộ cài **tự động tìm lại bằng TLS nội bộ (mbedTLS 2.28.8 + bộ chứng chỉ CA gốc Mozilla nhúng sẵn)**, không phụ thuộc TLS của Windows. Vì vậy tự cập nhật vẫn chạy được trên Windows 7/8 cũ mà không cần cài KB3140245.
- Nếu có bản mới hơn **và** bản phát hành có tệp `Gotchu-Setup-<version>.exe`:
  1. bộ cài thông báo phiên bản mới;
  2. tải ngầm tệp cài mới **vào cùng thư mục với bộ cài hiện tại** (nếu không ghi được thì dùng `%TEMP%\Gotchu\Updates`);
  3. nếu bản phát hành có kèm `<tên-tệp>.sha256`, bộ cài đối chiếu SHA-256 (qua Windows CNG/BCrypt) và hủy cập nhật nếu không khớp;
  4. bộ cài sao chép chính nó thành một helper tạm trong `%TEMP%\Gotchu\`, khởi động helper ẩn rồi thoát; helper chờ tiến trình cũ kết thúc → **tự xóa bộ cài cũ** → **mở bộ cài mới** → tự xóa helper.
- Có thể kiểm tra thủ công bằng liên kết **Kiểm tra cập nhật** trong bộ cài.
- Nếu không có mạng hoặc GitHub không phản hồi, bộ cài bỏ qua và vẫn dùng bình thường.
- Nếu cả WinHTTP lẫn TLS nội bộ đều thất bại, thông báo lỗi hiển thị nội dung + mã của cả hai (ví dụ lỗi TLS/SSL 12175 kèm gợi ý KB3140245, hoặc lỗi chứng chỉ/kết nối cụ thể).

> Để tự cập nhật hoạt động, bản phát hành trên GitHub phải có tag dạng `v<version>` (ví dụ `v3.0.0`) và đính kèm `Gotchu-Setup-<version>.exe` (nên kèm `<tệp>.sha256`).

### 3.2. Cập nhật thủ công

- Tải bộ cài mới từ Releases, chạy và bấm **Cài đặt lại** (nhớ đóng Word trước).
- Hoặc từ mã nguồn: đóng hẳn Word → `build.ps1` → `install.ps1` → mở lại Word.
- Hoặc trong Word: **Gọt Chữ → Kiểm tra cập nhật… → Mở trang Releases (kiểm tra thủ công)**.

### 3.3. Kiểm tra cập nhật từ add-in (3.0.0)

- Nút **Kiểm tra cập nhật…** trên tab **Gọt Chữ** mở hộp thoại `Gọt Chữ — Kiểm tra cập nhật`:
  - **Tự động kiểm tra cập nhật khi mở Word** (mặc định bật, lưu registry `AutoUpdateCheck`): khi Word khởi động, add-in gọi `GET https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` bằng WinHTTP (timeout 5 giây, `User-Agent: Gotchu/3.0.0`, không gửi tài liệu/dữ liệu cá nhân), tối đa **một lần mỗi 24 giờ** (`LastUpdateCheck`). Nếu `tag_name` mới hơn phiên bản hiện tại, thông báo hiện ra; bấm **OK** để mở trang phát hành. Không có mạng/lỗi HTTP thì thất bại im lặng.
  - **Mở trang Releases (kiểm tra thủ công)**: mở `https://github.com/BeSuaIT/gotchu/releases` trong trình duyệt mặc định.
- Add-in không tự tải/cài bản mới (khác với bộ cài); muốn cập nhật, tải bộ cài mới từ Releases rồi chạy.
- Hộp thoại **Báo lỗi / đề xuất…**: mở `https://github.com/BeSuaIT/gotchu/issues/new?title=…&body=…` với nội dung điền sẵn (chi tiết, email nếu có, phiên bản Gọt Chữ/Word, ngôn ngữ giao diện). Ảnh đính kèm được sao chép vào clipboard (CF_DIB + PNG nếu là PNG) để dán `Ctrl+V` vào issue; nếu không sao chép được, hộp thoại hướng dẫn kéo-thả ảnh. **Không có dữ liệu nào được gửi trước khi người dùng bấm Submit new issue trên GitHub.**


### 3.4. Cập nhật bộ cài nhiều bước & tự cập nhật Add-in (3.2.0)

- **Bộ cài** khi mở so sánh phiên bản bộ cài đang chạy và phiên bản Add-in đã cài (registry `InstalledVersion`, không có thì đọc phiên bản tệp DLL) với bản phát hành mới nhất trên GitHub. Có thể trỏ URL kiểm tra bằng biến môi trường `GOTCHU_UPDATE_FEED` (dùng khi thử nghiệm).
- **Có bộ cài mới hơn:** nút **Cài đặt / Gỡ cài đặt / Mở Word** bị khóa, khối cảnh báo hiện **Có gì mới** (gạch đầu dòng tóm tắt từ ghi chú phát hành) và nút **Cập nhật bộ cài**. Bấm nút này: tải bộ cài mới về cùng thư mục với bản cũ (kiểm SHA-256), chạy helper chờ bản cũ thoát, **xóa bộ cài cũ** và mở bộ cài mới. Bộ cài mới tự kiểm tra lại; khi đã là bản mới nhất mới kiểm tra Add-in.
- **Có bản cập nhật Add-in (bộ cài đã mới nhất, Add-in cũ hơn bản đi kèm):** hiện khối **Có bản cập nhật Gọt Chữ x.y.z cho Word** kèm changelog, nút chính đổi thành **Cập nhật Add-in** (cài bộ DLL đi kèm như Cài đặt lại).
- **Trong Word (Thông tin → Kiểm tra cập nhật…):** tự động 1 lần/24 giờ (`AutoUpdateCheck`, `LastUpdateCheck`) hoặc thủ công. Khi có bản mới: tải bộ cài mới vào `%LOCALAPPDATA%\Gotchu\updates`, xác minh SHA-256, rút DLL x64/x86 nhúng trong bộ cài (RCDATA 202/201), ghi đè `Gotchu.AddIn.x64.dll` / `x86.dll` (bản cũ đổi tên `.old.<pid>` và tự xóa ở lần mở sau), cập nhật `InstalledVersion`, lưu `PendingUpdateNotice` / `PendingUpdateNotes`, hiện thông báo kèm changelog nhắc lưu tài liệu và đóng hẳn Word. Lần mở kế tiếp hiện **cập nhật thành công** rồi xóa cờ chờ. Lỗi ở chế độ tự động thất bại im lặng; thủ công báo lỗi trong hộp thoại.
- **Thử nghiệm không cần phát hành thật:** đặt khoá registry `HKCU\Software\BeSuaIT\Gotchu\UpdateFeed` trỏ tới URL JSON dạng GitHub Releases API (cho add-in) hoặc biến môi trường `GOTCHU_UPDATE_FEED` (cho bộ cài).
- **Tài liệu offline:** 4 PDF nhúng (`quy-tac.pdf`, `quy-tac-en.pdf`, `huong-dan-su-dung.pdf`, `huong-dan-su-dung-en.pdf`), chọn theo ngôn ngữ giao diện (`Language`), ghi ra `%LOCALAPPDATA%\Gotchu\docs`.

### 3.5. Công cụ mới 3.3.0 — ribbon chia nhóm, kiểm tra, bố cục, chữ và dấu

- **Ribbon chia nhóm theo việc** (4 nhóm cơ bản + menu Thông tin); ô **Hiện đủ công cụ** trong nhóm **Kiểm tra** bật/tắt các nhóm nâng cao (**Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị**, **Chèn mã QR**), lưu registry `FullTools`.
- **Kiểm tra thể thức** thêm chú thích `Gọt Chữ:` kèm cách sửa (khổ giấy/lề NĐ 30, Quốc hiệu/Tiêu ngữ, phông, cỡ chữ, giãn dòng, thụt đầu dòng), không tự sửa; **Xóa chú thích kiểm tra** dọn sạch các chú thích đó.
- **Bố cục và trang:** **Định dạng trang giấy** (A4, lề 2/2/3/1,6 cm); **Chuẩn hóa bố cục** (Quốc hiệu – Tiêu ngữ – Cơ quan ban hành và Nơi nhận – Người ký thành bảng 2 cột; Sửa xuống dòng và khoảng trắng); **Chèn đường kẻ**; **Chèn số trang** (ẩn trang đầu, Phụ lục đánh số lại từ 1); **Chèn trang ngang/dọc**; **Xóa trang thừa**.
- **Chữ và dấu (bật đủ công cụ):** Cỡ chữ 13/14/15; Bỏ dấu kiểu oà, uý / òa, úy; i/y kiểu i / y; Dấu phẩy thập phân; Chuyển Unicode (.VnTime/VNI → Times New Roman).
- **Giãn chữ & hiển thị:** co/giãn/normal khoảng cách ký tự theo vùng chọn; Co vừa đoạn; bật/tắt Ranh giới văn bản, Dấu góc, Ký hiệu soạn thảo.
- **Bảng và ảnh & tiện ích:** các thao tác Trình bày thành nút riêng, thêm **Xóa ký tự thừa (Excel)** và **Chèn mã QR** (ảnh 3,5 cm, dùng thư viện `qrcodegen` MIT).
- **Tùy chọn:** bỏ mục ngôn ngữ (đổi tại **Thông tin → Tiếng Việt / English**). Tài liệu offline song ngữ, README, ảnh và PDF được cập nhật; chi tiết tại [HUONG-DAN-SU-DUNG.md](HUONG-DAN-SU-DUNG.md) mục 19 và [QUY-TAC.md](QUY-TAC.md) mục 20.

### 3.6. Tùy chọn giãn chữ & hộp thoại QR (3.4.0)

- **Hộp thoại Chèn mã QR** dùng giao diện Fluent đồng bộ (tiêu đề xanh + logo + phụ đề, footer nút **Chèn mã QR**/**Hủy**, tự điền nội dung đang chọn, giới hạn 600 ký tự).
- **Tùy chọn giãn chữ…** (nhóm **Giãn chữ**, bật **Hiện đủ công cụ**): đặt riêng **bước co chữ** và **bước giãn chữ** mỗi lần bấm ◀ / ▶, mặc định 0,1 pt, cho phép 0,05–2,0 pt (nhập `0,2` hoặc `0.3`), giá trị sai bị chặn kèm thông báo. Lưu vào `HKCU\Software\BeSuaIT\Gotchu\CharSpacingStepCondense` và `CharSpacingStepExpand`; **Co vừa đoạn** vẫn tự dò từng 0,1 pt. Kiểm thử: tự đặt 0,2/0,3 rồi bấm ◀ thấy –0,2 pt, bấm ▶ thấy cộng 0,3 pt; mở lại hộp thoại thấy giá trị đã lưu.

## 4. Xử lý sự cố

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
| --- | --- | --- |
| Không thấy tab **Gọt Chữ** trên ribbon | Add-in chưa được bật, bị Word tắt do lỗi trước đó, hoặc Word đang ở Safe Mode | Vào **File → Options → Add-ins → Manage: COM Add-ins → Go…**, tích **Gọt Chữ** rồi OK. Khởi động lại Word. Kiểm tra `LoadBehavior` trong `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` (và nhánh `WOW6432Node` nếu dùng Word 32-bit trên Windows 64-bit) phải là `3`. Tab Home không còn nhóm Gọt Chữ từ 3.0.0 — đó là bình thường. |
| Word hiện “Word is running into problems with the 'got chu' add-in…” | Word ghi nhận add-in từng gây lỗi (thường do bản build lỗi thời điểm thử nghiệm hoặc DLL bị khóa/ghi đè dở) | Chọn **No** để không tắt add-in; đóng Word, chạy lại bộ cài (hoặc `install.ps1`), mở lại Word. Nếu vẫn lỗi: **File → Options → Add-ins → Manage: Disabled Items → Go…**, bật lại **Gọt Chữ** (hoặc gỡ rồi cài lại). |
| Word báo “Safe mode” sau khi từng bị treo | Lần trước Word thoát không bình thường | Chọn **No** (không vào Safe Mode) để Word nạp add-in bình thường; nếu đã lỡ vào Safe Mode, đóng Word rồi mở lại. |
| Add-in nằm trong **Inactive Application Add-ins** | `LoadBehavior` khác 3 hoặc bị tắt | Mở **Manage: COM Add-ins → Go…**, tích **Gọt Chữ**, OK, khởi động lại Word. |
| Không thấy tab **Gọt Chữ** do ribbon bị thu gọn | Cửa sổ Word hẹp hoặc ribbon đang ở chế độ thu gọn | Bấm vào tab **Gọt Chữ** (hoặc `Ctrl+F1` để mở rộng ribbon); kéo rộng cửa sổ Word. |
| Bộ cài báo “Microsoft Word đang mở…” | Tiến trình `WINWORD.EXE` còn chạy | Đóng hẳn mọi cửa sổ Word (kiểm tra Task Manager không còn `WINWORD.EXE`) rồi bấm **Cài đặt lại** / **Gỡ cài đặt** lại. |
| Bộ cài không chạy / báo thiếu DLL | Hiếm gặp — bộ cài là native, đã liên kết static CRT, không cần .NET/VC++ Runtime | Tải lại tệp từ Releases (đối chiếu SHA-256); kiểm tra Windows không chặn tệp (Properties → Unblock). |
| Windows SmartScreen cảnh báo khi chạy bộ cài | Bộ cài chưa được ký số code-signing | Chọn **More info → Run anyway** nếu tải từ trang Releases chính thức; có thể đối chiếu SHA-256 với tệp `.sha256`. |
| Bộ cài báo “Không kiểm tra được cập nhật…” | Không có mạng, GitHub API bị chặn/giới hạn tần suất, proxy, đồng hồ hệ thống sai, hoặc cả WinHTTP lẫn TLS nội bộ đều lỗi | Bộ cài đã tự thử lại bằng TLS nội bộ (mbedTLS + CA nhúng) khi WinHTTP lỗi TLS, nên lỗi 12175 trên Windows 7 cũ **không còn chặn tự cập nhật**. Nếu vẫn lỗi, thông báo hiển thị rõ nội dung + mã của cả hai lần thử (ví dụ “Không kết nối được tới máy chủ (mã lỗi 12029)”, “Chứng chỉ bảo mật của máy chủ không hợp lệ…”, “HTTP 403… — thông báo từ GitHub”). Kiểm tra mạng/proxy và đồng hồ hệ thống; có thể tải bộ cài mới thủ công từ Releases. Có thể trỏ tới nguồn cập nhật khác bằng biến môi trường `GOTCHU_UPDATE_FEED` (URL trả JSON cùng định dạng GitHub Releases API). |
| Cập nhật tải về nhưng không mở bộ cài mới | Chính sách chặn tiến trình/thư mục tạm | Mở thủ công tệp `Gotchu-Setup-<version-mới>.exe` nằm cạnh bộ cài cũ (hoặc trong `%TEMP%\Gotchu\Updates`). |
| Word 2007: bấm `Ctrl+Z` không hoàn tác cả lần Gọt trong một bước | Word 2007 không có đối tượng `UndoRecord` (chỉ có từ Word 2010) | Đây là giới hạn của Word 2007. Add-in vẫn hoạt động; hộp thoại Kết quả hiển thị ghi chú “chưa gom được vào một bước hoàn tác”. Nên lưu bản sao trước khi Gọt; có thể hoàn tác thủ công. |
| Không đổi được khổ giấy/lề hoặc không thấy số trang | Header/footer đang có nội dung; tài liệu nhiều section; hoặc đang ở chế độ chỉ vùng chọn | Đọc mục **GHI CHÚ** trong hộp thoại kết quả. Mặc định Gọt Chữ giữ nguyên header/footer có sẵn và không tự thêm số trang; có thể bật **Chèn thêm số trang (giữ nội dung cũ)** để chỉ chèn thêm tab + trường `PAGE` mà không xóa nội dung cũ (tài liệu nhiều section vẫn không tự thêm số trang), hoặc bật **Sửa chữ trong đầu/chân trang có sẵn** để chỉ sửa ký tự. |
| Báo lỗi “Tài liệu đang có thay đổi chưa được duyệt (Track Changes)…” | Tài liệu đang có revision chưa duyệt — của lần Gọt trước (khi bật **Theo dõi thay đổi**) hoặc của chính Word | Mở thẻ **Review**, dùng **Accept/Reject** cho hết các thay đổi (hoặc **Accept All / Reject All**) rồi chạy Gọt lại. Gọt Chữ dừng trước khi sửa để không chồng revision lên nhau. |
| Bật **Theo dõi thay đổi** nhưng không thấy revision / không đổi được thiết lập | Tài liệu đang được bảo vệ (Protect Document), hoặc lần Gọt chỉ đổi thiết lập trang/định dạng mà Word không ghi nhận | Gỡ bảo vệ tài liệu (**Review → Restrict Editing → Stop Protection**) rồi thử lại. Tài liệu bảo vệ sẽ báo lỗi như cũ và không bị đổi Track Changes. Đọc mục **GHI CHÚ** trong hộp thoại Kết quả. |
| Word báo “Bad bookmark name” khi đặt bookmark `gotchu-skip` | Word không cho phép dấu gạch nối `-` trong tên bookmark (chỉ chữ, số, dấu gạch dưới) | Đặt tên bookmark là **`gotchu_skip`** (gạch dưới). Gọt Chữ cũng nhận `gotchu-skip` nếu tài liệu đã có sẵn bookmark đó. |
| Đoạn tô nền vàng / bookmark `gotchu_skip` vẫn bị sửa | Tùy chọn bỏ qua tương ứng đang tắt trong **Tùy chọn & Xem trước**, hoặc màu tô không phải vàng chuẩn (Highlight = Yellow) | Mở **Tùy chọn & Xem trước → BỎ QUA**, tích lại ô tương ứng. Với bookmark, kiểm tra đúng tên `gotchu_skip` và bookmark có giao với đoạn (nên chọn cả đoạn rồi đặt bookmark). |
| Báo lỗi “Tất cả đoạn trong phạm vi đã chọn đều bị bỏ qua…” | Mọi đoạn trong phạm vi đang được tô nền vàng hoặc nằm trong bookmark `gotchu_skip` | Bỏ tô vàng/bookmark cho các đoạn cần Gọt, hoặc tắt tùy chọn bỏ qua tương ứng trong Tùy chọn. |
| Từ/cụm trong **Từ điển bảo vệ** vẫn bị đổi | Chưa lưu từ điển, hoặc cụm chứa ký tự khác với văn bản (khoảng trắng thừa), hoặc đang sửa trên máy khác | Mở **Tùy chọn & Xem trước** kiểm tra danh sách (mỗi dòng một cụm, không phân biệt hoa/thường; dòng bắt đầu bằng `#` bị bỏ qua) rồi bấm **Xem trước** để đối chiếu. Từ điển được lưu tự động khi đóng hộp thoại (kể cả **Đóng**). Kiểm tra tệp `%LOCALAPPDATA%\Gotchu\protected-terms.txt`. |
| **Gọt nhanh** không tự nhận diện chuẩn / luôn áp một chuẩn khác | (1) Tài liệu đã ghi nhớ chuẩn cũ trong document variable `GotchuStandard` (từ 3.0.0); (2) mặc định/preset đã lưu có `standard` cố định thay vì `auto` | (1) Mở **Tùy chọn & Xem trước**, chọn **Tự động nhận diện (khuyên dùng)** rồi **Áp dụng** để nhận diện lại và ghi đè chuẩn đã nhớ; hoặc xóa document variable `GotchuStandard` trong Word. (2) Chọn **PRESET → Mặc định**, đặt chuẩn **Tự động nhận diện** rồi **Lưu làm mặc định**, hoặc dùng preset `standard=auto`. |
| Quên/không thấy nút cũ trên tab Home | Từ 3.0.0 đã bỏ 3 nút ở tab Home, gom hết vào tab **Gọt Chữ** | Bấm tab **Gọt Chữ** trên ribbon; mọi nút (Gọt nhanh, Chỉ vùng chọn, Tùy chọn, Preset, chuẩn, Thông tin) đều ở đó. |
| Xuất/Nhập thiết lập báo tệp không hợp lệ | Tệp không có mục `[default]` hoặc `[preset]` (hoặc quá 512 KB) | Chỉ nhập tệp do **Xuất…** tạo ra (hoặc tệp cùng định dạng `presets.txt` có `[default]`/`[preset]` hợp lệ). |
| Nút Quy tắc & giới hạn / Hướng dẫn sử dụng không mở được PDF | Máy chưa có trình xem PDF mặc định | Cài Microsoft Edge/Adobe Reader hoặc mở trực tiếp `%LOCALAPPDATA%\Gotchu\docs\quy-tac.pdf` / `huong-dan-su-dung.pdf`. Hai tệp này được trích từ resource nhúng trong DLL, không cần mạng. |
| Tự động kiểm tra cập nhật không báo gì | Đang dùng bản mới nhất, mất mạng, hoặc đã kiểm tra trong 24 giờ qua (hoặc `AutoUpdateCheck=0`) | Mở **Gọt Chữ → Kiểm tra cập nhật…**: bật lại ô tự động, hoặc bấm **Mở trang Releases (kiểm tra thủ công)**. Kiểm tra `AutoUpdateCheck`/`LastUpdateCheck` trong registry. |
| Báo lỗi / đề xuất mở trình duyệt nhưng chưa thấy issue | Thiết kế: hộp thoại chỉ mở trang GitHub với nội dung điền sẵn; bạn cần đăng nhập GitHub, dán ảnh (nếu có) bằng `Ctrl+V` rồi bấm **Submit new issue** | Đăng nhập GitHub trên trang vừa mở, kiểm tra tiêu đề/nội dung, dán ảnh nếu có, rồi bấm **Submit new issue**. Nếu ảnh chưa dán được, kéo-thả tệp ảnh vào ô nội dung issue. |
| Đã tạo/sửa preset nhưng menu **Áp dụng preset** không thấy hoặc không cập nhật | Preset chưa được lưu (đã bấm Đóng trước khi tạo?), tệp `presets.txt` không ghi được, hoặc đang sửa tệp ngoài khi Word mở | Đóng hẳn Word rồi mở lại; kiểm tra `%LOCALAPPDATA%\Gotchu\presets.txt` có khối `[preset]` + `name=…`; xóa tệp để quay về mặc định kèm 2 preset mẫu. |
| Menu **Áp dụng preset** / nút Gọt nhanh báo “Chưa có vùng chọn nào…” | Preset hoặc thiết lập mặc định có `scope=selection` (phạm vi vùng chọn) nhưng chưa bôi đen đoạn nào | Bôi đen đoạn cần xử lý, hoặc tắt nút **Chỉ vùng chọn** trên tab **Gọt Chữ** (hoặc đặt lại phạm vi **Toàn bộ tài liệu** trong Tùy chọn → Lưu làm mặc định). |
| Muốn bỏ toàn bộ preset/mặc định đã tùy chỉnh | — | Đóng Word, xóa `%LOCALAPPDATA%\Gotchu\presets.txt` (giữ nguyên `protected-terms.txt` nếu muốn). Lần mở sau Gọt Chữ tạo lại mặc định nhà máy + 2 preset mẫu. |
| Báo lỗi “Không xác định được đúng vị trí ký tự cần sửa…” | Đoạn chứa field/content control làm lệch vị trí ký tự | Gọt Chữ dừng trước khi ghi để tránh sửa nhầm. Chuyển field/content control liên quan thành văn bản thường hoặc sửa tay, rồi chạy lại. |
| Câu có `&` tiếng Anh bị đổi thành “và” (hoặc ngược lại) | Quy tắc nhận diện tên riêng tiếng Anh là heuristic | Dùng **Tùy chọn & Xem trước** để kiểm tra; sửa tay trường hợp đặc biệt; báo lỗi kèm câu ví dụ đã ẩn thông tin nhạy cảm. |
| Dấu nháy bị đóng/mở sai trong đoạn trích lồng phức tạp | Trạng thái nháy là heuristic theo ngữ cảnh | Xem trước đoạn đó; tách câu hoặc sửa tay; báo lỗi. |
| Bấm **Gọt nhanh** nhưng báo “Chưa có vùng chọn nào…” | Nút **Chỉ vùng chọn** đang bật (pressed) | Bôi đen đoạn cần xử lý, hoặc bấm lại **Chỉ vùng chọn** để tắt (chuyển sang toàn bộ tài liệu). |
| Nút không phản hồi / có lỗi lạ | Xem log chẩn đoán | Mở `%LOCALAPPDATA%\Gotchu\addin.log` (chỉ ghi thời điểm nạp, lỗi; không có nội dung tài liệu) và gửi kèm khi báo lỗi. |
| Giao diện vẫn là tiếng Việt (hoặc tiếng Anh) dù đã đổi ngôn ngữ | Chưa đóng hẳn Word sau khi đổi trong Thông tin, hoặc registry chưa đổi | Đóng hẳn Word (không chỉ đóng tài liệu) rồi mở lại. Kiểm tra `HKCU\Software\BeSuaIT\Gotchu\Language` là `vi` hoặc `en`; có thể đổi lại trong **Tùy chọn & Xem trước** hoặc mở bộ cài, chọn ngôn ngữ rồi bấm **Cài đặt lại**. |
| Nút **Mở Word** trên bộ cài bị mờ (không bấm được) | Gọt Chữ chưa được cài (hoặc cài chưa xong/bản cài không còn hợp lệ), hoặc bộ cài đang bận cài/gỡ/kiểm tra cập nhật | Bấm **Cài đặt** trước — sau khi cài xong nút **Mở Word** tự sáng và được chọn sẵn. Nếu vẫn mờ, kiểm tra `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x64.dll` và khóa `HKCU\Software\BeSuaIT\Gotchu\InstalledVersion`; cài lại nếu thiếu. |
| Bấm **Mở Word** báo “Không mở được Microsoft Word…” | Không tìm thấy `winword.exe` qua App Paths (HKCU/HKLM) và `winword.exe` không có trong `PATH` (hiếm, vd bản Office portable) | Mở Word từ menu Start hoặc biểu tượng ngoài màn hình; hoặc sửa đường dẫn App Paths `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\Winword.exe`. |
| **Đọc số tiền** báo “(Chưa phải số tiền hợp lệ)” | Chuỗi có chữ/số không hợp lệ, quá 18 chữ số phần nguyên, hoặc quá 2 chữ số sau dấu thập phân | Nhập số đơn giản như `1250000`, `1.250.000`, `1.234,56`, `2.500.000 VNĐ` (ký hiệu tiền tệ và khoảng trắng được bỏ qua). Số thập phân tối đa 2 chữ số sau dấu `.`/`,`. |
| Đọc số tiền ra “nghìn” thay vì “ngàn”, “linh” thay vì “lẻ”, “bốn” thay vì “tư” | Các tùy chọn tương ứng đang tắt (mặc định tắt) | Tích **Đọc “ngàn” thay “nghìn”**, **“lẻ” thay “linh”**, **Đọc 4 là “tư”** trong hộp thoại Đọc số tiền — xem trước đổi ngay. |
| **Trình bày → Căn giữa ô / Căn trên ô** báo “Hãy đặt con trỏ vào một bảng…” | Con trỏ đang ở ngoài bảng | Bấm vào một ô trong bảng (hoặc bôi đen bảng) rồi thao tác lại; lệnh áp cho bảng chứa con trỏ/vùng chọn. |
| **Trình bày → Tô vàng chỗ trống** không thấy chỗ nào / tô nhầm | Chỗ trống không dùng `...` (ba dấu chấm) hoặc `…`, hoặc nằm trong footnote/endnote/hộp chữ/header-footer (chỉ xử lý bài chính) | Dùng đúng `...` hoặc ký tự `…` (U+2026) trong bài chính; bấm xác nhận để tô vàng, `Ctrl+Z` để hoàn tác. |
| Ribbon hiện icon khác lạ / không thấy icon của Gọt Chữ | Icon dùng `imageMso` gốc của Word; bộ biểu tượng khác nhau giữa các phiên bản Word | Bình thường — nút vẫn hoạt động; trên Word 2007–365 cùng một `imageMso` có thể vẽ khác nhau đôi chút. |
| Sau khi cập nhật mã nguồn, hành vi vẫn như cũ | DLL cũ còn trong `%LOCALAPPDATA%\Gotchu` do Word đang chạy lúc cài | Đóng hẳn Word (kiểm tra Task Manager không còn `WINWORD.EXE`), chạy lại bộ cài hoặc `install.ps1`, mở lại Word. |
| **Gọt hàng loạt** báo `✗ … Tệp đang được mở trong Word` | Tệp đang mở trong chính phiên Word đang chạy lệnh (kể cả bản sao `-gotchu.docx`) | Đóng tệp đó trong Word rồi bấm **Gọt hàng loạt** lại; hoặc tạm bỏ tệp khỏi danh sách (bấm **Xóa hết** rồi thêm lại các tệp khác). |
| **Gọt hàng loạt** báo `✗ … Không phải tệp .docx hợp lệ (hoặc tệp đã đặt mật khẩu / bị mã hóa)` | Tệp hỏng, không phải gói ZIP/OOXML thật, hoặc tệp `.docx` đã đặt mật khẩu/mã hóa | Mở thử tệp trong Word để kiểm tra; bỏ mật khẩu (nếu có) hoặc tải lại tệp gốc rồi thêm lại. |
| **Gọt hàng loạt** báo `✗ … Tệp chỉ đọc — không thể ghi đè` | Chế độ **Ghi đè** nhưng tệp (hoặc thuộc tính tệp) đang chỉ đọc, hoặc thư mục không cho ghi | Bỏ thuộc tính chỉ đọc (chuột phải tệp → Properties → bỏ Read-only), chép tệp sang thư mục ghi được, hoặc chọn **Lưu bản sao cạnh tệp gốc**. |
| **Gọt hàng loạt** báo `Tệp đang được chương trình khác sử dụng` / `Không có quyền đọc tệp` | Tệp đang bị ứng dụng khác khóa (OneDrive đang đồng bộ, trình đọc PDF, antivirus…) hoặc thiếu quyền đọc | Đóng ứng dụng đang giữ tệp, chờ đồng bộ xong, kiểm tra quyền truy cập thư mục rồi thử lại. |
| Bấm **Thêm thư mục…** báo “Không tìm thấy tệp .docx nào trong thư mục đã chọn.” | Thư mục không có `.docx` ở lớp ngoài (và chưa bật **Gồm cả thư mục con**), hoặc chỉ chứa `.doc`, `.docm`, tệp tạm `~$…` | Chọn đúng thư mục chứa tệp `.docx`, hoặc tích **Gồm cả thư mục con khi thêm thư mục** (có thể bấm **Thêm thư mục…** lại; tệp đã có không bị trùng). |
| Gọt hàng loạt báo “Không có việc để làm với chuẩn đã nhận diện…” cho vài tệp | Đã tắt **Sửa ký tự & dấu câu** nhưng chuẩn nhận diện của tệp là Quy định chung (không có thể thức), hoặc đã tắt cả **Áp dụng thể thức** | Bật lại **Sửa ký tự & dấu câu**/**Áp dụng thể thức**, hoặc ép chuẩn Hành chính/APA cho các tệp cần áp thể thức. |
| Tệp không đổi có được tạo bản sao/ghi đè không? | Thiết kế cố ý: tệp không có thay đổi được bỏ qua để không tạo bản sao/ghi đè thừa | Báo cáo ghi `• … (không có thay đổi — bỏ qua)` và vẫn tính vào số tệp “thành công”. Nếu muốn có bản sao y nguyên, hãy sao chép thủ công. |
| Gọt hàng loạt chạy lâu, giao diện Word tạm không phản hồi | Các tệp được mở/Gọt/lưu tuần tự trên luồng Word; mỗi tệp vài giây tùy kích thước/tệp nhiều hình | Chờ dòng trạng thái `Đang xử lý i/N: …` chạy hết và báo `Xong: N tệp — X thành công, Y lỗi.`; không đóng Word/hộp thoại giữa chừng. Với thư mục lớn, chia nhỏ theo nhóm tệp. |
| Báo lỗi `Giá trị ở mục “Rộng (cm)” không hợp lệ…` / `Lề quá lớn so với khổ giấy…` / `Hãy nhập tên phông chữ…` | Giá trị Thể thức riêng sai định dạng hoặc ngoài khoảng; tổng lề vượt khổ giấy; phông để trống | Sửa đúng ô được thông báo: rộng/cao 5–60 cm, lề 0–10 cm, cỡ chữ 6–72 pt, giãn dòng 0,8–5,0 lần, thụt dòng −5…5 cm, khoảng cách đoạn 0–100 pt; chừa ít nhất 1 cm nội dung theo cả hai chiều; nhập tên phông. Số thập phân dùng dấu chấm hoặc phẩy đều được. |
| Thể thức riêng không thêm số trang | Vùng đích (đầu hoặc chân trang) đang có nội dung, tài liệu nhiều section, hoặc đang chọn **Không đánh số trang** | Đọc mục **GHI CHÚ** trong Kết quả (thông báo `Vùng đầu/chân trang dành cho số trang đang có nội dung…`); bật **Chèn thêm số trang (giữ nội dung cũ)** để chỉ chèn thêm số trang mà vẫn giữ nội dung cũ, hoặc xoá nội dung vùng đó rồi Áp dụng lại, hoặc chọn vị trí số trang khác. Tài liệu nhiều section chỉ được áp khổ giấy/lề, không tự thêm số trang. |
| Đoạn tiêu đề trong Thể thức riêng bị canh theo lề thân bài | Đoạn đó chưa được canh giữa (chỉ đoạn có thuộc tính canh giữa sẵn mới được giữ canh giữa, không thụt dòng) | Canh giữa đoạn tiêu đề trong Word trước (hoặc đặt canh lề Giữa nếu muốn cả tài liệu canh giữa) rồi Áp dụng lại. |
| Thể thức riêng không đổi phông/cỡ của bảng, footnote, hộp chữ | Thiết kế cố ý: Thể thức riêng chỉ áp cho đoạn cấp thân bài (bỏ qua đoạn trong bảng và đoạn tô vàng/bookmark); footnote/endnote/hộp chữ chỉ được sửa ký tự | Định dạng bảng/chú thích/hộp chữ thủ công nếu cần; muốn bỏ qua đoạn nào trong thân bài, tô vàng hoặc đặt bookmark `gotchu_skip`. |
| Đã chọn preset “Đại học X” nhưng Gọt hàng loạt dùng thể thức khác | Gọt hàng loạt dùng `Thể thức riêng` của **thiết lập hiện tại**, không tự chọn preset đã lưu | Chọn preset “Đại học X” trong **Tùy chọn & Xem trước** (hoặc menu **Áp dụng preset**, hoặc **Lưu làm mặc định**) trước khi mở **Gọt hàng loạt**, rồi chọn chuẩn `Thể thức riêng (tùy chỉnh)` trong hộp thoại Gọt hàng loạt. |
| Preset Thể thức riêng không có trong menu **Áp dụng preset** | Preset chưa được lưu (bấm Hủy trước khi đóng?) hoặc tệp `presets.txt` không ghi được | Bấm **Lưu thành preset…** và đóng hộp thoại (kể cả **Đóng**) để ghi tệp; kiểm tra `%LOCALAPPDATA%\Gotchu\presets.txt` có `[preset]` + `name=…` + `standard=custom`; khởi động lại Word. |
| Trợ lý APA 7 báo `Hãy nhập tiêu đề bài/đề tài.` / `Hãy nhập tên tác giả.` | Ô tiêu đề hoặc tác giả đang trống | Nhập tối thiểu tiêu đề và tác giả (các ô đơn vị/môn học/giảng viên/ngày có thể để trống — dòng đó sẽ không được chèn). |
| Trang bìa không thêm số trang dù đã bấm Tạo trang bìa | Tài liệu có nhiều section hoặc header chính đang có nội dung — Gọt Chữ không tự thêm số trang để tránh ghi đè/trùng | Đọc lưu ý ở dòng trạng thái; xoá nội dung header (nếu phù hợp) hoặc tự thêm số trang; `Ctrl+Z` để hoàn tác trang bìa. |
| Trang bìa bị nhân đôi / nội dung cũ không sang trang | Đã bấm Tạo trang bìa nhiều lần, hoặc nội dung cũ trước đó đã có ngắt trang | `Ctrl+Z` một lần để bỏ lần chèn gần nhất (mỗi lần Tạo trang bìa là một `UndoRecord`); trang bìa luôn chèn vào đầu tài liệu và đặt ngắt trang trước đoạn nội dung cũ đầu tiên. |
| Danh sách gợi ý Heading thiếu tiêu đề / gợi ý nhầm dòng in đậm | Gợi ý dựa trên tín hiệu hình thức/từ khóa; dòng có dấu chấm cuối, gạch đầu dòng, dài >120 ký tự hoặc >18 từ bị bỏ qua; dòng in đậm/canh giữa không phải tiêu đề có thể bị gợi ý | Chọn dòng không phải tiêu đề → đặt **Bỏ qua (không đổi)**; với tiêu đề chưa được gợi ý, bạn vẫn có thể in đậm/canh giữa hoặc thêm số thứ tự rồi bấm **Quét lại gợi ý**. Cấp 4–5 sẽ tự thêm dấu chấm cuối và thụt 1,27 cm; cấp 4–5 theo APA là tiêu đề chạy cùng dòng nên bạn tự gõ tiếp nội dung sau dấu chấm. |
| Báo cáo kiểm tra danh mục không tìm thấy trích dẫn hoặc báo thiếu/sai | Cách ghi trích dẫn ngoài mẫu (vd. “theo nghiên cứu năm 2020 của Smith”, trích dẫn số `[1]`), tên tổ chức viết tắt, `(Smith 2020)` thiếu dấu phẩy, danh mục không nằm sau mục “Tài liệu tham khảo”/“References”, hoặc mỗi mục trải nhiều đoạn | Đây là công cụ heuristic **chỉ báo cáo**: đọc mục **GHI CHÚ & GIỚI HẠN** trong báo cáo, tự đối chiếu thủ công các trường hợp đặc biệt và tự sửa trong Word. Cấu trúc đúng: tiêu đề mục tham khảo (Tài liệu tham khảo / References / …) + mỗi mục một đoạn, đến Phụ lục/Appendix nếu có; trích dẫn dạng `(Tác giả, năm)` hoặc `Tác giả (năm)`. |
| Báo cáo kiểm tra báo “Chưa đúng thứ tự ABC” dù tôi đã sắp xếp | Thứ tự ABC bỏ dấu tiếng Việt, không phân biệt hoa/thường, xếp theo họ/tên tác giả đầu tiên (phần trước dấu phẩy), cùng tác giả theo năm tăng dần | Xem danh sách **thứ tự đề xuất** trong báo cáo; công cụ không tự sửa — hãy tự sắp xếp lại trong Word theo danh sách đó. |
| Sao chép báo cáo Trợ lý APA 7 không thấy gì | Chưa bấm **Kiểm tra danh mục & trích dẫn** (nút Sao chép tắt), hoặc clipboard bị ứng dụng khác giữ | Bấm **Kiểm tra danh mục & trích dẫn** trước rồi bấm **Sao chép báo cáo**; kiểm tra thông báo “Đã sao chép báo cáo vào clipboard.” |

## 5. Quyền riêng tư & bảo mật

- Add-in chạy hoàn toàn trong tiến trình Word trên máy bạn; **không có backend, không telemetry, không gửi nội dung tài liệu ra ngoài**.
- **Tài liệu PDF offline** (`Quy tắc & giới hạn`, `Hướng dẫn sử dụng`) được đọc từ tài nguyên nhúng trong DLL, ghi ra `%LOCALAPPDATA%\Gotchu\docs` rồi mở bằng trình xem PDF mặc định — **không truy cập mạng**.
- **Kiểm tra cập nhật tự động (từ 3.0.0):** khi bật `AutoUpdateCheck` (mặc định bật), add-in gọi HTTPS `GET https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` bằng WinHTTP, tối đa một lần mỗi 24 giờ; yêu cầu chỉ gồm `User-Agent: Gotchu/<phiên bản>`, `Accept` và `X-GitHub-Api-Version`, **không gửi tài liệu hay dữ liệu cá nhân**. Có thể tắt trong **Kiểm tra cập nhật…**.
- **Báo lỗi / đề xuất:** không có dữ liệu nào được gửi đi trước khi bạn bấm **Submit new issue** trên trang GitHub; hộp thoại chỉ mở trình duyệt với URL `github.com/BeSuaIT/gotchu/issues/new?...` chứa nội dung bạn nhập. Ảnh đính kèm không được tải lên từ add-in — chỉ được sao chép vào clipboard để bạn tự dán vào trang GitHub.
- **Bộ cài** có kết nối mạng: kiểm tra bản phát hành mới nhất trên GitHub API và (nếu có bản mới) tải bộ cài mới cùng tệp `.sha256` từ GitHub Releases (hoặc từ URL trong biến môi trường `GOTCHU_UPDATE_FEED`) qua WinHTTP, hoặc qua TLS nội bộ (mbedTLS + bộ CA gốc nhúng sẵn) khi WinHTTP lỗi. Bộ cài không gửi dữ liệu tài liệu; yêu cầu chỉ gồm `User-Agent` và header HTTP thông thường.
- Bộ cài và add-in không dùng .NET Framework, không tải DLL phụ từ mạng, không dùng `eval`/script động. Helper cập nhật chỉ là bản sao tạm của chính bộ cài, chạy ẩn để chờ/xóa tệp cũ/mở tệp mới.
- Log `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi thời điểm nạp/ngắt add-in và thông báo lỗi kỹ thuật; **không ghi văn bản tài liệu**.
- `%LOCALAPPDATA%\Gotchu\protected-terms.txt` chỉ chứa danh sách từ/cụm do chính bạn nhập vào Từ điển bảo vệ (và ghi chú `#` nếu bạn tự thêm); tệp nằm trên máy, không được gửi đi đâu. Gỡ cài đặt sẽ xoá tệp này.
- `%LOCALAPPDATA%\Gotchu\presets.txt` chỉ chứa thiết lập mặc định và các preset do chính bạn đặt tên (chuẩn, phạm vi, bật/tắt quy tắc — không chứa nội dung tài liệu); tệp nằm trên máy, không được gửi đi đâu. Gỡ cài đặt sẽ xoá tệp này.
- Khi báo lỗi trên GitHub Issues, hãy xóa thông tin cá nhân, bí mật công vụ và nội dung nhạy cảm khỏi văn bản mẫu (kể cả email liên hệ nếu không muốn công khai).
- `%LOCALAPPDATA%\Gotchu\docs\*.pdf` chỉ là bản PDF trích từ tài nguyên nhúng của DLL, không chứa nội dung tài liệu của bạn; gỡ cài đặt sẽ xóa cả thư mục này.

## 6. Ghi chú cho nhà phát triển

- Kiến trúc và luồng dữ liệu: [KIEN-TRUC.md](KIEN-TRUC.md).
- Quy tắc và giới hạn: [QUY-TAC.md](QUY-TAC.md) (cũng là PDF nhúng `quy-tac.pdf`).
- Hướng dẫn sử dụng đầy đủ: [HUONG-DAN-SU-DUNG.md](HUONG-DAN-SU-DUNG.md) (cũng là PDF nhúng `huong-dan-su-dung.pdf`).
- Mã nguồn native nằm trong `src\native\`:
  - `core\` — logic thuần C++ (không phụ thuộc Word): `normalizer.cpp`, `diff.cpp`, `detector.cpp`, `format_planner.cpp`, `presets.cpp`, `apa.cpp` (gợi ý Heading + kiểm tra danh mục/trích dẫn), `text_util.h`.
  - `addin\` — COM Add-in: `addin.cpp` (COM object + ribbon callbacks gồm `GetPresetMenu` cho menu động; ghi nhớ `TrackChanges`, `Language`, đọc/ghi `protected-terms.txt` & `presets.txt`; chạy `runProfile` theo mặc định/preset + ưu tiên chuẩn đã nhớ trong tài liệu; mở PDF nhúng; `showBatch` mở dialog Gọt hàng loạt; `showApaAssistant` mở Trợ lý APA 7; `showUpdateDialogFromRibbon`, `showReportFromRibbon`), `addin_update.cpp/.h` (kiểm tra cập nhật tự động WinHTTP tối đa 1 lần/24 giờ + hộp thoại `IDD_UPDATE`), `report.cpp/.h` (hộp thoại `IDD_REPORT`: validate, dựng URL GitHub Issues, sao chép ảnh CF_DIB/PNG vào clipboard), `batch.cpp` (dialog Gọt hàng loạt: chọn tệp/thư mục, thiết lập, kiểm tra trước, mở/Gọt/lưu/đóng từng tệp qua `wd::readSnapshot`/`wd::apply`, ghi nhớ chuẩn, báo cáo từng tệp), `apa_assistant.cpp` (dialog Trợ lý APA 7: tạo trang bìa, gán Heading 1–5, kiểm tra danh mục tham khảo — chỉ báo cáo), `word_adapter.cpp` (late-bound Word Object Model; kiểm tra revision chưa duyệt; bật/khôi phục `TrackRevisions`/`TrackFormatting` khi ghi; nhận diện đoạn tô vàng / bookmark `gotchu_skip` và đánh dấu bỏ qua; story mở rộng footnote/endnote/hộp chữ/header-footer; thêm số trang không xóa nội dung cũ (`addPageNumberWhenHeaderNotEmpty`); document variable `GotchuStandard`; đọc thêm `isItalic` và cờ `ignorePendingRevisions`), `dialogs.cpp` (dialog Kết quả, Tùy chọn & Xem trước với thanh preset + quản lý preset + xuất/nhập `.gotchu` + chọn ngôn ngữ + tab Thể thức riêng, dialog đặt tên preset), `localization.cpp` (chuỗi vi/en, gồm `batch.*`, `options.custom.*`, `custom.summary.*`, `apa.*`, `apa.report.*`, `update.*`, `report.*`, `docs.*`), `dispatch.cpp` (IDispatch helper), `log.cpp`, `resources\` (ribbon XML, icon), `addin.rc` (gồm `IDD_BATCH`, `IDD_APA`, `IDD_UPDATE`, `IDD_REPORT`, `IDR_PDF_RULES`, `IDR_PDF_GUIDE`), `addin.def`.
  - `core\normalizer.cpp` — V01–V05/APA + Từ điển bảo vệ (che vùng khớp bằng ký tự Private Use rồi khôi phục nguyên văn) + đọc/ghi danh sách từ điển; `core\format_planner.cpp` bỏ qua đoạn `skipped` (không tạo style, không tính vào counts); `core\presets.h/.cpp` — `Profile` (gồm `addPageNumberWhenHeaderNotEmpty`), `PresetStore`, `parsePresetStore`, `serializePresetStore`, `factoryProfile`; `core\apa.h/.cpp` — `suggestApaHeadings`, `checkApaReferences`, `apaSortKey`, `isApaReferenceHeading`.
  - `setup\` — bộ cài native: `setup_ui.cpp` (giao diện + luồng cập nhật + xử lý `/silent`, `/lang=`, `/uninstall`), `installer.cpp` (cài/gỡ registry 2 view), `update.cpp` (WinHTTP + JSON + SHA-256 + helper thay thế), `tls_client.cpp` (HTTPS dự phòng bằng mbedTLS + CA nhúng), `setup_strings.cpp`, `setup.rc`, `setup.manifest`, `resources\cacert.pem`.
  - `assets\docs\quy-tac.pdf`, `huong-dan-su-dung.pdf` — PDF offline nhúng vào DLL; dựng lại bằng `python scripts\build_pdf_docs.py` (Edge headless + CSS) từ `docs\QUY-TAC.md` và `docs\HUONG-DAN-SU-DUNG.md`.
  - `scripts\install.ps1`, `scripts\uninstall.ps1`, `scripts\package.ps1`, `scripts\build_pdf_docs.py` — đóng gói, cài dự phòng, tạo PDF offline.
  - `third_party\mbedtls\` — mbedTLS 2.28.8 (giấy phép Apache-2.0/GPL-2.0-or-later, dùng Apache-2.0) cho TLS nội bộ của bộ cài; không liên quan add-in.
  - `common\` — tiện ích dùng chung (`util.cpp`, `ui.cpp`).
  - `tests\tests.cpp` — 60 kiểm thử lõi native (gồm Thể thức riêng, Trợ lý APA 7 và tùy chọn chèn thêm số trang khi đầu/chân trang đã có nội dung).
  - `version.h` — phiên bản dùng chung.
- Khi thêm tệp `.cpp` mới trong `core\`, `addin\` hoặc `setup\`, cập nhật danh sách nguồn trong `scripts\build.ps1` / `scripts\build-setup.ps1`.
- Khi sửa `ribbon.xml` / `ribbon.en.xml` (đặt trong `src\native\addin\resources\`), giữ namespace `http://schemas.microsoft.com/office/2006/01/customui` và cơ chế `loadImage="LoadImage"` + `image="icon-32.png"` để tương thích **cả Word 2007 lẫn 2010–365**; giữ đúng tên callback trong `addin.cpp` (`OnRibbonLoaded`, `GetPressed`, `LoadImage`, `OnAction`, `OnToggle`) và giữ nguyên `id` giữa hai ngôn ngữ.
- Khi sửa giao diện Win32: kiểm tra ở cả hai ngôn ngữ và không để chữ bị cắt; các dialog dùng toạ độ pixel 96 DPI và tự scale theo DPI hệ thống.
- Khi sửa bộ cài: nhớ ghi/xóa registry ở **cả hai view** (64-bit và 32-bit) trên Windows 64-bit; xem mục 2.4. Bộ cài được biên dịch 32-bit để chạy trên cả Windows 32-bit và 64-bit, dùng `KEY_WOW64_64KEY`/`KEY_WOW64_32KEY` để chọn view.
- Khi thử nghiệm, dùng tài liệu nháp và lưu bản sao trước. `Ctrl+Z` sau mỗi lần Gọt phải trả lại nguyên trạng toàn bộ trên Word 2010+.
