# Kiến trúc

## 1. Tổng quan

Gọt Chữ gồm **COM Add-in gốc cho Microsoft Word** viết bằng C# trên .NET Framework 4.8, **bộ cài WinForms một tệp có tự cập nhật** và **skill văn bản độc lập**. Không có task pane, không có Node.js, không có backend; add-in không có dependency runtime ngoài .NET Framework và Office.

```text
┌───────────────────────── Microsoft Word (desktop, Windows x64) ─────────────────────────┐
│  Ribbon: tab Home → nhóm “Gọt Chữ”  +  tab riêng “Gọt Chữ”                             │
│     ▲ customUI XML (nhúng trong DLL, chọn bản vi/en theo ngôn ngữ)                     │
│     │ IRibbonExtensibility.GetCustomUI / callbacks: OnAction, OnToggle, GetPressed,     │
│     │ GetImage, OnRibbonLoaded                                                         │
│  ┌──┴──────────────────────── Gotchu.AddIn.dll (COM, HKCU) ──────────────────────────┐ │
│  │ GotchuAddIn                                                                        │ │
│  │   ├─ IDTExtensibility2 (OnConnection / OnDisconnection)                            │ │
│  │   ├─ ribbon callbacks + trạng thái static (app, ribbon, UseSelection)              │ │
│  │   ├─ ResultForm, OptionsForm (WinForms, dùng chung icon Gọt Chữ)                   │ │
│  │   ├─ Localization (chuỗi giao diện vi/en) · RibbonResources · UiHelpers · Log     │ │
│  │   └─ WordAdapter ──► Word Object Model (late binding, dynamic)                     │ │
│  │          │                                                                         │ │
│  │          └─► Gotchu.Core (thuần C#, không phụ thuộc Word)                          │ │
│  │                Normalizer · Diff · Detector · FormatPlanner · Models               │ │
│  └────────────────────────────────────────────────────────────────────────────────────┘ │
│                                   │ đọc/ghi tài liệu đang mở                            │
│                                   ▼                                                     │
│                         ActiveDocument (body, bảng, section, header)                   │
└─────────────────────────────────────────────────────────────────────────────────────────┘

Gotchu-Setup-<version>.exe (WinForms, một tệp, nhúng Gotchu.AddIn.dll)
  ├─ SetupForm        : chọn ngôn ngữ vi/en, trạng thái Word/phiên bản, Cài đặt / Gỡ cài đặt / Đóng
  ├─ InstallerEngine  : ghi DLL vào %LOCALAPPDATA%\Gotchu + registry HKCU; kiểm tra Word đang chạy / Office x86
  ├─ UpdateService    : gọi GitHub Releases API, tải bản mới cùng thư mục, xác minh SHA-256, thay thế & thoát
  └─ SetupStrings     : chuỗi giao diện bộ cài vi/en
```

- **Đăng ký:** bộ cài (`InstallerEngine.Install`) hoặc `install.ps1` sao chép DLL vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll`, ghi COM registration (mscoree.dll, CodeBase, Class=`Gotchu.AddIn.GotchuAddIn`) và khóa `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` với `LoadBehavior=3`, kèm `HKCU\Software\BeSuaIT\Gotchu` (`Language`, `InstalledVersion`). Không cần quyền Admin, không đụng `HKLM`.
- **Ribbon:** `GetCustomUI` trả về `ribbon.xml` (tiếng Việt) hoặc `ribbon.en.xml` (tiếng Anh) tùy `HKCU\Software\BeSuaIT\Gotchu\Language` (fallback `CurrentUICulture`, override bằng biến môi trường `GOTCHU_LANG`); cả hai khai báo một nhóm trên `TabHome` và một tab riêng `tabGotchu` với cùng `id`/callback. Ảnh nút lấy từ `GetImage` (icon PNG nhúng, chuyển thành `stdole.IPictureDisp`); cửa sổ WinForms dùng `icon.ico` nhúng.
- **Phiên bản:** `src\SharedInfo.cs` chứa `AssemblyVersion`/`AssemblyFileVersion`/`AssemblyInformationalVersion` dùng chung cho add-in và bộ cài; scripts build/package/install đọc từ đây.
- **Skill văn bản:** `skill/` chỉ gồm Markdown, không được add-in gọi lúc chạy; là sản phẩm song song cho trí tuệ nhân tạo soạn/rà văn bản.

## 2. Các module

| Tệp | Vai trò | Phụ thuộc |
| --- | --- | --- |
| `src/SharedInfo.cs` | Phiên bản assembly dùng chung (AddIn + Setup). | Không |
| `src/Gotchu.Core/Models.cs` | `StandardId`, `Counts`, `Hunk`, `ParagraphStyle`, `PageLayoutSpec` (A4/lề/cỡ chữ/số trang), `LayoutPlan`, `DetectionResult`, `Labels`. | Không |
| `src/Gotchu.Core/Normalizer.cs` | V01–V05 và quy tắc APA: gạch dài, nháy cong (máy trạng thái), `&` → “và”, bỏ phẩy trước “và”, khoảng số en dash. `NormalizeText`, `NormalizeBlock`. | Không |
| `src/Gotchu.Core/Diff.cs` | Myers diff theo ký tự (cắt tiền tố/hậu tố chung trước) → `List<Hunk>`. | Không |
| `src/Gotchu.Core/Detector.cs` | Nhận diện heuristic `General` / `Admin` / `Apa` theo điểm tín hiệu; `FoldVietnamese`. | Không |
| `src/Gotchu.Core/FormatPlanner.cs` | `PlanAdmin`, `PlanApa`, `MatchKey`, `CleanText`: biến danh sách đoạn thành danh sách `ParagraphStyle` + thống kê + ghi chú. | `Models`, `Detector` |
| `src/Gotchu.AddIn/AddIn.cs` | COM Add-in: `IDTExtensibility2`, `IRibbonExtensibility`, callbacks ribbon, điều phối `RunQuick` / `RunPreset` / `ShowOptions` / `OpenUrl`. | PIAs Office, WinForms |
| `src/Gotchu.AddIn/WordAdapter.cs` | Đọc snapshot tài liệu; lập kế hoạch; kiểm tra toạ độ; ghi trong `UndoRecord`; định dạng đoạn, trang, header số trang. | PIAs, `Gotchu.Core` |
| `src/Gotchu.AddIn/ResultForm.cs` | Hộp thoại kết quả (RichTextBox + tóm tắt + footer hoàn tác). | WinForms |
| `src/Gotchu.AddIn/OptionsForm.cs` | Hộp thoại Tùy chọn & Xem trước (chuẩn, phạm vi, quy tắc, preview, Áp dụng). | WinForms, `WordAdapter` (chỉ đọc) |
| `src/Gotchu.AddIn/Localization.cs` | Bảng chuỗi vi/en cho add-in; `T`/`F`, nhãn chuẩn/phạm vi/kiểu khối, lý do nhận diện, đọc ngôn ngữ từ registry. | — |
| `src/Gotchu.AddIn/RibbonResources.cs`, `UiHelpers.cs`, `Log.cs`, `AssemblyInfo.cs` | Nạp resource nhúng (ribbon theo ngôn ngữ, PNG, icon), chuyển ảnh sang IPictureDisp, owner window / MessageBox, log chẩn đoán, metadata COM. | — |
| `src/Gotchu.AddIn/Resources/` | `ribbon.xml`, `ribbon.en.xml`, `icon-16/32/64.png`, `icon.ico` (nhúng làm resource). | — |
| `src/Gotchu.Tests/Program.cs` | Bộ kiểm thử C# chạy bằng exe, không cần framework test ngoài. | `Gotchu.Core` |
| `src/Gotchu.Setup/Program.cs` | Điểm vào của bộ cài WinForms. | WinForms |
| `src/Gotchu.Setup/SetupForm.cs` | Giao diện bộ cài: chọn ngôn ngữ, thông tin phiên bản/Word/trạng thái cài đặt, Cài đặt / Gỡ cài đặt, khu vực cập nhật + progress bar. | `InstallerEngine`, `UpdateService`, `SetupStrings` |
| `src/Gotchu.Setup/InstallerEngine.cs` | Cài/gỡ per-user: payload DLL nhúng → `%LOCALAPPDATA%\Gotchu`, registry COM + Add-in + `HKCU\Software\BeSuaIT\Gotchu`; phát hiện Word đang chạy và Office x86. | `Microsoft.Win32` |
| `src/Gotchu.Setup/UpdateService.cs` | Đọc JSON GitHub Releases API, so sánh phiên bản, chọn asset `Gotchu-Setup-*.exe`, tải về cùng thư mục, xác minh SHA-256, chạy helper PowerShell ẩn để xóa bản cũ và mở bản mới. | `HttpClient`, `WebClient`, `JavaScriptSerializer`, `PowerShell` |
| `src/Gotchu.Setup/SetupStrings.cs` | Chuỗi giao diện bộ cài vi/en. | — |
| `scripts/build.ps1` | Biên dịch bằng `csc.exe` (.NET Framework 4.x), tìm PIAs Office, nhúng resource. | — |
| `scripts/build-setup.ps1` | Build add-in (nếu cần) rồi biên dịch `Gotchu-Setup-<version>.exe` (nhúng DLL + icon) và tạo `.sha256`. | — |
| `scripts/test.ps1` | Chạy `dist\Gotchu.Tests.exe`. | — |
| `scripts/install.ps1` / `uninstall.ps1` | Cài/gỡ COM Add-in trong HKCU (script dự phòng). | — |
| `scripts/package.ps1` | Đóng gói zip phát hành (kèm `Gotchu-Setup-<version>.exe` + `.sha256`). | — |

## 3. Luồng xử lý

### 3.1. Nạp add-in và ribbon

1. Word khởi động, đọc `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` (`LoadBehavior = 3`), tạo COM object `Gotchu.WordAddIn` qua `mscoree.dll` + `CodeBase`.
2. Word gọi `IDTExtensibility2.OnConnection(Application, …)`. `AddIn.cs` lưu `app` (static), xác định ngôn ngữ giao diện (`Localization.ApplyFromRegistry`) và ghi log.
3. Word gọi `IRibbonExtensibility.GetCustomUI(ribbonID)` → trả `ribbon.xml` hoặc `ribbon.en.xml`; sau đó gọi `OnRibbonLoaded(IRibbonUI)` để lưu ribbon (static).
4. Khi ribbon vẽ nút: `GetImage(control)` trả icon theo kích thước; `GetPressed(control)` trả trạng thái nút **Chỉ vùng chọn**.
5. Word có thể tạo nhiều instance COM của lớp add-in cho các callback khác nhau; vì vậy `app`, `ribbon`, `UseSelection` đều là **static** để mọi callback chia sẻ cùng trạng thái.

### 3.2. Ngôn ngữ giao diện

- Thứ tự ưu tiên: biến môi trường `GOTCHU_LANG` (`vi`/`en`, dùng để thử nghiệm) → `HKCU\Software\BeSuaIT\Gotchu\Language` → `CurrentUICulture` (tiếng Việt nếu Windows dùng tiếng Việt, còn lại tiếng Anh).
- Cùng một ngôn ngữ được dùng cho ribbon XML và toàn bộ chuỗi trong hộp thoại Kết quả, Tùy chọn, thông báo lỗi/trạng thái.
- Bộ cài chọn ngôn ngữ trước khi cài và ghi vào registry; khi chạy lại bộ cài, ngôn ngữ đã lưu được chọn sẵn.

### 3.3. Các nút ribbon

| Nút | Callback | Hành vi |
| --- | --- | --- |
| `btnQuick`, `btnHomeQuick` | `OnAction` → `RunQuick` | Đọc snapshot (chỉ đọc) → `Detector.Detect` → `WordAdapter.Apply` với `resolved`, text=true, layout=(resolved ≠ General) → `ResultForm`. |
| `btnGeneral` / `btnAdmin` / `btnApa` | `OnAction` → `RunPreset` | `WordAdapter.Apply` với chuẩn cố định; text=true; layout=true cho Admin/Apa, false cho General → `ResultForm`. |
| `btnToggleSelection`, `btnHomeSelection` | `OnToggle(control, pressed)` | Gán `UseSelection = pressed`; `IRibbonUI.Invalidate()` để đồng bộ hai nút toggle; cập nhật `Application.StatusBar`. |
| `btnOptions`, `btnHomeOptions` | `OnAction` → `ShowOptions` | Mở `OptionsForm` (modal, chỉ đọc Word). Nếu người dùng bấm Áp dụng: cập nhật `UseSelection` theo phạm vi đã chọn, gọi `WordAdapter.Apply` với lựa chọn trong hộp thoại → `ResultForm`. |
| `btnRules`, `btnGuide`, `btnIssues` | `OnAction` → `OpenUrl` | Mở URL GitHub bằng trình duyệt mặc định. |

### 3.4. `WordAdapter.Apply` — đọc trước, kiểm tra, ghi sau

1. `ReadSnapshot(app, useSelection, includeLayoutInfo)`:
   - Kiểm tra có tài liệu; nếu dùng vùng chọn: `Selection.StoryType` phải là `wdMainTextStory` (1), `Selection.Type` không phải `wdSelectionIP` (1) và văn bản không rỗng.
   - Duyệt `doc.Paragraphs` hoặc `Selection.Paragraphs`; mỗi đoạn lấy `Range.Text` (bỏ `\r`, `\n`, `\a`, `\u0007` ở cuối), `Range.Start` (toạ độ ký tự tuyệt đối trong story), `Range.Information(wdWithInTable=12)`, `Format.Alignment`, `Range.Font.Bold`.
   - Lưu `ParagraphSnapshot` và văn bản ghép `Text` (các đoạn nối bằng `\n`) cho nhận diện / preview.
2. Lập kế hoạch văn bản: `Normalizer.NormalizeText` từng đoạn; nếu khác thì `Diff.Hunk`; cộng `Counts`. Đồng thời tạo `ParagraphInfo` (văn bản đã chuẩn hóa nếu bật text rules) cho `FormatPlanner`.
3. **Kiểm tra toạ độ (fail-closed):** với từng hunk, tạo `doc.Range(p.Start + hunk.Start, p.Start + hunk.End)` và yêu cầu `Range.Text` bằng đúng chuỗi cũ. Lệch → ném lỗi trước khi ghi.
4. Lập kế hoạch thể thức: `PlanAdmin` hoặc `PlanApa`.
5. Quyết định trang/header trước khi ghi:
   - Chỉ khi phạm vi toàn tài liệu và chuẩn Admin/Apa.
   - Đếm section; nếu đúng 1 section và muốn số trang: kiểm tra `Range.Text` của 4 body header/footer (primary + first page) đều trắng. Có nội dung → ghi chú giữ nguyên. Nhiều section → ghi chú giữ nguyên header/footer.
6. **Ghi trong một `UndoRecord`:**
   - `app.UndoRecord.StartCustomRecord("Gọt Chữ")`; tạm tắt `ScreenUpdating`.
   - Văn bản: duyệt đoạn từ cuối về đầu, hunk từ cuối về đầu; `Range.Text = newText` hoặc `Range.Delete()` nếu rỗng.
   - Thể thức: đặt phông nền `Content.Font` (hoặc `Selection.Range.Font`), rồi đọc lại `doc.Paragraphs` / `Selection.Paragraphs` và áp `ParagraphStyle` cho từng đoạn (bỏ qua style `null` của đoạn trong bảng): `Format.Alignment`, `FirstLineIndent`, `LeftIndent`, `RightIndent`, `LineSpacingRule`, `SpaceBefore`, `SpaceAfter`, `Range.Font.Size/Bold/Italic`.
   - Trang: `Section.PageSetup` (PageWidth, PageHeight, 4 lề, HeaderDistance, FooterDistance) cho mọi section.
   - Header (nếu đủ điều kiện): `DifferentFirstPageHeaderFooter = -1/0`; thêm field `wdFieldPage` (33) vào primary header; định dạng paragraph header (canh giữa/phải, Times New Roman 13/12, đơn dòng, không thụt).
   - `EndCustomRecord()`; bật lại `ScreenUpdating`; trả `ApplySummary` (kèm `UndoGrouped`).
   - Nếu có lỗi giữa chừng: đóng UndoRecord và gọi `app.Undo(1)` một lần để trả lại trạng thái trước đó (khi đã ghi).

### 3.5. Hộp thoại Tùy chọn & Xem trước

- Không sửa tài liệu. Đọc snapshot (kèm thông tin canh lề/in đậm) → nếu chọn Tự động thì `Detector.Detect`.
- Xem trước: `NormalizeBlock` cho văn bản hiển thị + thống kê; `PlanAdmin`/`PlanApa` trên thông tin đoạn thật để đếm khối thể thức dự kiến; hiển thị tối đa 30.000 ký tự đầu.
- Áp dụng: kiểm tra lại phạm vi bằng `ReadSnapshot` (để báo lỗi trước khi đóng hộp thoại), trả kết quả lựa chọn cho `AddIn.ShowOptions`; `ShowOptions` gọi `WordAdapter.Apply` rồi mở `ResultForm`.

### 3.6. Bộ cài & tự cập nhật

- **Cài đặt (`InstallerEngine.Install`):** đọc payload `Gotchu.AddIn.dll` từ manifest resource, ghi vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll`, ghi các khóa COM/Add-in trong `HKCU` và `HKCU\Software\BeSuaIT\Gotchu` (`InstalledVersion`, `Language`). Trước khi cài, `SetupForm` từ chối nếu `WINWORD` đang chạy hoặc phát hiện Office x86 (registry ClickToRun hoặc đường dẫn `WINWORD.EXE`).
- **Gỡ cài đặt (`InstallerEngine.Uninstall`):** xóa cây khóa COM/Add-in, khóa `BeSuaIT\Gotchu` và thư mục `%LOCALAPPDATA%\Gotchu` (bỏ qua lỗi khóa tệp).
- **Kiểm tra cập nhật (`UpdateService.CheckAsync`):** GET tới `GOTCHU_UPDATE_FEED` hoặc mặc định `https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` kèm `User-Agent`; đọc `tag_name` → `Version`; nếu mới hơn phiên bản bộ cài thì chọn asset `.exe` ưu tiên `Gotchu-Setup-<version>.exe` và tìm asset `.sha256` đi kèm.
- **Tải & xác minh:** `DownloadAsync` tải về tệp `.download` cạnh đích rồi đổi tên; đích ưu tiên là **cùng thư mục với bộ cài hiện tại** (tên `Gotchu-Setup-<version-mới>.exe`), fallback `%TEMP%\Gotchu\Updates`. Nếu có `.sha256`, `VerifyChecksumAsync` đối chiếu SHA-256, sai thì xóa tệp và hủy cập nhật.
- **Thay thế & thoát (`LaunchReplacementAndExit`):** mã hóa Base64 một script PowerShell chạy ẩn: chờ 700 ms → vòng lặp xóa tệp bộ cài cũ (tối đa ~20 giây) → `Start-Process` bộ cài mới; sau đó tiến trình hiện tại gọi `Environment.Exit(0)`.
- Khi mở, bộ cài tự kiểm tra cập nhật (lỗi mạng bị bỏ qua); liên kết **Kiểm tra cập nhật** cho phép kiểm tra thủ công và hiển thị thông báo.

## 4. Mô hình dữ liệu

### 4.1. `Counts`

```csharp
class Counts { int Dash, Quote, Ampersand, CommaBeforeVa, PageRange; int Total; }
```

- `General`/`Admin`: dùng `Dash`, `Quote`, `Ampersand`, `CommaBeforeVa`.
- `Apa`: dùng `Quote`, `PageRange`.

### 4.2. `Hunk`

```csharp
class Hunk { int Start, End; string Text; } // thay oldText[Start..End) bằng Text
```

### 4.3. `ParagraphStyle`

```csharp
class ParagraphStyle {
  string Kind;
  PlanAlign? Align;                 // null = giữ canh lề hiện có
  float? FirstLineIndent, LeftIndent, RightIndent;
  int? LineSpacingRule;             // 0 = đơn, 1 = 1,5 dòng, 2 = đôi
  float? SpaceBefore, SpaceAfter;
  FontPlan Font;                    // Size?, Bold?, Italic?
}
```

`null` trong danh sách style nghĩa là bỏ qua đoạn (đoạn trong bảng).

### 4.4. `ApplySummary`

```csharp
class ApplySummary {
  Counts Counts; int ProcessedParagraphs, Replacements, ChangedParagraphs;
  bool TextApplied, LayoutApplied; StandardId? LayoutStandard;
  Dictionary<string,int> LayoutCounts; List<string> Notes; bool UndoGrouped;
}
```

## 5. Tương thích

- Yêu cầu **Word desktop 64-bit trên Windows** (Microsoft 365 / Word 2019/2021). Add-in dùng Word Object Model qua late binding (`dynamic`), không phụ thuộc API set kiểu Office.js.
- PIAs Office (`office.dll`, `Microsoft.Office.Interop.Word.dll`, `Extensibility.dll`, `stdole.dll`) chỉ cần **lúc build**; DLL thành phẩm không chép các PIA này mà dùng bản Office đã cài trên máy người dùng.
- Kiến trúc AnyCPU nhưng installer hiện chỉ đăng ký cho Office 64-bit. Office 32-bit cần bổ sung đăng ký `WOW6432Node` và kiểm thử riêng.
- Bộ cài dùng .NET Framework 4.8 có sẵn trên Windows 10/11 (`System.Windows.Forms`, `System.Web.Extensions` cho JSON, `System.Net.Http`); không cần cài thêm runtime.
- Không hỗ trợ Word trên web, Word cho Mac (không nạp COM Add-in .NET kiểu này).

## 6. Kiểm thử

- **Kiểm thử lõi C#** (`scripts\test.ps1` → 40 test): V01–V05, APA, idempotent, nhận diện, Myers diff (250 cặp ngẫu nhiên + ca biên), kế hoạch thể thức NĐ 30/APA 7, nhãn hiển thị. Không cần Word.
- **Kiểm chứng thủ công trong Word desktop 64-bit (Microsoft 365 trên Windows 11)**:
  - Ribbon (cả tiếng Việt và tiếng Anh): nhóm **Gọt Chữ** trên tab Home và tab **Gọt Chữ** hiển thị; icon tùy chỉnh hiển thị; đổi `Language` = `vi`/`en` trong registry đổi nhãn ribbon, hộp thoại, thanh trạng thái; nút **Chỉ vùng chọn** đổi trạng thái, đồng bộ thanh trạng thái; **Word Options → Add-ins → COM Add-ins → Go…** thấy **Gọt Chữ** đã tích.
  - **Gọt nhanh** trên văn bản hành chính có Quốc hiệu/Tiêu ngữ/Tờ trình/Kính gửi/Nơi nhận + in đậm/nghiêng cục bộ: tự nhận diện NĐ 30; A4 595,3×841,9 pt; lề T/D 56,7 pt, trái 85,1 pt, phải 45,4 pt; Times New Roman 14; giãn dòng 1,5; thụt đầu dòng 28,4 pt; Quốc hiệu 13 đậm, Tiêu ngữ 14 đậm, ngày tháng 14 nghiêng, Số 13, tên loại & trích yếu 14 đậm, Nơi nhận 12 đậm nghiêng + danh sách 11; header primary có field `PAGE`, ẩn trang đầu; `“in đậm”` vẫn in đậm, `“trích lồng”` vẫn nghiêng.
  - **APA 7**: A4, lề 72 pt (2,54 cm), Times New Roman 12, giãn dòng đôi, canh trái, thụt đầu dòng 36 pt; tiêu đề canh giữa/in đậm giữ nguyên; mục Tài liệu tham khảo canh giữa đậm, các mục thụt treo (`FirstLineIndent = -36`, `LeftIndent = 36`); số trang góc trên phải (`DifferentFirstPageHeaderFooter = 0`); `&` được giữ, `45-67` → `45–67`; in đậm/nghiêng cục bộ được giữ.
  - **Quy định chung**: văn bản thường + bảng 2×2: sửa ký tự trong ô bảng, giữ phông bảng (Calibri 11), không đổi trang/lề.
  - **Chỉ vùng chọn**: bật toggle, chọn 1 đoạn → chỉ 1 đoạn được kiểm tra/sửa (4 vị trí), đoạn còn lại giữ nguyên.
  - **Header có sẵn**: giữ nguyên header, không thêm số trang, có ghi chú trong kết quả.
  - **Hoàn tác**: sau khi Gọt admin hoặc APA, `Undo(1)`/`Ctrl+Z` một lần trả lại toàn bộ văn bản gốc, phông gốc, lề/khổ giấy gốc, header trống không field.
  - **Tùy chọn & Xem trước**: icon Gọt Chữ trên tiêu đề cửa sổ; nhận diện đúng, thống kê đúng, hiển thị văn bản sau Gọt, Áp dụng từ hộp thoại hoạt động; nhãn tiếng Việt/tiếng Anh hiển thị đủ, không bị cắt.
  - **Kết quả**: icon Gọt Chữ trên tiêu đề cửa sổ; dòng “Nhấn Ctrl+Z…” / “Press Ctrl+Z…” và ghi chú hoàn tác dài hiển thị đủ trong footer (không bị cắt dòng).
  - **Bộ cài**: chọn ngôn ngữ vi/en đổi toàn bộ giao diện; hiển thị đúng trạng thái Word 64-bit và phiên bản đã cài; cài đặt/gỡ cài đặt ghi/xóa đúng registry + `%LOCALAPPDATA%\Gotchu`; từ chối khi Word đang mở.
  - **Tự cập nhật** (thử bằng feed local qua `GOTCHU_UPDATE_FEED`): thông báo bản mới → tải bộ cài mới vào cùng thư mục → xác minh SHA-256 → bộ cài cũ thoát, tự xóa → mở bộ cài mới.
- **CI** (`ci.yml`): job `test-core` luôn dựng bộ kiểm thử bằng `build.ps1 -CoreOnly` và chạy 40 test (không cần Office). Job `build-addin` thử `build.ps1` + `test.ps1` + `package.ps1` (gồm `build-setup.ps1` → `Gotchu-Setup-<version>.exe`) và upload artifact zip + setup nếu runner có bộ PIAs Office; nếu thiếu, job chỉ đưa cảnh báo và không chặn CI. Runner `windows-latest` công khai không cài sẵn Microsoft Office, nên bản phát hành nên được đóng gói trên máy Windows có Office (hoặc runner tự cài Office/PIAs).

## 7. Bảo mật

- DLL .NET Framework 4.8, không obfuscate, mã nguồn mở; đăng ký per-user trong HKCU; không cần Admin.
- Add-in không có kết nối mạng tự động; chỉ mở trình duyệt theo thao tác người dùng.
- Bộ cài chỉ kết nối mạng để kiểm tra bản phát hành mới nhất trên GitHub API và tải bộ cài mới cùng tệp `.sha256` (nếu bản phát hành có) từ GitHub Releases hoặc `GOTCHU_UPDATE_FEED`; không gửi dữ liệu người dùng.
- Không ghi nội dung tài liệu vào log; log chỉ có sự kiện nạp/ngắt và lỗi kỹ thuật.
- Không dùng `eval`/script động trong add-in; script PowerShell thay thế bộ cài được tạo cục bộ, chỉ chứa lệnh chờ/xóa tệp cũ/mở tệp mới đã tải (mã hóa Base64, chạy ẩn).
- Khi lỗi giữa chừng sau khi đã ghi, add-in cố gắng `Undo(1)` để không để tài liệu ở trạng thái dở dang.
- Bộ cài và DLL chưa được ký số code-signing (trừ khi tự ký); xem `SECURITY.md`.

## 8. Build & phát hành

1. `src\SharedInfo.cs`: đặt phiên bản (ví dụ `1.0.0` / `1.0.0.0`).
2. `scripts\build.ps1`: tìm `csc.exe` .NET Framework 4.x, tìm PIAs Office trong GAC, biên dịch `Gotchu.AddIn.dll` (library, nhúng `ribbon.xml`, `ribbon.en.xml`, 3 icon PNG, `icon.ico`) và `Gotchu.Tests.exe`.
3. `scripts\test.ps1`: chạy kiểm thử lõi.
4. `scripts\build-setup.ps1`: build add-in + biên dịch `dist\Gotchu-Setup-<version>.exe` (winexe, `/win32icon:assets\icon.ico`, nhúng `Gotchu.AddIn.dll` thành resource `Gotchu.Setup.payload.Gotchu.AddIn.dll`) + `dist\Gotchu-Setup-<version>.exe.sha256`.
5. `scripts\package.ps1`: build + tạo `dist\Gotchu-<version>-win-x64.zip` gồm `Gotchu-Setup-<version>.exe`, `.sha256`, DLL, `install.ps1`, `uninstall.ps1`, `HUONG-DAN.txt`, `LICENSE`, `NOTICE.md`.
6. Tạo GitHub Release tag `v<version>`, đính kèm `Gotchu-Setup-<version>.exe`, `Gotchu-Setup-<version>.exe.sha256` (bắt buộc để bộ cài tự cập nhật) và `Gotchu-<version>-win-x64.zip`.
7. Cập nhật `CHANGELOG.md`, `src\SharedInfo.cs` và chạy lại các bước trên khi phát hành phiên bản mới.
