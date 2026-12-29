# Kiến trúc

## 1. Tổng quan

Gọt Chữ 2.3 là bộ công cụ **native C++ / Win32** cho Microsoft Word, gồm:

- **COM Add-in native** (một DLL cho Word 32-bit, một DLL cho Word 64-bit) — không dùng .NET Framework, không dùng Office PIAs;
- **bộ cài native một tệp** `Gotchu-Setup-<version>.exe` (Win32 x86, static CRT) nhúng sẵn cả hai DLL, tự cập nhật qua GitHub Releases;
- **skill văn bản độc lập** trong `skill/` (chỉ Markdown).

Add-in chạy trên **Word 2007–365** (32-bit & 64-bit) và **Windows 7 SP1 trở lên**. Không có .NET, không có runtime ngoài, không có backend.

```text
┌──────────────────────────── Microsoft Word (desktop, 32-bit hoặc 64-bit) ─────────────────────────────┐
│  Ribbon: tab Home → nhóm “Gọt Chữ”  +  tab riêng “Gọt Chữ”                                           │
│     ▲ customUI 2006/01 (tương thích Word 2007–365), chọn bản vi/en theo ngôn ngữ                     │
│     │ IRibbonExtensibility.GetCustomUI + IDispatch callbacks: OnRibbonLoaded, GetPressed,            │
│     │ LoadImage, GetImage, OnAction, OnToggle                                                         │
│  ┌──┴──────────────────── Gotchu.AddIn.x64.dll / .x86.dll (COM in-proc, HKCU) ────────────────────┐  │
│  │ GotchuAddIn (IDTExtensibility2 + IRibbonExtensibility + IDispatch)                            │  │
│  │   ├─ trạng thái dùng chung: Application, IRibbonUI, UseSelection, TrackChanges, Profile, PresetStore │  │
│  │   ├─ WordAdapter (IDispatch late binding) ──► Word Object Model                               │  │
│  │   ├─ Dialogs: Tùy chọn & Xem trước, Kết quả (Win32 dialog, GDI, DPI-aware)                    │  │
│  │   ├─ Localization (chuỗi vi/en), Log (addin.log), icon PNG → IPictureDisp qua GDI+            │  │
│  │   └─ Gotchu Core (C++ thuần): Normalizer · Diff · Detector · FormatPlanner                    │  │
│  └────────────────────────────────────────────────────────────────────────────────────────────────┘  │
│                                   │ đọc/ghi tài liệu đang mở                                           │
│                                   ▼                                                                     │
│                         ActiveDocument (body, bảng, section, header)                                   │
└─────────────────────────────────────────────────────────────────────────────────────────────────────────┘

Gotchu-Setup-<version>.exe (Win32 x86, một tệp, nhúng Gotchu.AddIn.x86.dll + Gotchu.AddIn.x64.dll)
  ├─ Setup UI      : chọn ngôn ngữ vi/en, thông tin Word/phiên bản, Cài đặt / Gỡ cài đặt / Đóng,
  │                  kiểm tra cập nhật (luồng nền) + progress bar
  ├─ Installer     : ghi DLL vào %LOCALAPPDATA%\Gotchu + registry HKCU ở cả view 64-bit và 32-bit
  ├─ Updater       : GitHub Releases API qua WinHTTP (TLS 1.2), tải bản mới cùng thư mục,
  │                  xác minh SHA-256 (BCrypt), helper tạm chờ/xóa bản cũ/mở bản mới
  └─ SetupStrings  : chuỗi giao diện bộ cài vi/en
```

- **Không cần .NET / PIAs:** các interface COM của Office (`IDTExtensibility2`, `IRibbonExtensibility`) được khai báo tối thiểu trong `src/native/addin/com_interfaces.h` với đúng IID và vtable; Word gọi trực tiếp qua COM. Ribbon callbacks được gọi qua `IDispatch::Invoke` (tên hàm trong XML).
- **Hai kiến trúc DLL:** cùng mã nguồn C++ biên dịch `/LD` cho x86 và x64. Bộ cài ghi cả hai DLL và đăng ký:
  - view 64-bit: `InprocServer32` → `Gotchu.AddIn.x64.dll`;
  - view 32-bit (`WOW6432Node`): `InprocServer32` → `Gotchu.AddIn.x86.dll`.
  Nhờ vậy Word 64-bit nạp DLL x64, Word 32-bit trên Windows 64-bit nạp DLL x86; trên Windows 32-bit chỉ có view mặc định dùng DLL x86.
- **Ribbon tương thích Word 2007:** dùng namespace `http://schemas.microsoft.com/office/2006/01/customui`, ảnh nút qua `loadImage="LoadImage"` + `image="icon-32.png"` (Word 2007 dùng `loadImage`; Word 2010+ vẫn hỗ trợ). `GetImage` vẫn được cài để tương thích ngược.
- **Word 2007 và UndoRecord:** `UndoRecord` chỉ có từ Word 2010. `WordAdapter` thử lấy `app.UndoRecord`; nếu Word không hỗ trợ (DISP_E_UNKNOWNNAME/…) thì vẫn tiếp tục ghi bình thường và đánh dấu `UndoGrouped = false` để hộp thoại Kết quả hiển thị ghi chú.
- **Theo dõi thay đổi (Track Changes):** nút `btnToggleTrack` (và checkbox trong Tùy chọn) bật chế độ ghi revision. `WordAdapter::apply` đọc trước `Document.TrackRevisions`/`TrackFormatting`, bật chúng trong lúc ghi (chỉ khi tài liệu không bị bảo vệ) và khôi phục đúng trạng thái cũ bằng `TrackGuard` (RAII, kể cả khi lỗi giữa chừng). Tài liệu đang có revision chưa duyệt (`Document.Revisions.Count > 0`) bị chặn ngay ở `readSnapshot` với thông báo yêu cầu Accept/Reject trước. `TrackRevisions`, `TrackFormatting`, `Revisions` đều có trong Word Object Model từ Word 2007.
- **Từ điển bảo vệ & vùng bỏ qua:** `core/normalizer.cpp` tìm các vùng khớp với danh sách bảo vệ (không phân biệt hoa/thường, gộp chồng lấn), thay tạm mỗi vùng bằng một ký tự Private Use không có trong văn bản, chạy V01–V05/APA trên phần còn lại rồi khôi phục nguyên văn. `WordAdapter::readSnapshot` đánh dấu `skipped` cho đoạn có `HighlightColorIndex = wdYellow (7)` hoặc bất kỳ từ nào màu vàng khi đoạn tô nhiều màu (`wdUndefined = 9999999`), hoặc giao với bookmark `gotchu_skip` (`gotchu-skip` cũng được nhận). Đoạn bị bỏ qua: không đưa vào `processableText` (nhận diện chuẩn), không sửa ký tự, planner gán style `nullptr` (không áp thể thức), phông nền được đặt theo từng đoạn (không đặt lên toàn bộ `Content.Font`) để đoạn bỏ qua/bảng không bị đổi phông. Nếu mọi đoạn đều bị bỏ qua → `err.all_skipped`.
- **Bộ cài native x86:** chạy được trên Windows 32-bit và 64-bit; dùng `KEY_WOW64_64KEY`/`KEY_WOW64_32KEY` để ghi đúng cả hai view registry. Không phụ thuộc .NET/VC++ Runtime (liên kết static CRT `/MT`).
- **TLS nội bộ dự phòng:** bộ cài thử HTTPS bằng WinHTTP trước; nếu WinHTTP lỗi ở tầng TLS/kết nối (ví dụ Windows 7 chưa có TLS 1.2 — mã 12175), bộ cài tự thử lại bằng **mbedTLS 2.28.8** (mã nguồn trong `third_party/mbedtls/`) + bộ chứng chỉ CA gốc Mozilla nhúng trong resource (`cacert.pem`). Nhờ vậy tự cập nhật không phụ thuộc TLS của Windows và chạy được trên Windows 7/8 cũ, không cần cài KB3140245.
- **Phiên bản:** `src/native/version.h` (dùng cho add-in, bộ cài, resource và script build/package/install).

## 2. Các module

| Tệp | Vai trò |
| --- | --- |
| `src/native/version.h` | Phiên bản dùng chung (2.7.0) + macro cho RC/C++. |
| `src/native/core/text_util.h` | Phân loại ký tự Unicode (chữ, số, khoảng trắng, dấu kết hợp), chuẩn hóa hoa/thường, trim, `formatString`. |
| `src/native/core/gotchu_core.h` | Kiểu dữ liệu: `StandardId`, `ToneStyle { Keep, Old, New }`, `RuleOptions` (V06–V10, mặc định tắt), `Counts` (gồm `spaces/ellipsis/bullet/tone/date`), `Hunk`, `ParagraphStyle`, `ParagraphInfo` (có cờ `skipped`), `LayoutPlan`, `NormalizeResult`, `DetectionResult`, `PageLayoutSpec`; khai báo `normalizeSpaces/normalizeEllipsis/normalizeBulletMarkers/normalizeTonePlacement/normalizeDecreeDates`, `normalizeText/normalizeBlock` có `protectedTerms` + `RuleOptions`, `parseProtectedTerms`, `joinProtectedTerms`. |
| `src/native/core/normalizer.cpp` | V01–V05 & APA: gạch dài, nháy cong (máy trạng thái), `&` → “và”, bỏ phẩy trước “và”, khoảng số en dash, bảo vệ số điện thoại; **Từ điển bảo vệ** (vùng khớp không phân biệt hoa/thường → ký tự Private Use → khôi phục nguyên văn); **quy tắc tùy chọn V06–V10** chạy sau V01–V05/APA theo thứ tự V07 → V08 → V09 → V10 → V06 (`normalizeSpaces`, `normalizeEllipsis`, `normalizeBulletMarkers`, `normalizeTonePlacement` với bảng 50 ký tự nguyên âm có dấu, `normalizeDecreeDates`); `normalizeText`, `normalizeBlock`, `parseProtectedTerms`, `joinProtectedTerms`. |
| `src/native/core/diff.cpp` | Myers diff theo ký tự → `std::vector<Hunk>`. |
| `src/native/core/detector.cpp` | `foldVietnamese` (FoldStringW + bỏ dấu kết hợp + đ→d), nhận diện heuristic `General`/`Admin`/`Apa` theo điểm tín hiệu. |
| `src/native/core/format_planner.cpp` | `cleanText`, `matchKey`, `planAdmin`, `planApa`, `PageLayoutSpec::forStandard`, nhãn tiếng Việt (kể cả `countLabel` cho V06–V10); đoạn `inTable`/`skipped` nhận style `nullptr` và không được tính vào counts. |
| `src/native/core/presets.h/.cpp` | `StandardChoice`, `Profile` (6 trường cơ bản + `fixHeadersFooters` + `RuleOptions rules`: `v06Spaces`, `v07Ellipsis`, `v08Bullets`, `v09Tone`, `v10Dates`), `Preset`, `PresetStore`, `factoryProfile`, `parsePresetStore`, `serializePresetStore`, `standardChoiceKey`/`parseStandardChoice`, `toneStyleKey`/`parseToneStyle` — đọc/ghi định dạng `presets.txt` chịu lỗi (bỏ khóa lạ, dòng trùng/tên rỗng, giới hạn 30 preset × 60 ký tự; thiếu khóa V06–V10 = tắt/`keep`, thiếu `headersFooters` = tắt). |
| `src/native/addin/com_interfaces.h` | Định nghĩa `IDTExtensibility2` (dual, IID B65AD801…), `IRibbonExtensibility` (dual, IID 000C0396…), `IPictureDisp` IID, hằng enum. |
| `src/native/addin/dispatch.h/.cpp` | Helper late binding: `Var` (RAII VARIANT), `getProp`, `putProp`, `call`, `invokeDirect`; xử lý `DISPID_PROPERTYPUT`, `EXCEPINFO`, chuyển kiểu. |
| `src/native/addin/addin.cpp` | COM object `GotchuAddIn` (IUnknown, IDispatch callbacks gồm `GetPresetMenu`, IDTExtensibility2, IRibbonExtensibility), class factory, `DllGetClassObject`, `DllCanUnloadNow`, nạp PNG → `IPictureDisp` bằng GDI+, điều phối hành động ribbon/preset menu; trạng thái `g_currentProfile` + `g_presetStore`; đọc/ghi `TrackChanges`, `Skip*` (registry), `protected-terms.txt`, `presets.txt`; `runProfile`, `buildPresetMenuXml`, `applyRuntimeProfile`. |
| `src/native/addin/batch.h/.cpp` | Dialog **Gọt hàng loạt** (`IDD_BATCH`, control 3001–3031, `showBatchDialog`): thêm nhiều tệp `.docx` qua `GetOpenFileNameW` (`OFN_ALLOWMULTISELECT`, lọc `*.docx`), thêm thư mục qua `IFileOpenDialog` (`FOS_PICKFOLDERS`, `Edit` id 1152), quét thư mục (tùy chọn đệ quy, bỏ `~$…`, chỉ `.docx`), chống trùng theo đường dẫn (không phân biệt hoa/thường), tối đa 2000 tệp; thiết lập (chuẩn, ký tự, thể thức, header/footer, V06–V10) điền từ `Profile` hiện tại nhưng không sửa profile; kiểu lưu bản sao (`-gotchu`) hoặc ghi đè có xác nhận; `processOneFile` kiểm tra trước (tồn tại, đọc được, không chỉ-đọc khi ghi đè, chữ ký ZIP `PK`), `Documents.Open` → tắt `TrackRevisions` → `detect` nếu Auto → `wd::apply` (luôn `useSelection=false`, protected terms + `SkipOptions()` mặc định) → `Save`/`SaveAs(path, 12)` → `Close(0)`, kích hoạt lại tài liệu gốc, khôi phục `ScreenUpdating`/`DisplayAlerts`; báo cáo từng tệp (`✓ …`, `• … không có thay đổi — bỏ qua`, `✗ …: lý do`) và trạng thái `Đang xử lý i/N`/`Xong: N tệp — X thành công, Y lỗi.`; khóa điều khiển + chặn đóng khi đang chạy. |
| `src/native/addin/word_adapter.h/.cpp` | Đọc snapshot tài liệu (chặn nếu đang có revision chưa duyệt; đánh dấu đoạn bỏ qua theo tô vàng / bookmark; tạo `processableText`) từ **bài chính** và **story mở rộng**: footnote (`doc.Footnotes`), endnote (`doc.Endnotes`), hộp chữ/hình khối (`doc.Shapes` + `GroupItems`, đệ quy), header/footer có nội dung (khi bật `fixHeadersFooters`: 3 loại × từng section, bỏ qua `LinkToPrevious`, chỉ khi `!useSelection`). Ký tự ẩn (footnote/endnote reference mark, neo hình) được thay bằng `kHiddenMarker = U+FFFC` kèm `posMap`/`endPos` để toạ độ 1:1 với Word (`findHiddenPositions`/`buildMappedText` tìm bằng tìm kiếm nhị phân độ dài `Range.Text` tiền tố; `stripHiddenMarkers` cho detection/layout). Lập kế hoạch (`normalizeText(..., protectedTerms, rules)`), kiểm tra toạ độ fail-closed cho **mọi story** (`makeParagraphRange`: body dùng `doc.Range`, story khác dùng `baseRange.Duplicate` + `SetRange`; `hunkAbsRange`; hỗ trợ hunk chèn thuần `start == end, text != rỗng` cho V10), ghi trong `UndoRecord` theo thứ tự ngược từ cuối về đầu (xoá sát cuối đoạn bằng `Range.Text = ""` thay vì `Range.Delete()`), định dạng đoạn/trang/header số trang chỉ cho bài chính; `ApplySummary` có thêm `footnoteParagraphs/endnoteParagraphs/textBoxParagraphs/headerFooterParagraphs/extraChangedParagraphs/extraSkippedParagraphs`; hỗ trợ Word 2007 không có UndoRecord; `TrackGuard` bật/khôi phục `TrackRevisions` + `TrackFormatting` khi ghi revision và đếm revision sau khi ghi. |
| `src/native/addin/dialogs.h/.cpp` | Dialog **Kết quả** (tóm tắt, mục **VÙNG MỞ RỘNG** cho footnote/endnote/hộp chữ/header-footer, khối Track Changes, dòng đoạn bỏ qua, footer theo trạng thái revision/undo), **Tùy chọn & Xem trước** (thanh PRESET + Lưu thành preset/Xóa/Lưu làm mặc định/Khôi phục mặc định; checkbox Theo dõi thay đổi, 2 checkbox bỏ qua, checkbox **Sửa chữ trong đầu/chân trang có sẵn** `IDC_CHK_HEADERS_FOOTERS`; cột phải là **tab control** 4 tab: **Xem trước** dùng RichEdit tô màu diff nội tuyến đỏ gạch ngang/xanh (kể cả các vùng mở rộng, `stripHiddenMarkers` lọc ký hiệu ẩn), **Chi tiết thay đổi** (diff **token** LCS + gộp hunk cách nhau 1–2 khoảng trắng, nhãn quy tắc heuristic V01–V05/APA/V06–V10/Khác, hiển thị space `·`/tab `→`, tiêu đề `Đoạn N` cho bài chính và `Chú thích chân trang N`/`Chú thích cuối trang N`/`Hộp chữ/hình khối N`/`Đầu trang (mục N)`/`Chân trang (mục N)` cho vùng mở rộng, thể thức dự kiến theo đoạn bài chính), **Từ điển bảo vệ**, **Quy tắc thêm** (checkbox V06/V07/V08/V10 + combo V09 *Giữ nguyên / Kiểu cũ / Kiểu mới*); nút **Sao chép báo cáo** (clipboard `CF_UNICODETEXT`); `runPreview` đọc thêm vùng mở rộng (`readSnapshot(..., fixHeaders)`), `processOne` cho bài chính + extras, `PreviewResult`, `setPreviewContent`, `classifyHunkRules`, `copyToClipboard`/`copyReport`, `showTabPage`; `readRulesFromControls`/`loadRulesIntoControls`; `invalidatePreview` khi đổi thiết lập (kể cả quy tắc thêm & checkbox header/footer); `syncPresetCombo`/`loadProfileIntoControls`; lưu từ điển + preset/mặc định khi đóng) và dialog **đặt tên preset** `IDD_PRESETNAME`. |
| `src/native/addin/localization.h/.cpp` | Bảng chuỗi vi/en cho add-in (gồm `batch.*` cho dialog Gọt hàng loạt, `options.*`, `origin.*`, `result.*`, `preview.*`…), `applyFromRegistry` (`GOTCHU_LANG` → registry → ngôn ngữ Windows), dịch ghi chú/lý do nhận diện. |
| `src/native/addin/log.cpp` | Ghi `%LOCALAPPDATA%\Gotchu\addin.log` (tối đa 128 KB, không ghi nội dung tài liệu). |
| `src/native/addin/resources/` | `ribbon.xml`, `ribbon.en.xml` (namespace 2006/01, `loadImage`), `icon-16/32/64.png`, `icon.ico`. |
| `src/native/addin/addin.rc`, `addin.def` | Resource (icon, ribbon, PNG, version info) và export `DllGetClassObject`, `DllCanUnloadNow`. |
| `src/native/common/util.h/.cpp` | Tiện ích chuỗi/UTF-8, đường dẫn, file, registry, thông báo lỗi Win32/HRESULT, so sánh phiên bản, log. |
| `src/native/common/ui.h/.cpp` | Màu thương hiệu, font, scale DPI, tạo control, vẽ nền/chữ. |
| `src/native/setup/setup_ui.cpp` | Giao diện bộ cài + luồng kiểm tra/tải cập nhật nền (PostMessage về UI thread), helper `--apply-update`. |
| `src/native/setup/installer.h/.cpp` | Cài/gỡ: giải nén payload nhúng, ghi DLL, registry 2 view, dò Word 32/64-bit, kiểm tra Word đang chạy. |
| `src/native/setup/update.h/.cpp` | JSON parser tối giản, WinHTTP GET/download (TLS 1.2, redirect, mô tả lỗi kèm mã + `message` GitHub), SHA-256 (BCrypt), chọn asset `Gotchu-Setup-*.exe`/`.sha256`, helper thay thế; tự động chuyển sang TLS nội bộ khi HTTPS thất bại ở tầng TLS/kết nối. |
| `src/native/setup/tls_client.h/.cpp` | HTTPS client dự phòng độc lập với Windows: mbedTLS 2.28.8 + CA bundle nhúng (`IDR_CACERT`), chỉ TLS 1.2, xác minh chuỗi chứng chỉ + hostname, theo redirect (tối đa 5), xử lý `Content-Length`/chunked, tải file có tiến độ. |
| `src/native/setup/resources/cacert.pem` | Bộ CA gốc Mozilla (nguồn curl.se/docs/caextract.html, MPL 2.0) dùng cho TLS nội bộ. |
| `third_party/mbedtls/` | Mã nguồn mbedTLS 2.28.8 (Apache-2.0/GPL-2.0-or-later; dùng Apache-2.0) — chỉ dùng khi build bộ cài (static lib `mbedtls.lib`), không đưa vào add-in. |
| `src/native/setup/setup_strings.cpp` | Chuỗi giao diện bộ cài vi/en (gồm mô tả lỗi WinHTTP/TLS/HTTP kèm mã). |
| `src/native/setup/setup.rc`, `setup.manifest` | Icon, manifest (asInvoker, Common Controls 6, DPI aware, supportedOS Win7–Win11), nhúng payload x86/x64, CA bundle, version info. |
| `src/native/tests/tests.cpp` | 55 kiểm thử lõi C++ (40 kiểm thử port từ C# + 4 kiểm thử Từ điển bảo vệ/vùng bỏ qua + 3 kiểm thử preset + 8 kiểm thử quy tắc tùy chọn V06–V10/preset mới, gồm roundtrip `headersFooters` và tương thích `presets.txt` cũ). |
| `scripts/build.ps1` | Tìm MSVC qua `vswhere`/`vcvarsall.bat`, dựng tests + add-in x86/x64 (rc + cl). `-CoreOnly` chỉ dựng tests. |
| `scripts/build-setup.ps1` | Gọi `build.ps1`, dựng `Gotchu-Setup-<version>.exe` + `.sha256`. |
| `scripts/test.ps1` | Chạy `dist\Gotchu.Tests.exe`. |
| `scripts/install.ps1` / `uninstall.ps1` | Cài/gỡ dự phòng bằng PowerShell 5.1 (registry 2 view). |
| `scripts/package.ps1` | Đóng gói `dist\Gotchu-<version>-win.zip` kèm Setup EXE, `.sha256`, DLL x86/x64, script, hướng dẫn, giấy phép. |

## 3. Luồng xử lý

### 3.1. Nạp add-in và ribbon

1. Word đọc `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` (`LoadBehavior = 3`), phân giải ProgID → CLSID trong view registry tương ứng với bitness của Word, đọc `InprocServer32` và nạp `Gotchu.AddIn.x64.dll` hoặc `.x86.dll`.
2. Word tạo COM object qua `DllGetClassObject` và gọi `QueryInterface` cho `IDTExtensibility2` → `OnConnection(Application, mode, AddInInst, custom)`. Add-in lưu `Application` (AddRef) vào biến toàn cục, đọc ngôn ngữ giao diện, ghi log.
3. Word `QueryInterface` cho `IRibbonExtensibility` (dual IDispatch) → `GetCustomUI(ribbonID, &xml)` trả về XML UTF-16 (`ribbon.xml` hoặc `ribbon.en.xml`).
4. Word gọi callback qua `IDispatch`: `OnRibbonLoaded(ribbon)` lưu `IRibbonUI`; `GetPressed(control)` trả trạng thái nút **Chỉ vùng chọn**; `LoadImage("icon-32.png")` trả `IPictureDisp` (PNG nhúng → GDI+ `Bitmap` → `HBITMAP` → `OleCreatePictureIndirect`).
5. Word có thể tạo nhiều instance COM; mọi trạng thái dùng chung (`g_app`, `g_ribbon`, `g_useSelection`) là biến toàn cục trong DLL.

### 3.2. Ngôn ngữ giao diện

- Thứ tự ưu tiên: biến môi trường `GOTCHU_LANG` (`vi`/`en`, dùng để thử nghiệm) → `HKCU\Software\BeSuaIT\Gotchu\Language` → ngôn ngữ giao diện Windows (tiếng Việt nếu LANGID chính là 0x2A, còn lại tiếng Anh).
- Cùng một ngôn ngữ được dùng cho ribbon XML và toàn bộ chuỗi trong hộp thoại Kết quả, Tùy chọn, thông báo lỗi/trạng thái. Ghi chú thể thức từ core được dịch sang tiếng Anh khi UI là tiếng Anh.
- Bộ cài chọn ngôn ngữ trước khi cài và ghi vào registry; khi chạy lại bộ cài, ngôn ngữ đã lưu được chọn sẵn.

### 3.2b. Thiết lập & dữ liệu cục bộ

- Khóa `HKCU\Software\BeSuaIT\Gotchu\TrackChanges` (`"1"` = bật, thiếu/`"0"` = tắt). Add-in đọc khóa này trong `OnConnection` và `GetCustomUI` (mỗi lần nạp Word).
- Bật/tắt bằng nút `btnToggleTrack` trên tab **Gọt Chữ** (`OnToggle` → `setTrackChanges`) hoặc checkbox trong **Tùy chọn & Xem trước** khi bấm **Áp dụng**; cả hai ghi registry, gọi `IRibbonUI.Invalidate` và cập nhật `Application.StatusBar` (thêm “Theo dõi thay đổi: bật”).
- `SkipYellowHighlight` / `SkipBookmark` (`"1"`/`"0"`, thiếu khóa = bật) là bản sao trong registry của 2 cờ bỏ qua thuộc thiết lập hiện tại (đồng bộ mỗi khi `applyRuntimeProfile`/đóng Tùy chọn); đọc registry chỉ dùng để nâng cấp mềm khi chưa có `presets.txt`.
- `%LOCALAPPDATA%\Gotchu\protected-terms.txt` (UTF-8 BOM, mỗi dòng một từ/cụm, dòng `#` là ghi chú): đọc bằng `parseProtectedTerms`, ghi bằng `saveProtectedTermsFile` (bỏ trùng không phân biệt hoa/thường). Lưu khi đóng hộp thoại Tùy chọn (kể cả **Đóng**/Esc), không phụ thuộc **Áp dụng**.
- `%LOCALAPPDATA%\Gotchu\presets.txt` (UTF-8 có BOM, định dạng `[default]` / `[preset]` + `key=value`): đọc bằng `loadPresetStore` → `parsePresetStore`, ghi bằng `savePresetStoreFile` (`serializePresetStore`). Nếu chưa có tệp: tạo mặc định nhà máy (lấy `SkipYellowHighlight`/`SkipBookmark` từ registry để nâng cấp mềm từ 2.2.0) kèm 2 preset mẫu (`preset.builtin.office`, `preset.builtin.apa`).
- **Thiết lập hiện tại vs mặc định:** `g_currentProfile` (khởi tạo từ `g_presetStore.defaultProfile` ở lần `OnConnection` đầu; `g_appInitialized` chống reset khi `GetCustomUI` gọi lại `loadAppSettings`; `OnDisconnection` đặt lại cờ) + `g_useSelection` luôn đồng bộ với `g_currentProfile.useSelection`. `applyRuntimeProfile(profile)` ghi profile hiện tại, registry `Skip*`, `Invalidate` ribbon & thanh trạng thái. `runProfile(profile, updateRuntime)` dùng cho Gọt nhanh (`updateRuntime=false`) và preset menu (`updateRuntime=true`).

### 3.3. Các nút ribbon

| Nút | Callback | Hành vi |
| --- | --- | --- |
| `btnQuick`, `btnHomeQuick` | `OnAction` | `runProfile(g_currentProfile, false)`: nếu `standard` là `auto` → đọc snapshot + `detect` (trên `processableText`); nếu cố định → dùng chuẩn đó (không tự nhận diện). `fixText`/`applyLayout`/skip lấy từ profile; phạm vi từ `g_useSelection` → `wd::apply` → Kết quả. |
| `mnuPresets` | `GetPresetMenu` (dynamicMenu `getContent`) | Trả XML `<menu>` gồm `preset_default` (*Áp dụng thiết lập mặc định*), `preset_0..N` (tên preset đã escape XML), `preset_manage` (*Quản lý preset…*). `OnAction` nhận các id này: `preset_manage` → `showOptions()`; `preset_default`/`preset_N` → `runProfile(preset.profile, true)` (đặt làm thiết lập hiện tại kể cả phạm vi rồi Gọt ngay). |
| `btnGeneral` / `btnAdmin` / `btnApa` | `OnAction` | `wd::apply` với chuẩn cố định; layout=true cho Admin/Apa, false cho General → Kết quả. |
| `btnToggleSelection`, `btnHomeSelection` | `OnToggle(control, pressed)` | Gán `g_useSelection`; gọi `IRibbonUI.Invalidate` (qua IDispatch) để đồng bộ hai nút; cập nhật `Application.StatusBar`. |
| `btnToggleTrack` | `OnToggle(control, pressed)` | Gán `g_trackChanges`, ghi `TrackChanges` vào registry, `Invalidate` ribbon, cập nhật thanh trạng thái. `GetPressed` trả trạng thái nút. |
| `btnOptions`, `btnHomeOptions` | `OnAction` | Mở dialog Tùy chọn với bản sao `PresetStore` + thiết lập hiện tại (`g_currentProfile`, `g_useSelection`, `g_trackChanges`, từ điển). Dialog có thể sửa từ điển, preset/mặc định (chỉ trong bản sao, cờ `presetStoreDirty`/`defaultChanged`), nút **Lưu làm mặc định** / **Khôi phục mặc định** / **Lưu thành preset…** / **Xóa preset**. Khi đóng: lưu từ điển; nếu store bẩn → ghi `presets.txt`; nếu default đổi → `g_currentProfile = default` + đồng bộ phạm vi/registry/ribbon; nếu không Áp dụng → cập nhật cờ skip theo checkbox (tương thích 2.2.0); nếu **Áp dụng** → đặt `g_currentProfile` theo các ô trong dialog, đồng bộ `g_trackChanges`, gọi `wd::apply(...)` → Kết quả. |
| `btnBatch` | `OnAction` | `showBatch()`: mở hộp thoại **Gọt hàng loạt** (`showBatchDialog`) với `g_protectedTerms` và bản sao `g_currentProfile` (chỉ điền sẵn các ô). |
| `btnRules`, `btnGuide`, `btnIssues` | `OnAction` | `ShellExecuteW` mở URL GitHub. |

### 3.4. `WordAdapter` — đọc trước, kiểm tra, ghi sau (IDispatch late binding)

Mọi lời gọi Word đều qua `disp::getProp/putProp/call` (IDispatch `GetIDsOfNames` + `Invoke`). Không dùng PIAs.

1. `readSnapshot(app, useSelection, includeLayoutInfo, skip)`:
   - Lấy `ActiveDocument` (báo lỗi nếu chưa có tài liệu).
   - Kiểm tra `doc.Revisions.Count`: nếu > 0 → ném `err.pending_revisions` (yêu cầu Accept/Reject trong thẻ Review trước), áp dụng cho cả Gọt nhanh, Gọt theo chuẩn, Xem trước và Áp dụng.
   - Nếu `skip.bookmark`: duyệt `doc.Bookmarks`, lấy các khoảng `[Start, End)` của bookmark tên `gotchu_skip` (không phân biệt hoa/thường; nhận thêm `gotchu-skip`). Nếu `skip.yellowHighlight`: đọc `range.HighlightColorIndex` mỗi đoạn (`7` = `wdYellow`; nếu `9999999` = `wdUndefined` thì duyệt `range.Words` tìm từ có màu vàng).
   - Nếu dùng vùng chọn: kiểm tra `Selection.StoryType` = `wdMainTextStory` (1), `Selection.Type` ≠ `wdSelectionIP` (1) và văn bản không rỗng; đọc `Selection.Paragraphs`; ngược lại đọc `doc.Paragraphs`.
   - Mỗi đoạn: `range.Text` (bỏ `\r\n\a` cuối), `range.Start`, `range.End`; `skipped` nếu tô vàng hoặc giao với bookmark bỏ qua; nếu cần layout: `range.Information(12)` (trong bảng), `paragraph.Format.Alignment`, `range.Font.Bold`. Dựng `text` (tất cả đoạn) và `processableText` (bỏ đoạn `skipped`).
2. Lập kế hoạch văn bản: đoạn không bị bỏ qua → `normalizeText(text, standard, protectedTerms)` + `hunkDiff`; cộng `Counts`; tạo `ParagraphInfo(..., skipped)` cho `planAdmin`/`planApa`. Nếu mọi đoạn đều bị bỏ qua → `err.all_skipped`.
3. **Kiểm tra toạ độ (fail-closed):** với từng hunk, lấy `doc.Range(pStart+start, pStart+end)` và so `Range.Text` với chuỗi cũ; lệch → dừng trước khi ghi.
4. Quyết định trang/header trước khi ghi: chỉ khi phạm vi toàn tài liệu + chuẩn Admin/APA; đếm section; nếu 1 section và muốn số trang thì kiểm tra `Headers(1..2).Range.Text` + `Footers(1..2).Range.Text` đều trắng; có nội dung → ghi chú giữ nguyên; nhiều section → ghi chú.
5. **Ghi trong một `UndoRecord` (nếu Word hỗ trợ):**
   - tắt `ScreenUpdating`; thử `app.UndoRecord.StartCustomRecord("Gọt Chữ")` (Word 2007: không có → bỏ qua, vẫn ghi);
   - **Theo dõi thay đổi:** nếu `trackChanges` và tài liệu không bị bảo vệ (`doc.ProtectionType == -1`), `TrackGuard::enable` đọc `TrackFormatting`, rồi đặt `TrackRevisions = true`, `TrackFormatting = true`; tài liệu bảo vệ thì bỏ qua bước này (tránh Word không cho tắt lại `TrackRevisions` sau khi bảo vệ, gây trạng thái dư);
   - văn bản: duyệt đoạn và hunk từ cuối về đầu; `Range.Text = newText` hoặc `Range.Delete()` (khi bật theo dõi, Word tạo cặp revision Insert/Delete tương ứng);
   - thể thức: duyệt `Paragraphs.Item(i)`; với mỗi style khác `nullptr` (bỏ qua đoạn bảng & đoạn `skipped`) đặt phông nền trên `paragraph.Range.Font` (`Name`, `Size`, `Color`) rồi áp `Format.*`/`Font.*` theo `ParagraphStyle` — không đặt phông lên toàn bộ `Content.Font` để đoạn bị bỏ qua/bảng hoàn toàn không đổi phông; với `TrackFormatting = true`, Word ghi revision định dạng;
   - trang: `Section.PageSetup` (PageWidth/Height, 4 lề, Header/FooterDistance) cho mọi section;
   - header: `DifferentFirstPageHeaderFooter`; `Header.Range.Fields.Add(range, wdFieldPage=33, "", false)`; định dạng đoạn header;
   - kết thúc record; `TrackGuard::restore()` khôi phục `TrackFormatting`/`TrackRevisions` về đúng giá trị trước khi Gọt; khôi phục `ScreenUpdating`; nếu lỗi giữa chừng: đóng record, khôi phục Track (kể cả qua destructor RAII khi throw), rồi `app.Undo(1)` (khi đã ghi).
6. `ApplySummary` trả về: counts, replacements, changed/processed/skipped paragraphs, layout counts, notes, `UndoGrouped`, `wroteChanges`, `trackRequested`, `wordTrackWasOn`, `revisionCount` (đọc `doc.Revisions.Count` sau khi ghi; -1 nếu lỗi). Nếu bật theo dõi nhưng Word không ghi revision nào → thêm ghi chú `note.track_no_revisions`.

### 3.4b. Mở rộng vùng xử lý: bài chính + footnote/endnote/hộp chữ/header-footer (toạ độ, undo)

- Thứ tự đọc & ghi: `readSnapshot` đọc bài chính (`doc.Paragraphs` hoặc `Selection.Paragraphs`), rồi khi **không** ở chế độ Chỉ vùng chọn sẽ đọc thêm `Footnotes`, `Endnotes`, `Shapes` (đệ quy `GroupItems`); nếu bật `fixHeadersFooters` đọc thêm Headers/Footers 3 loại × từng section (bỏ qua `LinkToPrevious`). Đoạn có ký tự ẩn được dựng lại với `kHiddenMarker = U+FFFC` + `posMap` (tìm vị trí ẩn bằng tìm kiếm nhị phân độ dài `Range.Text` tiền tố) để `Range` tuyệt đối khớp 1:1.
- Khi ghi: với mỗi hunk, tạo `Range` con trong đúng story (`makeParagraphRange`: bài chính `doc.Range`, story khác `baseRange.Duplicate` + `SetRange`), kiểm tra `Range.Text` khớp chuỗi cũ (fail-closed) cho **mọi** hunk trước khi sửa; sau đó ghi theo thứ tự ngược từ cuối về đầu trong **một `UndoRecord`** (bao gồm cả footnote/endnote/hộp chữ/header/footer). Xoá sát cuối đoạn dùng `Range.Text = ""`; hunk chèn thuần (`start == end`, `text` khác rỗng — V10) ghi vào `Range` rỗng tại vị trí chèn.
- **Chỉ bài chính** mới được lập kế hoạch thể thức & nhận PageSetup/số trang (`LayoutPlan` chỉ nhận `ParagraphInfo` của bài chính, đã lọc `kHiddenMarker`); vùng mở rộng chỉ sửa ký tự. Khi `fixHeadersFooters` bật và header/footer đã có nội dung, `headerFooterBlank` vẫn báo có nội dung nên không thêm số trang tự động.
- Sau khi ghi: `ApplySummary` cộng dồn số đoạn/vị trí đã sửa của cả vùng mở rộng (kể cả số đoạn bỏ qua do tô vàng); `runPreview` hiển thị vùng mở rộng sau bài chính (bỏ `kHiddenMarker` khi hiển thị/chi tiết/báo cáo).

### 3.5. Dialog Tùy chọn & Xem trước / Kết quả

- Tạo động bằng Win32 API trên dialog template rỗng; font/màu theo bảng màu Gọt Chữ; kích thước scale theo DPI; dùng chung icon `IDI_GOTCHU`.
- **Tùy chọn:** thanh **PRESET** trên cùng (`— Tùy chỉnh —`, `Mặc định`, các preset) + 4 nút **Lưu thành preset…**, **Xóa preset**, **Lưu làm mặc định**, **Khôi phục mặc định**; cột trái: chuẩn, phạm vi, sửa ký tự, áp thể thức, **Theo dõi thay đổi**, nhóm **BỎ QUA**, mô tả chuẩn; cột phải: ô **Kết quả xem trước** + **tab control** (`IDC_TAB_PAGES`, `SysTabControl32`, `InitCommonControlsEx(ICC_TAB_CLASSES)` trong `OnConnection`) gồm 3 trang: **Xem trước** (`IDC_PREVIEW_EDIT` = RichEdit `RICHEDIT50W` từ `Msftedit.dll`, fallback `RichEdit20W` từ `Riched20.dll`, cuối cùng là `EDIT` văn bản thuần; legend `IDC_PREVIEW_LEGEND`), **Chi tiết thay đổi** (`IDC_DETAILS_EDIT`), **Từ điển bảo vệ** (`IDC_PROTECTED_LABEL` + `IDC_PROTECTED_EDIT`). Tab control nằm trên cùng z-order và có `WS_CLIPSIBLINGS`; hai panel trắng cũng có `WS_CLIPSIBLINGS` để không đè dải tab khi vẽ lại; footer thêm nút **Sao chép báo cáo** (`IDC_BTN_COPY_REPORT`, nằm giữa lời nhắc và **Áp dụng**).
  - `runPreview` tạo `PreviewResult { summary, richText, finalText, detailsText, reportText, ranges }`: với mỗi đoạn không bị bỏ qua, chạy `normalizeText` + `hunkDiff`, ghép văn bản xem trước theo `\r` với đoạn cũ (kind 2 → đỏ + `CFE_STRIKEOUT`) và đoạn mới (kind 1 → xanh + `CFE_BOLD`), đồng thời sinh dòng chi tiết `[nhãn quy tắc] Trước: […] → Sau: […]` cho tối đa 500 thay đổi; nếu `wantsLayout`, chạy `planAdmin`/`planApa` và thêm mục `Thể thức dự kiến (<chuẩn>):` liệt kê tối đa 500 dòng `Đoạn N — <styleKind>`; văn bản dài cắt ở 30.000 ký tự kèm dòng rút gọn (cắt cả `ranges` theo giới hạn). `classifyHunkRules` gán nhãn heuristic V01 (gạch dài → `-`), V02/V05 (nháy thẳng → cong, đơn/kép), V03 (`&` → `và`), V04 (bỏ phẩy trước “và”), APA (khoảng số `-` → `–` khi chuẩn APA) hoặc `Khác`; nhiều nhãn nối bằng ` + `.
  - `setPreviewContent` ghi RichEdit: `SetWindowTextW` với `\r`, `EM_SETCHARFORMAT` mặc định (Consolas 9,5 pt, màu Ink) rồi áp từng `StyledRange`; chế độ fallback ghi `finalText` dạng văn bản thuần và legend đổi sang chuỗi “không tô màu”. `setEditText`/`setPreviewContent` bọc `WM_SETREDRAW` và khôi phục trạng thái ẩn vì `WM_SETREDRAW TRUE` có thể bật lại `WS_VISIBLE` cho control đang ẩn.
  - `invalidatePreview` được gọi khi đổi chuẩn/preset/checkbox/nội dung Từ điển bảo vệ (`EN_CHANGE`)/Khôi phục mặc định: xóa `PreviewResult`, trả ô tóm tắt + chi tiết về gợi ý mặc định, xóa RichEdit và tắt nút **Sao chép báo cáo**. `copyReport` sao chép `reportText` (tiêu đề + tóm tắt + `CHI TIẾT THAY ĐỔI` + `VĂN BẢN SAU KHI GỌT`) vào clipboard qua `OpenClipboard`/`GlobalAlloc`/`SetClipboardData(CF_UNICODETEXT)` rồi hiện thông báo.
  - Chọn preset → `loadProfileIntoControls` nạp 6 trường + 5 quy tắc tùy chọn V06–V10 (không đổi ô Theo dõi thay đổi/từ điển); sửa bất kỳ trường nào (kể cả tick/bỏ quy tắc thêm hoặc đổi combo V09) → `syncPresetCombo` chuyển về Tùy chỉnh nếu không còn trùng Mặc định/preset; mọi thay đổi gọi `invalidatePreview`. **Lưu thành preset…** mở dialog `IDD_PRESETNAME` (đặt tên, chặn rỗng/tên dành riêng, chống ghi đè có xác nhận, tối đa 30 preset). **Khôi phục mặc định** hỏi xác nhận, đặt `defaultProfile = factoryProfile()` (giữ nguyên preset). Các thay đổi preset/mặc định được ghi tệp khi đóng dialog (kể cả Đóng/Hủy). **Áp dụng** kiểm tra phạm vi rồi trả lựa chọn về `addin.cpp` (kèm `standardChoice`, `rawApplyLayout`).
- **Kết quả:** tiêu đề + chuẩn đã dùng, nội dung tóm tắt (auto-detect/reasons, ký tự & dấu câu, thể thức, **THEO DÕI THAY ĐỔI** + số revision, ghi chú, dòng “Đã bỏ qua N đoạn…” nếu có), footer theo trạng thái: `Ctrl+Z` (đã gom undo), nhắc revision + `Ctrl+Z` (có revision), ghi chú Word 2007 không gom undo, hoặc “Không có thay đổi nào được ghi vào tài liệu.”

### 3.5b. Dialog Gọt hàng loạt

- Tạo động trên template rỗng `IDD_BATCH` (780×660 client, DPI-aware), cùng bảng màu/font/logo với các dialog khác; hai panel trắng: trái là danh sách tệp (`IDC_BATCH_LIST` = `EDIT` nhiều dòng chỉ đọc, cuộn dọc) + 3 nút **Thêm tệp…**/**Thêm thư mục…**/**Xóa hết** + checkbox **Gồm cả thư mục con**; phải là chuẩn (`IDC_BATCH_CBO_STD`: Tự động/Quy định chung/Hành chính/APA), checkbox **Sửa ký tự & dấu câu** (`IDC_BATCH_CHK_TEXT`), **Áp dụng thể thức** (`IDC_BATCH_CHK_LAYOUT`), **Sửa chữ trong đầu/chân trang có sẵn** (`IDC_BATCH_CHK_HEADERS`), 4 checkbox quy tắc thêm V06/V07/V08/V10, combo V09 (3 lựa chọn), 2 radio **Lưu bản sao (`-gotchu`)** / **Ghi đè (có xác nhận)** + dòng gợi ý; dưới cùng là khung **KẾT QUẢ** (`IDC_BATCH_RESULT` = `EDIT` nhiều dòng chỉ đọc) và footer trạng thái `IDC_BATCH_STATUS` + nút **Gọt hàng loạt** (`IDC_BATCH_BTN_START`, mặc định tắt khi danh sách rỗng) + **Đóng**.
- `BatchState` giữ `app`, `protectedTerms`, `Profile initial`, `files`, `gfx`, `footerTop`, `busy`, `dlg`; các control được tạo bằng `ui::control` và vẽ bằng `WM_PAINT` (header xanh đậm + logo, footer kem, đường kẻ) như dialog Tùy chọn/Kết quả. `readSettings` đọc lại toàn bộ điều khiển tại thời điểm bấm **Gọt hàng loạt** (không cần xử lý `EN_CHANGE`/`CBN_SELCHANGE`).
- **Thêm tệp**: `GetOpenFileNameW` (`OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR`, lọc `Tài liệu Word (*.docx)`), buffer 65 536 ký tự; chuỗi trả về dạng `thư mục\0tên1\0tên2\0\0` hoặc một đường dẫn đầy đủ; mỗi ứng viên được lọc đuôi `.docx` (không phân biệt hoa/thường), bỏ `"` bao ngoài và chống trùng (`_wcsicmp`).
- **Thêm thư mục**: `CoCreateInstance(CLSID_FileOpenDialog)` + `FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST`, lấy đường dẫn qua `IShellItem::GetDisplayName(SIGDN_FILESYSPATH)`; `scanFolder` đọc `*.docx` trực tiếp (`FindFirstFileW`/`FindNextFileW`), bỏ tệp có thuộc tính thư mục và tiền tố `~$`; nếu checkbox đệ quy bật thì duyệt thêm từng thư mục con (bỏ `.`/`..`); kết quả sắp xếp theo tên (`_wcsicmp`) rồi thêm vào danh sách; không có `.docx` nào mới → `MessageBoxW` báo `batch.err_no_docx`.
- **Chạy (`runBatch`)**:
  - Chặn nếu `busy` hoặc danh sách rỗng (`batch.err_no_files`); nếu chọn ghi đè → `MessageBoxW(MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2)` với câu hỏi `batch.confirm_overwrite` (số tệp); chỉ tiếp tục khi `IDYES`.
  - Đặt `busy = true`, khóa toàn bộ điều khiển (trừ danh sách kết quả/trạng thái), xóa khung kết quả; lưu `ActiveDocument` gốc và trạng thái `ScreenUpdating`/`DisplayAlerts`; tắt `ScreenUpdating`, đặt `DisplayAlerts = 0`.
  - Với từng tệp (tuần tự, cùng UI thread): cập nhật trạng thái `Đang xử lý i/N: <tên>` + `UpdateWindow`; gọi `processOneFile`; nối dòng kết quả vào `resultText`, ghi vào `IDC_BATCH_RESULT` (giữ vị trí cuộn cuối) + `UpdateWindow`; lỗi của tệp này không dừng vòng lặp.
  - `processOneFile`: `isFileOpenInWord(app, path)` (duyệt `app.Documents`, so `FullName` không phân biệt hoa/thường) → lỗi `batch.err_open_in_word`; nếu chế độ sao chép còn kiểm tra tệp bản sao đang mở (`batch.err_out_open`); `precheckSource` kiểm tra tồn tại/không phải thư mục, chỉ-đọc khi ghi đè (`batch.err_readonly`), mở đọc bằng `CreateFileW` với chia sẻ đầy đủ (`ERROR_SHARING_VIOLATION`/`ERROR_LOCK_VIOLATION` → `batch.err_locked`, lỗi khác → `batch.err_access`) và đọc 4 byte đầu phải là `PK` (`batch.err_not_docx` — chặn tệp hỏng/mật khẩu trước khi Word hỏi). Sau đó `Documents.Open(path)`, `Activate`, kiểm tra `ActiveDocument.FullName` khớp đường dẫn (`batch.err_not_active`), đặt `TrackRevisions = false` (bỏ qua lỗi nếu tài liệu bảo vệ). **Tự động**: `readSnapshot(app, false, false, SkipOptions(), fixHeaders)` → `detect(snapshot.processableText).standard`; **ép chuẩn**: dùng thẳng `Admin`/`Apa`/`General`; `wantsLayout = applyLayout && (resolved == Admin || resolved == Apa)`; nếu tắt cả ký tự lẫn thể thức → `batch.err_no_action_file`. Gọi `wd::apply(app, false, resolved, fixText, wantsLayout, false, skip, terms, rules, fixHeaders)`; `summary.replacements` và `summary.layoutApplied` đưa vào dòng kết quả (`changeDetail`: `N vị trí đã sửa` + `, có áp thể thức`). Có thay đổi: ghi đè bằng `doc.Save()`, sao chép bằng `DeleteFileW(outPath)` rồi `doc.SaveAs(outPath, 12)` (**không dùng `SaveAs2` để tương thích Word 2007**). Luôn `doc.Close(0)` trong `finally`-tương đương (kể cả khi lỗi).
  - Sau vòng lặp: kích hoạt lại tài liệu gốc (nếu còn), khôi phục `DisplayAlerts`/`ScreenUpdating`, mở khóa điều khiển, cập nhật trạng thái `Xong: N tệp — X thành công, Y lỗi.` và trạng thái nút **Gọt hàng loạt** theo danh sách. `busy` chặn `IDCANCEL`/`WM_CLOSE`/`EndDialog` giữa chừng.
  - Các thông điệp lỗi riêng (`batch.err_*`): không tìm thấy tệp, chỉ đọc, đang bị chiếm dụng, không có quyền đọc, không phải `.docx` hợp lệ/mật khẩu, đang mở trong Word, bản sao đang mở, không kích hoạt được, không mở/lưu được, không có việc để làm…; thông báo lỗi mở/lưu gộp chi tiết lỗi COM (`err_open`/`err_save`).
- **Giới hạn có chủ ý:** không chạy trên luồng nền (giữ đơn giản, tránh Word COM đa luồng và reentrancy); không có hủy giữa chừng; không đọc/ghi log nội dung; không ghi đè thiết lập hiện tại; `SkipOptions` luôn dùng mặc định (bỏ qua tô vàng + bookmark `gotchu_skip`); "Chỉ vùng chọn" không áp dụng; kết quả chỉ nằm trong bộ nhớ dialog (không tự lưu báo cáo ra tệp).

### 3.6. Bộ cài & tự cập nhật

- **Cài đặt (`install::install`):**
  - đọc payload `IDR_PAYLOAD_X86`/`IDR_PAYLOAD_X64` từ resource của chính EXE, ghi atomic (`.tmp` + `MoveFileEx`) vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x86.dll` và `.x64.dll`;
  - với mỗi view registry (64-bit và 32-bit nếu là Windows 64-bit): xóa khóa CLSID/ProgID/Add-in cũ rồi ghi `InprocServer32` (mặc định = đường dẫn DLL đúng kiến trúc, `ThreadingModel=Both`), `Gotchu.WordAddIn` + `CLSID`, và khóa `Word\Addins\Gotchu.WordAddIn` (`FriendlyName`, `Description`, `LoadBehavior=3`, `CommandLineSafe=0`);
  - ghi `Software\BeSuaIT\Gotchu` (`InstalledVersion`, `Language`).
  - Trước khi cài, UI kiểm tra `WINWORD.EXE` đang chạy (Toolhelp32 snapshot).
- **Dò Office (`install::detectOffice`):** đọc `Platform` + `VersionToReport` + `ProductReleaseIds` trong `HKLM\...\ClickToRun\Configuration` (cả 2 view) → dò `InstallRoot` của Word 16/15/14/12 → `App Paths\Winword.exe` (đọc version của WINWORD.EXE) → dò tệp `WINWORD.EXE` trong Program Files / Program Files (x86). Kết quả gồm kiến trúc (32/64-bit) và phiên bản: 12→2007, 14→2010, 15→2013, 16→2016/2019/2021/Microsoft 365 (phân biệt bằng `ProductReleaseIds` hoặc `ProductName` trong khóa Registration; không rõ thì hiển thị "2016 trở lên"). Kết quả chỉ để hiển thị; việc cài luôn ghi cả hai kiến trúc.
- **Gỡ cài đặt (`install::uninstall`):** xóa CLSID/ProgID/Add-in ở cả hai view, xóa `Software\BeSuaIT\Gotchu`, xóa DLL và thư mục `%LOCALAPPDATA%\Gotchu`.
- **Kiểm tra cập nhật (`updater::check`):**
  - URL: `GOTCHU_UPDATE_FEED` nếu có, mặc định `https://api.github.com/repos/BeSuaIT/gotchu/releases/latest`; GET bằng WinHTTP với `User-Agent: Gotchu-Setup/2.7.0`, `Accept: application/vnd.github+json`, TLS 1.2 (kèm TLS 1.1/1.0), tự theo redirect. Lỗi kết nối được mô tả kèm mã (ví dụ 12175 → lỗi bảo mật TLS/SSL + hướng dẫn KB3140245 cho Windows 7; 12029 → không kết nối được; HTTP 403 → kèm lý do và trường `message` của GitHub nếu có).
  - **Fallback TLS nội bộ:** với URL `https://`, nếu WinHTTP lỗi không phải lỗi HTTP (ví dụ 12175 trên Windows 7 chưa có TLS 1.2, lỗi chứng chỉ, kết nối), `httpGet`/`httpDownload` gọi lại `tlsclient` (mbedTLS 2.28.8 + CA bundle nhúng, TLS 1.2, SNI + kiểm tra hostname, redirect). Biến môi trường `GOTCHU_FORCE_TLS_FALLBACK=1` ép dùng TLS nội bộ để kiểm thử. Nếu cả hai đều lỗi, thông báo gộp cả hai nội dung lỗi (`winError | fallbackError`).
  - Parse JSON bằng parser tối giản; đọc `tag_name`; nếu `compareVersions(tag, 2.7.0) <= 0` → đang dùng bản mới nhất.
  - Chọn asset `.exe` tên `Gotchu-Setup-<version>.exe` (fallback asset `.exe` có `Gotchu-Setup`), tìm asset `<tên>.sha256` đi kèm.
- **Tải & xác minh (`updater::download`):**
  - đích: cùng thư mục với bộ cài hiện tại (`Gotchu-Setup-<version-mới>.exe`), nếu không ghi được thì `%TEMP%\Gotchu\Updates`;
  - tải về `<đích>.download` (báo tiến độ % qua `PostMessage`), nếu có `.sha256` thì tải về, lấy token 64 ký tự hex, tính SHA-256 bằng BCrypt và so sánh; sai → xóa tệp, báo `update.failed_checksum`;
  - đổi tên thành tệp đích.
- **Thay thế (`updater::launchReplacement` + `--apply-update`):**
  - bộ cài cũ copy chính nó thành `%TEMP%\Gotchu\Gotchu-Update-Helper-<pid>.exe`, chạy helper với `--apply-update <pid> "<old.exe>" "<new.exe>"` rồi `ExitProcess(0)`;
  - helper (cùng EXE, vào `wWinMain` → `handleApplyUpdateArgs`) chờ tiến trình cũ kết thúc (tối đa 25 giây), thử xóa tệp bộ cài cũ tối đa ~20 giây, `ShellExecuteW` mở bộ cài mới, rồi tự xóa bằng batch ẩn (`cmd /c` chạy `ping` chờ 1 giây → `del` helper + batch).
- **UI cập nhật:** kiểm tra và tải chạy trong luồng nền; kết quả gửi về UI thread bằng `PostMessage` (`WM_APP_CHECK_DONE`, `WM_APP_PROGRESS_UPDATE`, `WM_APP_DOWNLOAD_DONE`). Khi có bản mới: MessageBox thông báo → progress bar chuyển sang % → tải xong hiển thị “Đang chuyển sang bộ cài mới…” → helper → thoát. Lỗi mạng bị bỏ qua khi kiểm tra tự động; kiểm tra thủ công hiển thị trạng thái lỗi.

## 4. Mô hình dữ liệu (C++)

```cpp
enum class StandardId { General, Admin, Apa };
enum class PlanAlign { Left, Center, Right, Justify };
enum class ToneStyle { Keep, Old, New };               // V09
struct RuleOptions { bool v06Spaces, v07Ellipsis, v08Bullets, v10Dates; ToneStyle v09Tone; bool any() const; };

struct Counts { int dash, quote, ampersand, commaBeforeVa, pageRange, spaces, ellipsis, bullet, tone, date; int total() const; };
struct Hunk { int start, end; std::wstring text; };     // start == end & text != rỗng = chèn thuần

struct FontPlan { bool hasSize; float size; bool hasBold; bool bold; bool hasItalic; bool italic; };
struct ParagraphStyle {
  std::wstring kind;
  bool hasAlign; PlanAlign align;
  bool hasFirstLineIndent, hasLeftIndent, hasRightIndent;
  float firstLineIndent, leftIndent, rightIndent;
  bool hasLineSpacingRule; int lineSpacingRule;   // 0 = đơn, 1 = 1,5 dòng, 2 = đôi
  bool hasSpaceBefore, hasSpaceAfter; float spaceBefore, spaceAfter;
  bool hasFont; FontPlan font;
};
struct ParagraphInfo { std::wstring text; bool inTable, isCentered, isBold, skipped; };
struct LayoutPlan { std::vector<std::shared_ptr<ParagraphStyle>> styles; std::map<std::wstring,int> counts; std::vector<std::wstring> notes; };
struct NormalizeResult { std::wstring text; Counts counts; };
struct DetectionResult { StandardId standard; std::wstring confidence; double adminScore, academicScore; std::vector<std::wstring> adminReasons, academicReasons; };
struct ApplySummary { Counts counts; int processedParagraphs, skippedParagraphs, replacements, changedParagraphs; bool textApplied, layoutApplied, hasLayoutStandard; StandardId layoutStandard; std::map<std::wstring,int> layoutCounts; std::vector<std::wstring> notes; bool undoGrouped, wroteChanges, trackRequested, wordTrackWasOn; int revisionCount; };
// WordAdapter: SkipOptions { bool yellowHighlight = true; bool bookmark = true; }
// Core: parseProtectedTerms(text) / joinProtectedTerms(terms);
//       normalizeText(input, standard, protectedTerms = {}, RuleOptions = {}) / normalizeBlock(..., protectedTerms = {}, RuleOptions = {})
//       normalizeSpaces / normalizeEllipsis / normalizeBulletMarkers / normalizeTonePlacement / normalizeDecreeDates
// Core presets.h: StandardChoice { Auto, General, Admin, Apa };
//   Profile { StandardChoice standard; bool useSelection, fixText, applyLayout, skipYellow, skipBookmark, fixHeadersFooters; RuleOptions rules; };
//   ParagraphSnapshot thêm: origin (Body/Footnote/Endnote/TextBox/Header/Footer), originIndex, originSlot, posMap, endPos, baseRange.
//   kHiddenMarker = U+FFFC chèn vào p.text tại ký tự ẩn (footnote/endnote ref, neo hình) để toạ độ 1:1 với Word.
//   Preset { std::wstring name; Profile profile; };
//   PresetStore { Profile defaultProfile; std::vector<Preset> presets; };
//   factoryProfile(), parsePresetStore(text), serializePresetStore(store), standardChoiceKey/parseStandardChoice,
//   toneStyleKey(ToneStyle), parseToneStyle(text).
```

- Chuỗi dùng `std::wstring` (UTF-16) khớp trực tiếp với BSTR của Word; `Counts`/`Hunk`/`ParagraphStyle` giữ ngữ nghĩa như bản C# (optional field = cờ `has*`).
- Core không phụ thuộc Word/Win32 COM; chỉ dùng `FoldStringW`, `LCMapStringW`, `GetStringTypeW` (Win32 NLS) cho chữ hoa/thường và bỏ dấu tiếng Việt.

## 5. Tương thích

- **Word:** 2007, 2010, 2013, 2016, 2019, 2021, Microsoft 365 — 32-bit và 64-bit.
  - Word 2007: ribbon customUI 2006/01 + `loadImage`; không có `UndoRecord`. Các API Word Object Model dùng trong `word_adapter.cpp` (Paragraphs, Range, Font, ParagraphFormat, PageSetup, Sections, Headers/Footers, Fields.Add wdFieldPage, Information, Undo, **TrackRevisions, TrackFormatting, Revisions, ProtectionType, HighlightColorIndex, Words, Bookmarks**) đều có từ Word 2007. Dialog **Gọt hàng loạt** chỉ dùng `Documents.Open`, `Document.Activate/Close/Save/SaveAs(FileName, FileFormat=12)`, `ActiveDocument`, `Documents`, `ScreenUpdating`, `DisplayAlerts`, `TrackRevisions` — đều có từ Word 2007 (`SaveAs` thay cho `SaveAs2` của Word 2010+).
  - Word 2010+: thêm `UndoRecord` → hoàn tác một bước.
  - Theo dõi thay đổi: `TrackRevisions` + `TrackFormatting` + `Revisions.Count` có từ Word 2007; khi bật, mọi sửa ký tự/định dạng thành revision và trạng thái Track của Word được khôi phục sau khi Gọt (không phụ thuộc `UndoRecord`).
  - Vùng bỏ qua: `wdYellow = 7`, `wdUndefined = 9999999`; tên bookmark trong Word chỉ gồm chữ, số, dấu gạch dưới (tối đa 40 ký tự, không có `-`) nên bookmark đúng là `gotchu_skip`; `WordAdapter` vẫn nhận `gotchu-skip` nếu có.
  - Menu preset: `dynamicMenu` customUI 2006/01 với `getContent="GetPresetMenu"` (trả XML `<menu>` dùng `menuSeparator` + `button onAction="OnAction"`) — được hỗ trợ từ Word 2007; Word 2010–365 dùng cùng callback.
- **Windows:** Windows 7 SP1 (x86/x64), 8/8.1, 10, 11. Binary dùng static CRT (`/MT`), chỉ import API có từ Windows 7 (kiểm tra bằng `dumpbin /imports`). TLS 1.2 của WinHTTP trên Windows 7 cần bản cập nhật hệ thống (KB3140245); Windows 8.1 trở lên có sẵn. Hộp thoại chọn thư mục của Gọt hàng loạt dùng `IFileOpenDialog` (`FOS_PICKFOLDERS`) có từ Windows Vista; hộp thoại chọn tệp dùng `GetOpenFileNameW` (`comdlg32`).
- **Không phụ thuộc .NET Framework/VC++ Runtime/Office PIAs** — cả lúc build lẫn lúc chạy.

## 6. Kiểm thử

- **55 kiểm thử lõi native** (`scripts\test.ps1` → `dist\Gotchu.Tests.exe`, C++ thuần, không cần Word): V01–V05, APA, idempotent, nhận diện, Myers diff (250 cặp ngẫu nhiên + ca biên), kế hoạch thể thức NĐ 30/APA 7, nhãn hiển thị (40 kiểm thử port từ bản C#) + **7 kiểm thử** Từ điển bảo vệ (V01–V05, APA, không phân biệt hoa/thường, cụm chồng lấn, đọc/ghi danh sách bỏ trống/`#`/trùng), planner bỏ qua đoạn `skipped`, preset (ghi/đọc roundtrip, đọc chịu lỗi bỏ trùng/tên rỗng/khóa lạ, mặc định nhà máy + khóa chuẩn) + **8 kiểm thử** quy tắc tùy chọn V06–V10 (mặc định tắt; V06 khoảng trắng; V07 dấu ba chấm; V08 gạch đầu dòng; V09 kiểu cũ/mới, `qu`/vần đóng/chữ hoa/bảo vệ; V10 ngày tháng; kết hợp APA + từ điển bảo vệ + idempotent; preset roundtrip + tương thích `presets.txt` cũ) — tất cả đạt.
- **Kiểm chứng thủ công trong Word desktop 64-bit (Microsoft 365 trên Windows 11)** với bản native 2.0.0 (và các bản 2.1.0/2.2.0/2.3.0/2.4.0/2.5.0/2.6.0/2.7.0 sau đó):
  - Ribbon tiếng Việt & tiếng Anh: nhóm **Gọt Chữ** trên Home + tab **Gọt Chữ** hiển thị; icon PNG qua `LoadImage` → `IPictureDisp` hiển thị đúng; `GetPressed` / `OnToggle` đồng bộ thanh trạng thái.
  - **Tùy chọn & Xem trước**: dialog native hiển thị đủ nhãn, icon; Xem trước tính đúng thống kê và văn bản sau Gọt; Áp dụng đóng dialog và chạy `WordAdapter`.
  - **Quy định chung** (từ dialog Áp dụng) trên đoạn mẫu: sửa 5 vị trí (gạch dài, 2 nháy, `&`, phẩy trước “và”), hộp thoại Kết quả hiển thị đúng; `Ctrl+Z` một lần hoàn tác toàn bộ.
  - **Gọt nhanh** trên văn bản hành chính: tự nhận diện NĐ 30, sửa ký tự và áp thể thức (Quốc hiệu, Tiêu ngữ, Số, ngày tháng, tên loại, trích yếu, Kính gửi, Nơi nhận, quyền hạn ký, thân bài); kết quả hiển thị đủ các khối + ghi chú; không lỗi.
  - **APA 7** với giao diện tiếng Anh: tự nhận diện APA, sửa nháy + khoảng số, áp thể thức (reference heading/entry, body, tiêu đề), tiêu đề Kết quả tiếng Anh, ghi chú thể thức được dịch sang tiếng Anh.
  - **Word 32-bit/Office 32-bit:** chưa có Word 32-bit trên máy kiểm thử; đã xác nhận DLL x86 nạp và khởi tạo COM thành công từ tiến trình 32-bit (`SysWOW64\WindowsPowerShell` → `New-Object -ComObject Gotchu.WordAddIn` qua đăng ký view 32-bit/WOW6432Node), và bộ cài ghi đúng đường dẫn DLL x86 vào view 32-bit.
  - **Windows 7/8 & Word 2007–2013:** chưa chạy thử trực tiếp trên máy ảo cũ; đã kiểm tra binary chỉ import API có từ Windows 7, dùng customUI 2006/01 + `loadImage`, và `WordAdapter` xử lý trường hợp không có `UndoRecord`.
- **Theo dõi thay đổi (Track Changes)** — kiểm chứng bằng automation (UIA bấm nút ribbon + Win32 đọc hộp thoại + Word COM kiểm tra tài liệu) trên Word 365 64-bit:
  - Quy định chung (bật nút Theo dõi thay đổi, chạy **Gọt nhanh**): 9 revision (5 cặp Insert/Delete) được ghi, văn bản hiển thị đúng, `TrackRevisions` trở về `false` và `TrackFormatting` giữ nguyên như trước; hộp thoại Kết quả có mục THEO DÕI THAY ĐỔI + footer nhắc revision.
  - Hành chính NĐ 30 (theo dõi bật): 32 revision gồm revision ký tự và revision định dạng (Property/ParagraphProperty/TableProperty), layout + số trang header vẫn áp dụng đúng; chạy lại khi còn revision → báo lỗi “Tài liệu đang có thay đổi chưa được duyệt…”, không sửa gì.
  - `Ctrl+Z` một lần (`Document.Undo(1)`) sau lần Gọt có theo dõi: xoá toàn bộ 9 revision và trả văn bản về nguyên trạng, `TrackRevisions` vẫn `false`.
  - Word đang bật TrackRevisions sẵn + nút Gọt Chữ tắt: thay đổi vẫn được ghi revision, Kết quả ghi “Word đang bật Track Changes…”, `TrackRevisions` giữ `true`.
  - Tài liệu đã chuẩn hoá (không có gì để sửa) + bật theo dõi: không tạo revision, footer “Không có thay đổi nào được ghi vào tài liệu.”, TrackRevisions `false`.
  - Tài liệu bị bảo vệ (Protect → chỉ cho comment) + bật theo dõi: lỗi ghi được báo như cũ, không đổi `TrackRevisions`/`TrackFormatting` (đã sửa lỗi Word âm thầm không cho tắt lại TrackRevisions khi đang bảo vệ).
  - UI: bấm nút **Theo dõi thay đổi** bằng UIA → `HKCU\...\TrackChanges = 1`, thanh trạng thái cập nhật; mở **Tùy chọn & Xem trước** thấy checkbox được tích sẵn, dòng xem trước “Theo dõi thay đổi: BẬT”; bấm **Áp dụng** → revision được ghi; tắt nút → registry `0`, checkbox trong Tùy chọn tắt theo. Giao diện tiếng Anh hiển thị đúng chuỗi (đã chạy thử kịch bản tiếng Anh).
- **Từ điển bảo vệ & vùng bỏ qua** — kiểm chứng bằng automation (UIA + Win32 + Word COM) trên Word 365 64-bit:
  - Từ điển `ACME & CO`, `eBay & PayPal`, `Works Cited`, `A, B, và C`, `2020-2025`: **Gọt nhanh** giữ nguyên 4 cụm trong câu (kể cả `&`, phẩy, khoảng gạch) trong khi phần ngoài vẫn được Gọt (nháy cong, gạch ngắn); bỏ từ điển thì `ACME & CO` → `ACME và CO` như cũ.
  - Vùng bỏ qua: đoạn tô vàng (cả đoạn), đoạn tô vàng một phần (Words có từ màu vàng), đoạn bookmark `gotchu_skip` đều giữ nguyên văn bản; đoạn thường được sửa; Kết quả ghi “Đã bỏ qua 3 đoạn…” và “đã kiểm tra 2 đoạn”.
  - Hành chính NĐ 30: đoạn tô vàng (Arial 11, canh trái, thụt 0) và đoạn bookmark `gotchu_skip` (Calibri 13, canh trái, thụt 0) giữ nguyên **cả văn bản lẫn định dạng**; đoạn thân thường còn lại thành Times New Roman 14, canh đều, thụt 1 cm; Quốc hiệu/header số trang vẫn đúng; Kết quả ghi bỏ qua 2 đoạn, layout counts không tính 2 đoạn đó.
  - Tùy chọn & Xem trước: mở lên hiển thị đúng từ điển hiện có + checkbox bỏ qua tích sẵn; sửa từ điển, **Xem trước** cập nhật tóm tắt (“Bỏ qua: 2 đoạn”, “Từ điển bảo vệ: 3 từ/cụm”) và văn bản xem trước đúng (từ điển giữ `&`, đoạn bỏ qua giữ nguyên); bỏ tích “Bỏ qua đoạn tô nền vàng” → Xem trước còn “Bỏ qua: 1 đoạn”, đoạn vàng được sửa; đóng bằng **Đóng** vẫn lưu `protected-terms.txt` (UTF-8 BOM, đủ 3 mục) và `SkipYellowHighlight = 0`; chạy **Gọt nhanh** sau đó đúng theo thiết lập mới (đoạn vàng được sửa, đoạn bookmark vẫn bỏ qua, từ điển mới có hiệu lực).
  - Giao diện tiếng Anh: mở **Options & Preview** thấy nhãn “SKIP / PROTECTED TERMS” không bị cắt; tóm tắt xem trước có “Skipped: 1 paragraphs…”, “Protected terms: 3 words/phrases…”.
  - Kiểm tra gián tiếp: Word từ chối tạo bookmark tên `gotchu-skip` (“Bad bookmark name”); `gotchu_skip` hợp lệ — đã ghi rõ trong tài liệu và giao diện.
- **Thiết lập mặc định & preset** — kiểm chứng bằng automation (UIA + Win32 + Word COM) trên Word 365 64-bit:
  - Lần đầu chưa có `presets.txt`: mở **Tùy chọn & Xem trước** thấy thanh PRESET gồm 4 mục (`— Tùy chỉnh —`, `Mặc định`, `Văn bản cơ quan`, `Tiểu luận APA`), đang chọn **Mặc định**; tệp `presets.txt` được tạo với khối `[default]` + 2 preset mẫu tiếng Việt (UTF-8 BOM).
  - Chọn preset **Văn bản cơ quan** → chuẩn Hành chính, phạm vi toàn tài liệu, các ô đúng theo preset; **Xem trước** báo “Chuẩn áp dụng: Hành chính & hồ sơ dự án (NĐ 30/2020/NĐ-CP) (chọn tay)”; chọn **Tiểu luận APA** → chuẩn APA 7; chọn lại **Mặc định** → tự động nhận diện.
  - Đổi chuẩn sang Quy định chung + bỏ tích “Bỏ qua đoạn tô nền vàng” → thanh PRESET tự chuyển `— Tùy chỉnh —`; **Lưu thành preset…** mở dialog đặt tên (gợi ý sẵn “Quy định chung”), lưu tên **Chỉ ký tự** → báo “Đã lưu preset “Chỉ ký tự”.”, combo chọn preset mới (5 mục); tệp ghi `standard=general, layout=1, skipYellow=0`.
  - Đặt chuẩn Hành chính, tắt áp thể thức → **Lưu làm mặc định** báo đúng, combo chọn **Mặc định**; đóng bằng **Đóng** → `presets.txt` có `[default]` `standard=admin, layout=0, skipYellow=0` + 3 preset; registry đồng bộ `SkipYellowHighlight=0`.
  - **Gọt nhanh** sau đó dùng mặc định mới: chỉ sửa ký tự (5 vị trí), **không** áp thể thức (phông Aptos 12 và canh trái giữ nguyên), Kết quả không có dòng “Tự động nhận diện”.
  - Mở lại **Tùy chọn**: các ô phản ánh thiết lập hiện tại (Hành chính, layout tắt, bỏ qua vàng tắt, chọn Mặc định); **Khôi phục mặc định** (xác nhận Có) → các ô trở về Tự động nhận diện / toàn tài liệu / bật cả 3 / bỏ qua bật cả 2, `[default]` trong tệp về giá trị nhà máy, registry `Skip*=1`, **preset “Chỉ ký tự” vẫn được giữ**.
  - Menu động **Áp dụng preset** trên tab **Gọt Chữ**: UIA thấy menu mở với các mục *Áp dụng thiết lập mặc định*, *Vùng chọn*, *Văn bản cơ quan*, *Chỉ ký tự*, *Quản lý preset…*. Chọn preset **Vùng chọn** (`standard=general, scope=selection`) khi đang bôi đen đoạn 2/2 → chỉ đoạn 2 được sửa (5 vị trí trong 1 đoạn), đoạn 1 giữ nguyên; chọn *Áp dụng thiết lập mặc định* (`auto, document`) → tự nhận diện, sửa đoạn 1 (đoạn 2 đã sạch), kiểm tra 2 đoạn.
  - Dialog đặt tên preset và Options đã kiểm tra hiển thị tiếng Việt không cắt chữ; các trường hợp hủy/trùng tên được xử lý trong code (kiểm tra qua đọc mã + nhánh thông báo).
- **Xem trước tô màu & Chi tiết thay đổi** — kiểm chứng bằng automation (UIA + Win32 + Word COM + click tab bằng `mouse_event` + đọc clipboard) trên Word 365 64-bit, kịch bản tiếng Việt **29/29 mục đạt** và kịch bản tiếng Anh **7/7 mục đạt**:
  - Mở **Tùy chọn & Xem trước**: `IDC_PREVIEW_EDIT` là `RICHEDIT50W`; tab control hiển thị đúng **Xem trước / Chi tiết thay đổi / Từ điển bảo vệ** (từ bản 2.5.0 có 4 tab, thêm **Quy tắc thêm**); ban đầu chỉ trang Xem trước hiện, nút **Sao chép báo cáo** bị vô hiệu, ô tóm tắt/chi tiết hiện gợi ý; đổi tab bằng click thật hiện/ẩn đúng các control từng trang (legend, preview, details, protected label + memo).
  - Bấm **Xem trước** với đoạn mẫu (2 đoạn, 10 thay đổi): RichEdit chứa văn bản diff nội tuyến (`&` cũ + `và` mới, `"` cũ + `“`/`”` mới, `–` cũ + `-` mới, phẩy bị bỏ); chụp cửa sổ xác nhận màu đỏ gạch ngang/xanh; ô chi tiết có `Đoạn 1 — 5 thay đổi:` / `Đoạn 2 — 5 thay đổi:` với nhãn `[V03 — “&” → “và”] Trước: [&] → Sau: [và]`, `[V02 — nháy thẳng → nháy cong]`, `[V04 — bỏ phẩy trước “và”] Trước: [,] → Sau: [(trống)]`, `[V01 — gạch dài → gạch ngắn] Trước: [–] → Sau: [-]`; nút Sao chép bật.
  - Bấm **Sao chép báo cáo**: hộp thoại “Đã sao chép báo cáo vào clipboard.”; `Get-Clipboard` nhận báo cáo có tiêu đề `Gọt Chữ — Báo cáo xem trước`, tóm tắt, `CHI TIẾT THAY ĐỔI` (đúng các dòng Trước → Sau) và `VĂN BẢN SAU KHI GỌT` (văn bản cuối đã sạch `&`/phẩy/nháy cong, không còn ký tự cũ bị gạch).
  - Chọn preset **Tiểu luận APA**: bản xem trước bị xóa, nút Sao chép tắt, ô chi tiết về gợi ý; **Xem trước** lại → chi tiết có `[APA — khoảng số → gạch en dash] Trước: [-] → Sau: [–]` và mục `Thể thức dự kiến (APA 7):` với `• Đoạn 1 — đoạn thân bài APA`…; tab Chi tiết hiển thị đủ cả hai phần.
  - Tab **Từ điển bảo vệ**: sửa nội dung (2 mục) kích hoạt `EN_CHANGE` → bản xem trước bị xóa, nút Sao chép tắt; **Xem trước** lại → tóm tắt có “Từ điển bảo vệ: 2 từ/cụm luôn giữ nguyên.”
  - Tắt **Sửa ký tự & dấu câu** → bản xem trước bị xóa; **Xem trước** chỉ còn thể thức: tóm tắt ghi “Ký tự & dấu câu: đang tắt.”, chi tiết chỉ có mục `Thể thức dự kiến (APA 7):` (không còn dòng `Trước: […]`).
  - Giao diện tiếng Anh (`Options & Preview…`): legend “Green = added · Red strikethrough = removed · Up to 30,000 characters”, nút “Copy report”, chi tiết `Paragraph 1 — 5 change(s):`, `[V04 — remove comma before “và”] Before: [,] → After: [(empty)]`, `[V01 — long dash → short hyphen]`, báo cáo clipboard có `Gọt Chữ — Preview report` / `CHANGE DETAILS` / `TEXT AFTER NORMALIZATION`.
- **Quy tắc tùy chọn V06–V10** — kiểm chứng bằng automation (UIA + Win32 + Word COM + click tab + đọc clipboard) trên Word 365 64-bit: kịch bản tiếng Việt **30/30 mục đạt**, kịch bản tiếng Anh **7/7 mục đạt**:
  - Mở **Tùy chọn & Xem trước**: 4 tab (`TCM_GETITEMCOUNT = 4`); tab **Quy tắc thêm** hiện checkbox V06/V07/V08/V10 + combo V09, tất cả **mặc định tắt** (`BM_GETCHECK = 0`, V09 = 0/Giữ nguyên); các tab khác ẩn đúng trang.
  - **Xem trước khi tắt hết**: tài liệu mẫu 4 đoạn (câu có 2 space, space trước `:`, `...`, `hoà`, `ngày 5 tháng 1 năm 2026`, `( xem )`, 2 space cuối đoạn + 3 dòng gạch đầu dòng `•`, `▪`, `+`) chỉ bị đổi 2 nháy thẳng (`2 thay đổi: 2 nháy thẳng → nháy cong`), không có dòng “Quy tắc thêm:”, chi tiết chỉ có nhãn V02; khoảng trắng/`...`/ngày tháng giữ nguyên.
  - Bật V06, V07, V08, V10 + V09 **Kiểu mới**: bản xem trước bị xóa, nút Sao chép tắt; **Xem trước** → tóm tắt “Quy tắc thêm: V06, V07, V08, V09 kiểu mới, V10.” và “16 thay đổi: 2 nháy thẳng → nháy cong, 7 khoảng trắng thừa, 1 dấu ba chấm → …, 3 gạch đầu dòng → -, 1 vị trí dấu thanh, 2 ngày tháng → 05/01.”; chi tiết dạng token: `[V06] Trước: [··] → Sau: [·]`, `[V06] Trước: [·] → Sau: [(trống)]`, `[V02 + V09] Trước: ["hoà] → Sau: [“hòa]`, `[V02 + V07] Trước: [" ...  ] → Sau: [”… ]`, `[V10] Trước: [5] → Sau: [05]`, `[V10] Trước: [1] → Sau: [01]`, 3 dòng `[V08] Trước: [•]/[▪]/[+] → Sau: [-]`; báo cáo clipboard có văn bản cuối đúng `Anh nói: “hòa bình”… ngày 05 tháng 01 năm 2026 (xem)` + `- Mục một/‑hai/‑ba` và đủ nhãn V06–V10.
  - Đổi V09 sang **Kiểu cũ**: bản xem trước bị xóa; **Xem trước** → “Quy tắc thêm: V06, V07, V08, V09 kiểu cũ, V10.”, “15 thay đổi” (không có `vị trí dấu thanh`), văn bản cuối giữ `“hoà bình”`.
  - Chọn preset **Tiểu luận APA**: 4 checkbox + V09 tự về tắt/`Giữ nguyên`, nút Sao chép tắt; bật lại quy tắc → thanh PRESET chuyển `— Tùy chỉnh —`.
  - **Áp dụng** thật vào Word: hộp thoại **Kết quả** liệt kê đủ 5 loại (`7 khoảng trắng thừa`, `1 dấu ba chấm → …`, `3 gạch đầu dòng → -`, `1 vị trí dấu thanh`, `2 ngày tháng → 05/01`); đoạn 1 trong tài liệu thành `Anh nói: “hòa bình”… ngày 05 tháng 01 năm 2026 (xem)` (không còn space cuối đoạn — kiểm chứng nhánh `Range.Text = ""`) và 3 đoạn gạch đầu dòng thành `- Mục một`, `- Mục hai`, `- Mục ba` (kiểm chứng hunk chèn thuần `0` của V10); mở lại **Tùy chọn** thấy các quy tắc vẫn bật trong phiên.
  - Giao diện tiếng Anh: tiêu đề checkbox “V06 — Extra spaces”, “V07 — Ellipsis”, “V08 — Bullet markers”, “V10 — Decree 30 dates”, nhãn “V09 — Tone mark placement”; tắt máy mặc định; bật V06/V07/V10 + V09 new → “Extra rules: V06, V07, V09 new style, V10.”, “13 changes: 2 straight → curly quotes, 7 extra spaces, 1 three dots → …, 1 tone mark placement, 2 date zero-padding.”, chi tiết `[V10 — Decree 30 dates] Before: [5] → After: [05]`, `Before: [·] → After: [(empty)]`, báo cáo clipboard có văn bản cuối và nhãn V10.
- **Vùng mở rộng (footnote/endnote/hộp chữ/đầu-chân trang)** — kiểm chứng bằng automation (UIA + Win32 + Word COM + đọc clipboard) trên Word 365 64-bit: kịch bản tiếng Việt **36/36 mục đạt**, tiếng Anh **6/6 mục đạt**:
  - Tài liệu mẫu: bài chính 2 đoạn (có footnote ref + endnote ref trong đoạn 1 và footnote ref trong đoạn 2), 2 footnote (footnote 2 có 2 đoạn), 1 endnote, 1 hộp chữ 2 đoạn, nhóm 2 hộp chữ (`GroupItems`), header (Arial 10, canh phải) và footer (Calibri 9, canh trái) đã có nội dung; footnote 1 đặt cỡ 8 pt.
  - Mở Tùy chọn: checkbox **Sửa chữ trong đầu/chân trang có sẵn** tồn tại, mặc định **tắt**; **Xem trước** mặc định báo tóm tắt `Vùng mở rộng: chú thích chân trang: 3 đoạn, chú thích cuối trang: 1 đoạn, hộp chữ/hình khối: 4.` (không có đầu/chân trang), Chi tiết có `Chú thích chân trang 1/2 — …`, `Chú thích cuối trang 1 — …`, `Hộp chữ/hình khối N — …` và không có `Đầu trang`/`Chân trang`.
  - **Áp dụng** khi tùy chọn tắt: footnote 1/2 (kể cả nhiều đoạn), endnote, hộp chữ + nhóm đều được sửa ký tự (nháy cong, `&`→“và”, gạch dài→`-`, bỏ phẩy trước “và”); header/footer giữ nguyên; hộp thoại Kết quả có mục **VÙNG MỞ RỘNG** với 3/1/4 đoạn; **một `Undo(1)` khôi phục nguyên trạng mọi story** (bài chính, footnote, endnote, hộp chữ, nhóm hình, header/footer).
  - Bật tùy chọn header/footer (xóa xem trước, preset → `— Tùy chỉnh —`): Xem trước thêm `đầu/chân trang: 2 đoạn`; Chi tiết có `Đầu trang (mục 1) — …` + `Chân trang (mục 1) — …`; báo cáo clipboard có câu header/footer đã sửa; **Áp dụng** → header/footer chỉ đổi ký tự (`“xin chào” và A - B`, `“a” ... b - c`), **giữ nguyên Arial 10/canh phải, Calibri 9/canh trái, footnote 1 vẫn 8 pt**; một `Undo(1)` khôi phục cả chữ lẫn định dạng header/footer.
  - Chuẩn **APA 7** (sau khi Undo, bật lại tùy chọn header/footer vẫn giữ trong phiên): Xem trước báo `23 thay đổi: 22 nháy thẳng → nháy cong, 1 khoảng số → gạch en dash.`; endnote thành `“trích dẫn” & trang 45–67 – hết.` (giữ `&`, en dash), footnote/hộp chữ/header/footer giữ `&` và gạch dài, chỉ chuyển nháy cong; **Áp dụng** → bài chính thành Times New Roman 12 (APA layout) trong khi footnote vẫn 8 pt, header vẫn Arial 10/canh phải; Undo khôi phục nguyên trạng.
  - Giao diện tiếng Anh: checkbox “Fix text in existing headers/footers”, chi tiết `Footnote 1 — …`, `Text box/shape 1 — …`, `Header (section 1) — …`, `Footer (section 1) — …`, mục `EXTRA AREAS (FOOTNOTES, SHAPES, HEADERS/FOOTERS)`; áp dụng thành công.
  - Hồi quy: kịch bản tính năng 4 (29/29 + 7/7) và tính năng 5 (30/30 + 7/7) vẫn đạt; kiểm thử lõi 55/55 (gồm roundtrip `headersFooters` + tương thích `presets.txt` cũ thiếu khóa = tắt).
- **Gọt hàng loạt** — kiểm chứng bằng automation (UIA mở nút ribbon + Win32 đọc/điều khiển dialog + thao tác hộp thoại Open/Folder thật + Word COM kiểm tra tệp) trên Word 365 64-bit: kịch bản tiếng Việt **55/55 mục đạt**, tiếng Anh **11/11 mục đạt**:
  - Khởi tạo: dialog mở từ nút **Gọt hàng loạt…** trên tab Gọt Chữ; danh sách rỗng, trạng thái “Chưa chọn tệp.”, nút Gọt hàng loạt bị khóa; checkbox/combo/radio điền đúng thiết lập hiện tại (text/layout bật, header/footer + V06–V10 tắt, V09 giữ nguyên, Tự động, lưu bản sao); giao diện tiếng Anh đủ nhãn (`Batch normalize`, `Add files…`, `Fix text in existing headers/footers`, `Overwrite…`, `Done: N file(s) — X succeeded, Y failed.`).
  - Thêm tệp/thư mục: thêm 9 tệp `.docx` trong một lần chọn nhiều; tệp `.txt` bị bỏ qua; thêm trùng không nhân đôi; thư mục không đệ quy chỉ thêm tệp lớp ngoài (`07-root.docx`), bật đệ quy thêm `nested\08-nested.docx`; bỏ qua `~$…docx`, `.docm`; chọn nhầm thư mục không có `.docx` báo lỗi.
  - Chạy sao chép (Tự động nhận diện, mặc định): `01-general` → bản sao `-gotchu` đúng chuẩn Quy định chung (`“bạn” ... A, B và C - hết.`), giữ phông Arial 11 (không áp thể thức); `02-apa` (có “Tài liệu tham khảo”, DOI, trích dẫn, endnote) → nhận diện APA 7, bài chính Times New Roman 12, en dash `45–67` trong cả bài chính lẫn endnote, giữ `&`; `11-admin` (Quốc hiệu/Tiêu ngữ/Số) → nhận diện Hành chính, bài chính Times New Roman 14 (Quốc hiệu 13), nháy cong, `&`→“và”; `03-sach` → “không có thay đổi — bỏ qua”, không tạo bản sao; `04-hong.docx` (tệp văn bản giả) → lỗi “Không phải tệp .docx hợp lệ…”; `05-readonly` → sao chép thành công, bản sao không chỉ-đọc; `06-open` (đang mở trong Word) → lỗi “Tệp đang được mở trong Word…”; `10-header` → sao chép, header giữ nguyên khi tùy chọn header/footer tắt; tệp gốc không đổi (hash trước/sau); trạng thái `Xong: 11 tệp — 9 thành công, 2 lỗi.`
  - Ghi đè (Hành chính + V06/V07/V08/V10 + V09 kiểu mới + đầu/chân trang bật): bấm **Gọt hàng loạt** hiện xác nhận “Ghi đè sẽ thay thế trực tiếp 4 tệp gốc…”, chọn **No** → không tệp nào đổi (hash giữ nguyên, chưa có kết quả); bấm lại + **Yes** → `09-rules` và `01-general` được ghi đè đúng nội dung (`Đoạn thừa… ngày 05 tháng 01 năm 2026` / `- hòa, thủy khỏe - hết.`; `01` có thêm `…` do V07) + layout Times New Roman 14; `10-header` sửa header thành `Đầu trang: “x” và y - z` nhưng giữ nguyên Arial 10/in đậm/canh giữa; `05-readonly` bị từ chối “Tệp chỉ đọc — không thể ghi đè…”, giữ nguyên nội dung; trạng thái `Xong: 4 tệp — 3 thành công, 1 lỗi.`; nút **Xóa hết** làm trống danh sách + reset kết quả; **Đóng** đóng dialog; tài liệu người dùng đang mở không bị đổi.
  - Tiếng Anh: thêm 2 tệp, chạy sao chép → `✓ … → …-gotchu.docx (N replacements)`, `• … (no changes — skipped)`, tệp kết quả `Body says “hello” - done.`; hộp thoại xác nhận ghi đè tiếng Anh “Overwriting will replace 1 original file(s) directly…”, chọn **No** giữ nguyên tệp gốc.
  - Hồi quy khác: 55/55 kiểm thử lõi và các kịch bản tính năng 4/5/6 vẫn đạt trên cùng build.
- **Bộ cài native:** chọn ngôn ngữ vi/en đổi toàn bộ giao diện; hiển thị đúng phiên bản + kiến trúc Office ("Microsoft 365 (64-bit)" trên máy kiểm thử; logic map 12/14/15/16 → 2007/2010/2013/2016+ và đọc ProductName/ProductReleaseIds); khi lỗi kiểm tra cập nhật hiển thị cả nội dung lẫn mã lỗi (ví dụ 12029 → "Không kết nối được tới máy chủ (mã lỗi 12029)"); cài đặt ghi đúng DLL + registry cả 2 view (kiểm tra `InprocServer32` view 64 → `.x64.dll`, `WOW6432Node` → `.x86.dll`); gỡ cài đặt xóa đúng; từ chối khi Word đang mở.
- **Tự cập nhật native** (thử bằng feed local qua `GOTCHU_UPDATE_FEED`): thông báo bản mới → tải bộ cài 2.1.0 vào cùng thư mục → xác minh SHA-256 → bộ cài 2.0.0 tự đóng, tự xóa, mở bộ cài 2.1.0; helper tự xóa; bộ cài mới kiểm tra lại feed và báo đang dùng bản mới nhất.
- **TLS nội bộ (fallback):** kiểm tra với `GOTCHU_FORCE_TLS_FALLBACK=1` trên máy Windows 11: bộ cài bỏ qua WinHTTP, dùng mbedTLS gọi GitHub API thành công (`Bạn đang dùng phiên bản mới nhất (v2.0.0).`), tải file qua redirect `github.com → codeload.github.com` thành công (369.331 byte, tiến độ 100%) và luồng tự cập nhật tích hợp (feed giả trỏ asset HTTPS của GitHub) tải qua mbedTLS rồi thay thế bộ cài đúng như thật. Trên VM Windows 7 chưa cập nhật TLS 1.2, fallback này sẽ được kích hoạt tự động khi WinHTTP trả 12175.
- **CI** (`.github/workflows/ci.yml`): job `test-core` dựng tests với `build.ps1 -CoreOnly` rồi chạy 55 test; job `build` dựng add-in x86/x64 + bộ cài + zip và upload artifact (`Gotchu-Setup-<version>.exe`, `.sha256`, `Gotchu-<version>-win.zip`). Không cần Office PIAs trên runner.

## 7. Bảo mật

- Không dùng .NET, không obfuscate, mã nguồn mở; đăng ký per-user trong HKCU; không cần Admin.
- Add-in không có kết nối mạng tự động; chỉ mở trình duyệt theo thao tác người dùng.
- Bộ cài chỉ kết nối mạng để kiểm tra bản phát hành mới nhất trên GitHub API và tải bộ cài mới cùng `.sha256` (nếu có) từ GitHub Releases hoặc `GOTCHU_UPDATE_FEED`; không gửi dữ liệu người dùng.
- SHA-256 qua Windows CNG (`bcrypt.dll`), TLS qua WinHTTP (TLS 1.2) hoặc TLS nội bộ (mbedTLS 2.28.8 + CA gốc Mozilla nhúng sẵn, chỉ TLS 1.2, xác minh chuỗi chứng chỉ và hostname). Không dùng `eval`/script động; helper cập nhật chỉ là bản sao của bộ cài, chạy ẩn để chờ/xóa tệp cũ/mở tệp mới.
- Không ghi nội dung tài liệu vào log; log chỉ có sự kiện nạp/ngắt và lỗi kỹ thuật.
- `%LOCALAPPDATA%\Gotchu\protected-terms.txt` chỉ chứa danh sách từ/cụm do người dùng tự nhập cho Từ điển bảo vệ; không rời khỏi máy, bị xoá khi gỡ cài đặt.
- Khi lỗi giữa chừng sau khi đã ghi, add-in cố gắng `Undo(1)` (nếu Word hỗ trợ UndoRecord) để không để tài liệu ở trạng thái dở dang.
- Bộ cài và DLL chưa được ký số code-signing (trừ khi tự ký); xem `SECURITY.md`.

## 8. Build & phát hành

1. `src\native\version.h`: đặt phiên bản (ví dụ `2.7.0` / `2,7,0,0`). Quy ước: **tính năng mới → tăng minor** (2.6.0 → 2.7.0…), **sửa lỗi → tăng patch** (2.7.1…); luôn cập nhật `setup.manifest` (version 4 số) và tên tệp trong README/`docs/CAI-DAT.md`.
2. `scripts\build.ps1`: tìm `vcvarsall.bat` (qua `vswhere`), dựng `dist\Gotchu.Tests.exe` và `dist\Gotchu.AddIn.x86.dll` / `.x64.dll` (rc + cl, `/MT`, static CRT); `-CoreOnly` chỉ dựng tests.
3. `scripts\test.ps1`: chạy 55 kiểm thử lõi.
4. `scripts\build-setup.ps1`: gọi `build.ps1`, biên dịch `third_party\mbedtls\library\*.c` (x86, `/MT`) thành `mbedtls.lib`, rồi dựng `dist\Gotchu-Setup-<version>.exe` (x86, `/SUBSYSTEM:WINDOWS`, `/MANIFEST:NO` vì manifest nhúng qua `.rc`, nhúng payload x86/x64 + `cacert.pem`) + `.sha256`. Bộ cài hiện ~1,9 MB.
5. `scripts\package.ps1`: tạo `dist\Gotchu-<version>-win.zip` gồm Setup EXE, `.sha256`, DLL x86/x64, `install.ps1`, `uninstall.ps1`, `HUONG-DAN.txt`, `LICENSE`, `NOTICE.md`.
6. Tạo GitHub Release tag `v<version>`, đính kèm `Gotchu-Setup-<version>.exe`, `Gotchu-Setup-<version>.exe.sha256` (bắt buộc để bộ cài tự cập nhật) và `Gotchu-<version>-win.zip`.
7. Cập nhật `CHANGELOG.md`, `src\native\version.h` và chạy lại các bước trên khi phát hành phiên bản mới.
