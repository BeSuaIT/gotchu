# Đóng góp cho Gọt Chữ

Cảm ơn bạn quan tâm! Mọi đóng góp — báo lỗi, đề xuất quy tắc, sửa chính tả, cải thiện giao diện ribbon/hộp thoại, thêm kiểm thử — đều được hoan nghênh.

## Trước khi bắt đầu

- Đọc [`docs/QUY-TAC.md`](docs/QUY-TAC.md) để nắm Gọt Chữ **tự động** làm gì và **cố ý không** làm gì.
- Kiểm tra [Issues](https://github.com/BeSuaIT/gotchu/issues) xem vấn đề đã được báo chưa.
- Không đăng thông tin cá nhân, bí mật công vụ hoặc văn bản nhạy cảm trong issue/PR. Dùng ví dụ giả lập.

## Báo lỗi

Dùng mẫu **Bug report** khi tạo issue. Ghi rõ:

- Phiên bản Windows (7/8.1/10/11, 32-bit hay 64-bit), phiên bản Microsoft Word (2007/2010/2013/2016/2019/2021/365, 32-bit hay 64-bit) và phiên bản Gọt Chữ (xem **File → Options → Add-ins** hoặc `HKCU\Software\BeSuaIT\Gotchu\InstalledVersion`). Kiểm tra add-in đã có trong **File → Options → Add-ins → Manage: COM Add-ins → Go…** chưa.
- Chuẩn đang chọn (Tự động / Quy định chung / Hành chính NĐ 30 / APA 7), phạm vi (toàn bộ / vùng chọn — nút **Chỉ vùng chọn** đang bật hay tắt), các tùy chọn bật/tắt.
- Văn bản đầu vào **đã ẩn thông tin nhạy cảm** (đoạn ngắn), kết quả mong đợi và kết quả thực tế; thông báo lỗi (nếu có).
- Nếu có thể, đính kèm các dòng cuối của `%LOCALAPPDATA%\Gotchu\addin.log` (log chỉ có sự kiện nạp và lỗi kỹ thuật, không có nội dung tài liệu).

## Đề xuất quy tắc hoặc tính năng

Dùng mẫu **Feature request**. Với quy tắc mới hoặc sửa quy tắc, ghi rõ:

- Quy tắc thuộc chuẩn nào (Quy định chung Vxx, Nghị định 30 Hxx, APA 7).
- Nguồn: điều/khoản/phụ lục của Nghị định 30/2020/NĐ-CP, hướng dẫn chính thức của APA Style, hoặc quy định của trường/tạp chí (kèm liên kết).
- Ví dụ **trước → sau** (ít nhất 2–3 câu, gồm cả trường hợp tiếng Anh/trích dẫn nếu liên quan).
- Quy tắc có nên tự động hóa trong add-in không, hay chỉ nên hướng dẫn trong skill văn bản? Nguyên tắc: chỉ tự động hóa khi xác định được chắc chắn từ ký tự/dấu câu; việc cần ngữ cảnh (viết hoa tên riêng, bố cục bảng, nội dung trích dẫn) để cho skill/người dùng.

## Kiến trúc & quy ước mã nguồn

Toàn bộ add-in và bộ cài là **native C++ (Win32/COM)**, không dùng .NET Framework, không dùng Office PIAs.

- `src/native/core/` — logic thuần C++ (Normalizer, Diff, Detector, FormatPlanner), không phụ thuộc Word/Win32 COM. Chuỗi là `std::wstring` (UTF-16).
- `src/native/addin/` — COM Add-in: `addin.cpp` (COM object, ribbon callbacks qua IDispatch), `word_adapter.cpp` (late binding Word), `dialogs.cpp` (Win32 dialog), `localization.cpp` (chuỗi vi/en), `dispatch.cpp`, `log.cpp`, `resources/`.
- `src/native/setup/` — bộ cài native: `setup_ui.cpp`, `installer.cpp`, `update.cpp`, `tls_client.cpp` (HTTPS dự phòng bằng mbedTLS + CA nhúng), `setup_strings.cpp`, `setup.rc`, `setup.manifest`, `resources/cacert.pem`.
- `third_party/mbedtls/` — mã nguồn mbedTLS 2.28.8 (Apache-2.0) dùng riêng cho TLS dự phòng của bộ cài; giữ nguyên `LICENSE`, không thêm vào add-in.
- `src/native/common/` — tiện ích dùng chung (`util`, `ui`).
- `src/native/tests/tests.cpp` — bộ kiểm thử lõi (hiện 62 test).
- `src/native/version.h` — phiên bản tập trung; không sửa cứng số phiên bản ở nơi khác.
- `skill/` — skill văn bản độc lập (chỉ Markdown); sửa quy tắc trong add-in thì cập nhật cả skill/tài liệu tương ứng.

### Môi trường & lệnh build

Cần **Visual Studio Build Tools** (hoặc Visual Studio 2019/2022) có workload **Desktop development with C++** (MSVC + Windows SDK). Không cần Microsoft Office, .NET SDK hay Node.js.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1               # tests + add-in x86 & x64
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -CoreOnly     # chỉ tests (không cần add-in)
powershell -ExecutionPolicy Bypass -File scripts\test.ps1                # 62 kiểm thử lõi
powershell -ExecutionPolicy Bypass -File scripts\build-setup.ps1         # dist\Gotchu-Setup-<version>.exe + .sha256
powershell -ExecutionPolicy Bypass -File scripts\install.ps1             # cài thử vào Word (HKCU, cần PowerShell 5.1)
powershell -ExecutionPolicy Bypass -File scripts\package.ps1             # đóng gói zip phát hành (gồm bộ cài)
```

- **Không thêm dependency runtime mới** (không .NET, không VC++ redistributable, không thư viện ngoài): mọi thứ dùng Win32 API có từ **Windows 7** và static CRT `/MT`. Ngoại lệ duy nhất là mbedTLS 2.28.8 (mã nguồn trong `third_party/mbedtls/`) làm TLS dự phòng cho bộ cài để vượt lỗi TLS 1.2 trên Windows 7/8 cũ; nếu nâng cấp mbedTLS, cập nhật cả `LICENSE`, `NOTICE.md` và chạy lại kiểm thử fallback (`GOTCHU_FORCE_TLS_FALLBACK=1`). Tránh API chỉ có trên Windows 8/8.1/10+ (ví dụ `GetSystemTimePreciseAsFileTime`, `GetTempPath2W`, `PathCch*`); nếu cần, kiểm tra bằng `dumpbin /imports`.
- **Khi sửa quy tắc ký tự/dấu câu:** cập nhật đồng thời `src/native/core/normalizer.cpp`, `src/native/tests/tests.cpp` (ca đúng, ca biên, idempotent), bảng quy tắc trong `skill/SKILL.md`, `docs/QUY-TAC.md` và (nếu là APA) `skill/references/apa-7.md`.
- **Khi sửa thể thức:** cập nhật `src/native/core/format_planner.cpp`, `src/native/tests/tests.cpp`, `docs/QUY-TAC.md`, và tài liệu tương ứng trong `skill/references/`.
- **Khi sửa `word_adapter.cpp` hoặc ribbon:** giữ nguyên nguyên tắc an toàn:
  - đọc và kiểm tra toạ độ `Range` trước khi ghi (fail-closed);
  - mọi thay đổi nằm trong một `UndoRecord` “Gọt Chữ” khi Word hỗ trợ; **không được để lỗi trên Word 2007** (không có UndoRecord — phải tiếp tục ghi bình thường và báo `UndoGrouped = false`);
  - không đụng header/footer có nội dung; không tự thêm số trang nếu nhiều section;
  - trạng thái dùng chung giữa các callback phải là biến toàn cục trong DLL (Word có thể tạo nhiều instance COM);
  - `WordAdapter` chỉ dùng late binding `IDispatch` (không thêm phụ thuộc PIA/typelib);
  - ribbon giữ namespace `http://schemas.microsoft.com/office/2006/01/customui` + `loadImage`/`image` để chạy trên Word 2007; callback qua IDispatch (`OnRibbonLoaded`, `GetPressed`, `LoadImage`, `OnAction`, `OnToggle`).
- **Khi sửa bộ cài:** phải ghi/xóa registry ở **cả hai view** (64-bit và 32-bit) vì bộ cài là tiến trình 32-bit; add-in phải được đăng ký bằng DLL đúng kiến trúc (x64 → view 64, x86 → view 32/WOW6432Node). Dùng đường dẫn tương đối 96 DPI và scale qua `ui::sx/sy`.
- **Chuỗi giao diện:** add-in dùng `src/native/addin/localization.cpp` (vi/en); bộ cài dùng `src/native/setup/setup_strings.cpp` (vi/en). Thêm chuỗi mới phải thêm cho **cả hai** ngôn ngữ, ngắn gọn để không bị cắt trên form. Dialog dùng `SS_NOPREFIX` cho nhãn; text checkbox/radio/button có `&` phải nhân đôi `&&` (hàm `escapeAmp`).
- **Tệp `.ps1` chứa tiếng Việt phải lưu UTF-8 có BOM** để Windows PowerShell 5.1 đọc đúng; tệp C++ lưu UTF-8 (không BOM) và biên dịch với `/utf-8`. Không commit `dist/`, tệp cá nhân hoặc dữ liệu người dùng thật.
- **Commit message:** mô tả ngắn gọn ở thể mệnh lệnh hoặc Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`…), không bắt buộc.

## Tăng phiên bản & viết CHANGELOG / Release notes

- **Có tính năng mới** → tăng **minor** (vd `2.2.0` → `2.3.0`).
- **Cập nhật nhỏ / hotfix / sửa lỗi** → tăng **patch** (vd `2.2.0` → `2.2.1`).
- **Big update** (thay đổi lớn, viết lại, đổi kiến trúc/UI toàn bộ) → tăng **major** (vd `2.2.0` → `3.0.0`).
- Cập nhật đồng bộ `src/native/version.h`, `setup.manifest`, `scripts/install.ps1`, `CHANGELOG.md`, Release notes. Quy ước chi tiết và mẫu trình bày: [`AGENTS.md`](AGENTS.md) mục 1–2.
- **CHANGELOG & Release notes** viết ngắn gọn theo gạch đầu dòng: `## [x.y.z] — YYYY-MM-DD` rồi `### Thêm mới`, `### Thay đổi`, `### Sửa lỗi`; mỗi dòng mở đầu bằng **ý chính in đậm**, không viết đoạn dài. Release notes trên GitHub dùng đúng các mục đó, cuối cùng thêm bảng `### Tải về` kèm SHA-256.

## Thử nghiệm trong Word

1. Đóng hẳn Word trước khi chạy bộ cài hoặc `install.ps1` (DLL trong `%LOCALAPPDATA%\Gotchu` bị khóa nếu Word đang mở).
2. Mở lại Word; kiểm tra tab **Gọt Chữ** (và menu **Thông tin**) ở cả hai ngôn ngữ (`HKCU\Software\BeSuaIT\Gotchu\Language` = `vi`/`en`, hoặc biến môi trường `GOTCHU_LANG`).
3. Dùng tài liệu nháp; thử ít nhất: Gọt nhanh trên văn bản hành chính, APA 7 trên bài mẫu, Quy định chung trên văn bản có bảng, bật/tắt **Chỉ vùng chọn**, Tùy chọn & Xem trước (cả tiếng Việt/tiếng Anh), và `Ctrl+Z` sau mỗi lần Gọt (phải trả lại nguyên trạng trong một lần — trừ Word 2007).
4. Ghi lại kết quả kiểm chứng vào `docs/KIEN-TRUC.md` mục 6 nếu bạn thêm hành vi mới.

## Thử nghiệm bộ cài & tự cập nhật

- Chạy `scripts\build-setup.ps1` rồi mở `dist\Gotchu-Setup-<version>.exe`: đổi ngôn ngữ, cài đặt, gỡ cài đặt; xác nhận registry `HKCU` ở cả hai view (`...\CLSID\...\InprocServer32` và `...\WOW6432Node\CLSID\...\InprocServer32`) trỏ đúng DLL x64/x86, `%LOCALAPPDATA%\Gotchu` có đủ hai DLL, và bộ cài từ chối khi Word đang mở.
- Kiểm tra Word 32-bit nếu có: cài bộ cài rồi mở Word 32-bit (hoặc thử `C:\Windows\SysWOW64\WindowsPowerShell\v1.0\powershell.exe` → `New-Object -ComObject Gotchu.WordAddIn` để xác nhận COM 32-bit nạp được DLL x86).
- Tự cập nhật: đặt biến môi trường `GOTCHU_UPDATE_FEED` trỏ tới URL trả JSON cùng định dạng GitHub Releases API (gồm `tag_name` mới hơn và asset `Gotchu-Setup-<version>.exe` + `.sha256`). Có thể chạy một HTTP server cục bộ; nhớ đóng server sau khi thử. Chỉ dùng tệp giả lập cho tới khi bản phát hành thật được tạo.
- Không đăng bộ cài chưa được kiểm tra lên Releases; bản phát hành cần đính kèm `.sha256` để bộ cài tự xác minh khi cập nhật.

## Giấy phép đóng góp

Khi gửi pull request, bạn đồng ý đóng góp của mình được phát hành theo **CC BY-NC 4.0** như toàn bộ dự án. Nếu đóng góp chứa nội dung phỏng theo nguồn khác, hãy ghi rõ nguồn và giấy phép tương thích.

## Ghi công

Người đóng góp sẽ được ghi nhận trong lịch sử commit/PR và (nếu đóng góp đáng kể) trong `NOTICE.md` hoặc phần ghi công của bản phát hành.
