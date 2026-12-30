# Quy ước làm việc trong repo Gọt Chữ

Tệp này ghi các quy ước bắt buộc cho mọi phiên làm việc/đóng góp (người và trợ lý AI). Đọc trước khi sửa mã, tài liệu hay phát hành.

## 1. Tăng phiên bản (bắt buộc)

| Loại thay đổi | Kiểu tăng | Ví dụ |
| --- | --- | --- |
| Có **tính năng mới** (thêm chức năng/nút/dialog/tài liệu mới…) | **minor** (`y` + 1, `z` = 0) | `2.2.0` → `2.3.0` |
| **Cập nhật nhỏ / hotfix / sửa lỗi** | **patch** (`z` + 1) | `2.2.0` → `2.2.1` |
| **Big update** (thay đổi lớn, viết lại, đổi kiến trúc/giao diện toàn bộ…) | **major** (`x` + 1, `y` = 0, `z` = 0) | `2.2.0` → `3.0.0` |

Khi tăng phiên bản, cập nhật đồng bộ:
- `src/native/version.h` (`MAJOR.MINOR.PATCH`, `GOTCHU_VERSION_STRING`, `WSTR`, `COMMA`, `DOTTED`).
- `src/native/setup/setup.manifest` (`version="x.y.z.0"`).
- `scripts/install.ps1` (`$version3 = 'x.y.z'`).
- `CHANGELOG.md` (mục `## [x.y.z] — YYYY-MM-DD`) và Release notes (cùng nội dung, thêm bảng **Tải về** có SHA-256).
- Build lại: `scripts\build.ps1` → `scripts\build_pdf_docs.py` (nếu sửa tài liệu nguồn) → `scripts\package.ps1`; xóa artifact bản cũ khỏi `dist\`; cập nhật tài liệu nhắc số phiên bản (`README*`, `docs\CAI-DAT.md`, `HUONG-DAN.txt` trong `package.ps1`…).

## 2. Định dạng CHANGELOG & Release notes (bắt buộc)

Ngắn gọn, **chỉ gạch đầu dòng**, mỗi dòng nêu **ý chính in đậm mở đầu** rồi mô tả ngắn (1–2 câu), không viết đoạn dài, không kể chi tiết kỹ thuật không cần thiết. Dùng đúng các mục theo thứ tự (bỏ mục nếu không có):

```markdown
## [x.y.z] — YYYY-MM-DD

### Thêm mới
- **Tên tính năng:** mô tả ngắn gọn lợi ích/cách dùng.

### Thay đổi
- **Đối tượng thay đổi:** mô tả ngắn gọn điều gì đổi.

### Sửa lỗi
- Mô tả lỗi đã sửa và kết quả đúng (một dòng).
```

- `CHANGELOG.md`: mỗi phiên bản một mục như trên (các phiên bản cũ cũng giữ kiểu gạch đầu dòng ngắn; chỉ liệt kê thay đổi chính). Có thể thêm `### Kiểm thử` 1 dòng tóm tắt số liệu kiểm thử nếu cần.
- **Release notes trên GitHub**: mở đầu `## Gọt Chữ x.y.z`, lặp lại đúng các mục `### Thêm mới` / `### Thay đổi` / `### Sửa lỗi` của mục CHANGELOG tương ứng, cuối cùng là bảng `### Tải về` (tên tệp + SHA-256 của `Gotchu-Setup-x.y.z.exe` và `Gotchu-x.y.z-win.zip`).
- Ghi chú phát hành trên GitHub (trường `body` của Release) chính là changelog mà bộ cài/add-in hiển thị khi cập nhật (`util::summarizeReleaseNotes` tóm tắt các dòng gạch đầu dòng) → **phải viết dạng gạch đầu dòng ngắn gọn** ngay trên GitHub, không dán đoạn văn dài.

## 3. Bộ phát hành

- `scripts\package.ps1` tạo trong `dist\`: `Gotchu-Setup-<ver>.exe`, `Gotchu-Setup-<ver>.exe.sha256`, `Gotchu-<ver>-win.zip`. Release tag `v<ver>`, đính kèm đủ 3 tệp (không cần tải DLL rời).
- Bộ cài & add-in tự cập nhật bằng cách tải `Gotchu-Setup-<ver>.exe` từ Release, xác minh `.sha256` và rút DLL nhúng trong bộ cài → không đổi tên/định dạng tệp Release.
- Không commit `dist/`, `samples/` (dữ liệu thử cá nhân) hay dữ liệu người dùng.

## 4. Tài liệu & mã

- Tài liệu chính cho người dùng văn phòng: `README.md`/`README.en.md` (ngắn, có ảnh), `docs/HUONG-DAN-SU-DUNG.md` + `.en.md` (có ảnh minh họa từng nội dung), `docs/QUY-TAC.md` + `.en.md`; tài liệu offline nhúng là PDF dựng từ các `.md` này bằng `scripts/build_pdf_docs.py` (ảnh tiếng Anh trong `docs/screenshots/en/`). Chi tiết kỹ thuật đặt ở `docs/KIEN-TRUC.md`.
- Credit “Chuẩn hóa thể thức” (Nguyễn Ngọc Tiến, ngoctien.id.vn): chỉ để ở chân bộ cài và tài liệu (`NOTICE.md`, README, docs), không đưa lên ribbon/menu/hộp thoại.
- `.ps1` có tiếng Việt: UTF-8 **có BOM**; C++ UTF-8 không BOM, build `/utf-8`; Markdown UTF-8 không BOM (trừ `docs/KIEN-TRUC.md` đang có BOM sẵn).
- Thêm chuỗi UI mới: thêm **cả vi và en** (`localization.cpp` cho add-in, `setup_strings.cpp` cho bộ cài).
- Khi sửa tài liệu nguồn (QUY-TAC/HUONG-DAN): chạy lại `python scripts\build_pdf_docs.py` rồi `scripts\build.ps1` + `scripts\package.ps1` (PDF được nhúng vào DLL/bộ cài).
- Kiểm thử: `dist\Gotchu.Tests.exe` (lõi, hiện 62 ca) + automation Word/bộ cài trong harness tạm; luôn chạy lại trước khi phát hành; cập nhật số liệu kiểm thử vào CHANGELOG/KIEN-TRUC.
- Không thêm dependency runtime mới (.NET, VC++ redist, thư viện ngoài); bám Win32 API có từ Windows 7.
