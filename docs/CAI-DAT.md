# Cài đặt & xử lý sự cố

Hướng dẫn này dành cho bản phát hành trên GitHub Pages tại `https://besuait.github.io/gotchu/`. Nếu bạn đổi tài khoản hoặc tên repo, xem [Đổi tên tài khoản hoặc repo](#6-đổi-tên-tài-khoản-hoặc-repo) trước.

## 1. Yêu cầu

| Thành phần | Yêu cầu |
| --- | --- |
| Microsoft Word | Word desktop bản mới (Microsoft 365, Word 2021/2019) trên Windows hoặc macOS; Word trên web dùng được một phần. |
| Tài khoản GitHub | Để lưu mã nguồn và bật GitHub Pages (repo công khai). |
| Trình duyệt | WebView2 (Windows) / WKWebView (macOS) có sẵn trong Word; cần Internet lần đầu để tải Office.js và trang add-in. |
| Không cần cài | Node.js, máy chủ riêng, tài khoản đám mây hay cơ sở dữ liệu. |

### Mức hỗ trợ theo nền tảng

| Nền tảng | Ký tự & dấu câu | Định dạng đoạn (phông, giãn dòng, thụt dòng, khối tiêu đề…) | Khổ giấy, lề | Tự thêm số trang |
| --- | --- | --- | --- | --- |
| Word desktop Windows (Microsoft 365 / 2019+) | ✅ | ✅ | ✅ (`WordApiDesktop 1.3`) | ✅ (`WordApi 1.5`) |
| Word desktop macOS bản mới | ✅ | ✅ | ✅ nếu máy hỗ trợ `WordApiDesktop 1.3` | ✅ nếu hỗ trợ `WordApi 1.5` |
| Word trên web | ✅ | ✅ | ❌ bỏ qua, có ghi chú | ❌ bỏ qua, có ghi chú |
| Word bản cũ trước `WordApi 1.3` | ❌ báo cần cập nhật | ❌ | ❌ | ❌ |

Khi thiếu API, Gọt Chữ **không làm gì sai**: phần không hỗ trợ được bỏ qua và ghi rõ trong mục ghi chú của kết quả.

## 2. Đưa lên GitHub Pages

1. Tạo repo công khai tên `gotchu` trong tài khoản GitHub của bạn.
2. Đẩy toàn bộ mã nguồn lên nhánh `main`:

   ```bash
   git init -b main            # nếu thư mục chưa phải repo git
   git add .
   git commit -m "feat: Gọt Chữ 1.0.0"
   git remote add origin https://github.com/BeSuaIT/gotchu.git
   git push -u origin main
   ```

3. Trên GitHub: **Settings → Pages → Build and deployment → Source = GitHub Actions**.
4. Mở tab **Actions**, đợi workflow **Deploy GitHub Pages** chạy xong (workflow chạy `npm ci`, `npm test`, `npm run typecheck`, `npm run build` rồi deploy `dist/`).
5. Kiểm tra `https://besuait.github.io/gotchu/` hiển thị trang **Gọt Chữ** với chế độ xem trước và 3 mẫu văn bản.

> GitHub Pages có thể mất 1–2 phút để phát hành lần đầu. Nếu 404, xem lại mục Source đã chọn **GitHub Actions** chưa và workflow Pages đã thành công chưa.

## 3. Cài add-in vào Word

### Windows (Word desktop)

1. Tải [`manifest.xml`](https://github.com/BeSuaIT/gotchu/blob/main/manifest.xml) — bấm **Raw** rồi lưu thành tệp `manifest.xml` (không lưu thành `.txt` hoặc `.html`).
2. Mở Word → tab **Home** → nút **Add-ins** (biểu tượng lưới đỏ) → **More Add-ins** / **My Add-ins**.
3. Trong cửa sổ Office Add-ins, chọn **Upload My Add-in** (hoặc **Manage My Add-ins → Upload My Add-in**), chọn `manifest.xml` vừa tải.
4. Đóng cửa sổ Add-ins. Nhóm **Gọt Chữ** xuất hiện trên tab **Home**; bấm **Mở Gọt Chữ**.
5. Nếu chưa thấy nhóm trên ribbon, mở lại **Home → Add-ins** và chọn biểu tượng **Gọt Chữ** trong danh sách.

### macOS (Word desktop)

1. Tải `manifest.xml` như trên.
2. Mở Word → **Insert → Add-ins → My Add-ins → Upload My Add-in** (tên menu có thể khác nhẹ theo phiên bản).
3. Chọn `manifest.xml`, sau đó mở add-in từ danh sách **My Add-ins** hoặc nút trên ribbon.

### Word trên web

1. Mở tài liệu trên Word for the web.
2. **Insert → Add-ins → More Add-ins → My Add-ins → Upload My Add-in**, chọn `manifest.xml`.
3. Add-in chạy được phần ký tự, dấu câu và định dạng đoạn; phần khổ giấy/lề/số trang sẽ được bỏ qua kèm ghi chú.

> Tên menu có thể thay đổi giữa các phiên bản Word và ngôn ngữ giao diện. Điểm cốt lõi là tìm mục **Upload My Add-in** / **Tải lên add-in của tôi** trong cửa sổ quản lý add-in.

## 4. Kiểm tra nhanh sau khi cài

1. Mở một tài liệu Word mới, dán đoạn:

   ```text
   Sở Kế hoạch & Đầu tư nói: "Chúng tôi chọn A, B, và C – không phải D".
   ```

2. Bấm **Mở Gọt Chữ** → chọn **Quy định chung** → bấm **Xem trước**.
   Kết quả mong đợi: `Sở Kế hoạch và Đầu tư nói: “Chúng tôi chọn A, B và C - không phải D”.`
3. Bấm **Gọt tài liệu** để áp dụng; kết quả trong tài liệu phải giống bản xem trước.

## 5. Cập nhật sau khi sửa mã nguồn

1. Commit và push lên `main`; workflow Pages tự dựng lại `dist/`.
2. Trong Word, đóng task pane (nút ×) rồi mở lại **Mở Gọt Chữ**; nếu vẫn thấy bản cũ, đóng hẳn Word và mở lại.
3. Nếu đổi `manifest.xml` (URL, tên, icon): gỡ add-in cũ trong **Home → Add-ins** (chuột phải → Remove) rồi tải lên `manifest.xml` mới. Có thể cần xóa cache add-in trong `%LOCALAPPDATA%\Microsoft\Office\16.0\Wef\` nếu Word vẫn giữ manifest cũ — chỉ xóa khi đã đóng Word và chỉ khi cần thiết.

## 6. Đổi tên tài khoản hoặc repo

Các URL trong `manifest.xml` được tính sẵn cho `https://besuait.github.io/gotchu/`. Nếu repo của bạn nằm ở địa chỉ khác, thực hiện:

1. Thay **toàn bộ** `https://besuait.github.io/gotchu/` trong `manifest.xml` bằng URL Pages mới, ví dụ `https://tenban.github.io/ten-repo/`.
2. Thay `https://besuait.github.io` trong `<AppDomains>` bằng origin mới, ví dụ `https://tenban.github.io`.
3. Cập nhật `SupportUrl` và `GetStarted.LearnMoreUrl` nếu muốn trỏ về repo mới.
4. Nên tạo `<Id>` GUID mới để Word coi đây là add-in riêng (không bắt buộc nếu bạn chỉ dùng một bản):

   ```powershell
   [guid]::NewGuid().ToString()
   ```

5. Cập nhật hằng `SITE_BASE` trong `scripts/build.mjs` (dùng để kiểm tra URL manifest) và các liên kết trong `README.md`/trang cài đặt nếu cần.
6. Chạy `npm run verify`; lỗi kiểm tra URL manifest sẽ chỉ ra tệp/đường dẫn chưa khớp.
7. Push lại và cài `manifest.xml` mới vào Word.

## 7. Sideload để phát triển

Khi đang sửa giao diện/logic, bạn không cần push lên GitHub Pages mỗi lần. Có thể dùng manifest local trỏ về `https://localhost:3443/`.

### 7.1. Chuẩn bị chứng chỉ HTTPS local

Office Add-in yêu cầu HTTPS kể cả với localhost. Bộ công cụ Microsoft có thể tạo chứng chỉ tin cậy:

```bash
npx office-addin-dev-certs install
```

Lệnh này tạo chứng chỉ trong `~/.office-addin-dev-certs/` (`localhost.crt`, `localhost.key`) và tin cậy chúng cho người dùng hiện tại.

### 7.2. Chạy máy chủ HTTPS và tạo manifest local

```bash
npm run build
npm run serve:https        # https://localhost:3443/ — đọc chứng chỉ trong ~/.office-addin-dev-certs
npm run manifest:local     # tạo dist/manifest.local.xml trỏ về https://localhost:3443/
```

### 7.3. Đăng ký manifest local với Word (Windows)

Đóng Word, sau đó trong PowerShell:

```powershell
$id = '7235db5e-03bb-44f9-939e-f3517d778744'
$manifest = (Resolve-Path '.\dist\manifest.local.xml').Path
New-Item -Path 'HKCU:\SOFTWARE\Microsoft\Office\16.0\Wef\Developer' -Force | Out-Null
New-ItemProperty -Path 'HKCU:\SOFTWARE\Microsoft\Office\16.0\Wef\Developer' -Name $id -Value $manifest -PropertyType String -Force | Out-Null
```

Mở Word → **Home → Add-ins → Developer Add-ins → Gọt Chữ**. Sau khi phát triển xong, gỡ đăng ký:

```powershell
Remove-ItemProperty -Path 'HKCU:\SOFTWARE\Microsoft\Office\16.0\Wef\Developer' -Name '7235db5e-03bb-44f9-939e-f3517d778744' -ErrorAction SilentlyContinue
```

Trên macOS, tạo liên kết mềm trong `~/Library/Containers/com.microsoft.Word/Data/Documents/wef/` trỏ tới `dist/manifest.local.xml`. Nếu không muốn dùng registry, có thể dùng `npx office-addin-debugging start dist/manifest.local.xml desktop` (công cụ của Microsoft) với máy chủ HTTPS đang chạy.

> Manifest local dùng cùng GUID với manifest phát hành. Khi chuyển lại bản GitHub Pages, hãy xóa đăng ký registry ở trên rồi tải `manifest.xml` thật lên Word.

## 8. Xử lý sự cố

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
| --- | --- | --- |
| Bấm **Mở Gọt Chữ** nhưng khung bên phải trắng/404 | GitHub Pages chưa deploy hoặc URL trong manifest khác thực tế | Kiểm tra workflow Pages, mở thử `https://besuait.github.io/gotchu/index.html`; đối chiếu URL trong manifest. |
| Trong **Add-ins** không thấy **Gọt Chữ** | Chưa tải đúng `manifest.xml`, hoặc Word chưa nhận add-in | Tải lại tệp thô (Raw) đúng định dạng XML; khởi động lại Word; kiểm tra **My Add-ins**. |
| Badge ghi **Word cần cập nhật** | Word thiếu `WordApi 1.3` | Cập nhật Microsoft Word lên bản mới hơn. |
| Không đổi được khổ giấy/lề | Đang dùng Word trên web hoặc host thiếu `WordApiDesktop 1.3` | Dùng Word desktop; hoặc chấp nhận kết quả có ghi chú bỏ qua trang/lề. |
| Không thấy số trang được thêm | Header/footer đã có nội dung; tài liệu nhiều section; thiếu `WordApi 1.5` | Đọc ghi chú trong kết quả. Với tài liệu nhiều section, Gọt Chữ cố ý giữ nguyên header/footer. |
| Báo lỗi **“Không tìm thấy đoạn ký tự cần sửa…”** | Ký tự cần đổi nằm trong field/content control đặc biệt mà Word search không trả về | Gọt Chữ dừng trước khi ghi để tránh sửa nhầm. Chuyển field/content control đó thành văn bản thường hoặc sửa tay, rồi chạy lại. |
| Câu có `&` tiếng Anh bị đổi thành “và” (hoặc ngược lại) | Quy tắc nhận diện tên riêng tiếng Anh là heuristic | Dùng **Xem trước** để kiểm tra; sửa tay trường hợp đặc biệt; báo lỗi kèm câu ví dụ (đã ẩn thông tin nhạy cảm). |
| Dấu nháy bị đóng/mở sai trong đoạn có nhiều trích dẫn lồng phức tạp | Trạng thái nháy là heuristic theo ngữ cảnh | Kiểm tra lại đoạn đó; tách câu hoặc dùng **Xem trước** trước khi áp dụng; báo lỗi. |
| `Ctrl+Z` không trả lại nguyên trạng sau khi đổi thể thức | Word không ghi nhận mọi thay đổi định dạng/trang của add-in vào cùng một bước hoàn tác | Dùng bản sao đã lưu trước khi Gọt (**File → Save a Copy**). Với thao tác chỉ sửa ký tự, `Ctrl+Z` thường hoạt động. |
| Task pane trông như trang web demo, không có nút áp dụng vào Word | Đang mở trang ngoài Word (hoặc Office.js chưa tải kịp trong 1,8 giây) | Mở add-in từ bên trong Word; kiểm tra kết nối mạng tới `appsforoffice.microsoft.com`. |
| Giao diện cũ sau khi cập nhật | WebView cache hoặc manifest cũ | Đóng hẳn Word rồi mở lại; gỡ và tải lại manifest nếu cần. |

## 9. Gỡ cài đặt

- Trong Word: **Home → Add-ins** → chuột phải vào **Gọt Chữ** → **Remove**.
- Nếu đã sideload bằng registry: xóa giá trị theo GUID trong `HKCU:\SOFTWARE\Microsoft\Office\16.0\Wef\Developer` như mục 7.3.

## 10. Quyền riêng tư & bảo mật

- Không có máy chủ ứng dụng, không có API backend, không thu thập analytics hay dữ liệu người dùng.
- Mã nguồn tĩnh được phục vụ bởi GitHub Pages; nội dung tài liệu Word **không rời khỏi máy** trừ khi bạn tự chia sẻ tệp.
- Office.js được tải từ `https://appsforoffice.microsoft.com/lib/1/hosted/office.js` (CDN chính thức của Microsoft). Trang không tải thêm script bên thứ ba nào khác.
- Add-in chỉ xin quyền `ReadWriteDocument` để đọc và sửa tài liệu đang mở; không có quyền truy cập tệp hay mạng ngoài phạm vi trang tĩnh.
- Khi báo lỗi trên GitHub Issues, hãy xóa thông tin cá nhân, bí mật công vụ và nội dung nhạy cảm khỏi văn bản mẫu.
