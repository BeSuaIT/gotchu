# Kiến trúc

## 1. Tổng quan

Gọt Chữ là **ứng dụng web tĩnh chạy trong task pane của Microsoft Word** (Office Add-in) kèm **skill văn bản độc lập**. Không có bundler, không có framework, không có dependency runtime, không có backend.

```text
┌──────────────────────── Microsoft Word (desktop / web) ───────────────────────┐
│  Ribbon: Home → nhóm “Gọt Chữ” → nút “Mở Gọt Chữ”                          │
│        │  ShowTaskpane (manifest.xml)                                        │
│        ▼                                                                     │
│  Task pane WebView (index.html + taskpane.css + taskpane.js)                │
│    ├─ chọn chuẩn / phạm vi / tùy chọn                                        │
│    ├─ gọi core/ (thuần JS): detect, normalize, diff, format-plan            │
│    └─ gọi word-adapter.js ──► Office.js / Word JavaScript API               │
│                                   │ đọc & ghi tài liệu đang mở              │
│                                   ▼                                          │
│                         word-test.docx (body, bảng, section, header…)        │
└──────────────────────────────────────────────────────────────────────────────┘
```

- **Hosting:** GitHub Pages phục vụ thư mục `dist/` tĩnh (nhánh `main` → workflow `pages.yml`).
- **Office.js:** tải từ `https://appsforoffice.microsoft.com/lib/1/hosted/office.js`; mọi thao tác tài liệu đi qua `Word.run`.
- **Skill văn bản:** `skill/` chỉ gồm Markdown, không được add-in gọi lúc chạy; là sản phẩm song song cho trí tuệ nhân tạo soạn/rà văn bản.

## 2. Các module

| Tệp | Vai trò | Phụ thuộc |
| --- | --- | --- |
| `src/core/normalize.js` | Quy tắc ký tự & dấu câu: V01–V05, quy tắc APA (nháy, en dash khoảng số). Trả `{ text, counts }`. Hàm chính: `normalizeText`, `normalizeBlock`. | Không (chỉ JS thuần) |
| `src/core/detect.js` | Nhận diện heuristic `general` / `admin` / `apa` theo điểm tín hiệu; `foldVietnamese`. | Không |
| `src/core/diff.js` | Myers diff theo ký tự → `Hunk[]`; `applyHunksToRuns` dùng trong kiểm thử/công cụ. | Không |
| `src/core/format-plan.js` | Hằng số trang (`PAGE_LAYOUTS`), mô tả (`LAYOUT_GUIDES`), `planAdminLayout`, `planApaLayout`, nhãn khối. | `detect.js` |
| `src/word-adapter.js` | Cầu nối Word: đọc văn bản, tìm range, thay/xóa, định dạng đoạn, đặt trang, header số trang. Kiểm tra capability. | `core/*`, Office.js |
| `src/taskpane.js` | Điều khiển UI, trạng thái, gọi adapter, xem trước, chế độ demo ngoài Word, thông báo lỗi. | `core/*`, `word-adapter.js` |
| `src/index.html`, `src/taskpane.css` | Giao diện task pane & trang demo. | — |
| `src/commands.html`, `src/commands.js` | Function file tối giản cho add-in command `ShowTaskpane`. | Office.js |
| `manifest.xml` | Manifest Office Add-in (XML canonical), URL trỏ GitHub Pages. | — |
| `scripts/build.mjs` | Dựng `dist/`, kiểm tra URL manifest & tham chiếu nội bộ. | Node |
| `scripts/serve.mjs` | Máy chủ tĩnh HTTP/HTTPS local. | Node |
| `scripts/make-local-manifest.mjs` | Sinh `dist/manifest.local.xml` cho phát triển. | Node |

### 2.1. Luồng dữ liệu khi bấm “Gọt tài liệu”

1. `taskpane.js` xác thực tùy chọn; nếu chuẩn là **Tự động**, gọi `readTargetText(scope)` để lấy văn bản và chạy `detectStandard`.
2. Gọi `applyToWord({ standard, scope, applyText, applyLayout })` trong một `Word.run`.
3. Adapter đọc (chỉ đọc) trong nhiều bước `context.sync`:
   - `root.text` để kiểm tra rỗng và lấy văn bản;
   - `root.paragraphs` (Body/Range paragraphs; từ WordApi 1.3 gồm cả đoạn trong bảng);
   - với từng đoạn: `text`, và nếu cần định dạng: `alignment`, `tableNestingLevel`, (APA) `font/bold`;
   - nếu đặt trang: `sections`, các header/footer primary + first page;
   - với các đoạn có thay đổi: `paragraph.getRange().start` và `paragraph.search(oldSub)` cho từng chuỗi cũ duy nhất, nạp `items/start,items/end,items/text`.
4. Tính toán thuần trong bộ nhớ:
   - `normalizeText` cho từng đoạn (nếu bật sửa ký tự);
   - `diffHunks` cho các đoạn thay đổi;
   - `planAdminLayout` hoặc `planApaLayout` trên thông tin đoạn (kể cả đoạn trong bảng — sẽ bỏ qua định dạng bố cục).
5. Xếp hàng ghi (không sync ngay):
   - sửa ký tự: duyệt hunk theo thứ tự giảm dần `(paragraphIndex, start)`, `range.insertText(newText, 'Replace')` hoặc `range.delete()`;
   - định dạng: `root.font.*`, rồi từng đoạn `alignment`, `firstLineIndent`, `leftIndent`, `rightIndent`, `lineSpacing`, `spaceBefore`, `spaceAfter`, `font.*`;
   - trang: `section.pageSetup.*` cho từng section;
   - header: nếu đủ điều kiện, đặt paragraph number trong primary header bằng `insertField('End', Word.FieldType.page)`.
6. `await context.sync()` một lần cuối; trả về `ApplySummary` gồm `counts`, số đoạn sửa, số vị trí thay, `layoutCounts`, `notes`.
7. `taskpane.js` hiển thị kết quả; không đóng task pane.

### 2.2. Vì sao dùng `Range.search` thay vì sửa `runs`?

Word JavaScript API **không có đối tượng `Run`** (tính đến bộ API hiện hành). Cách duy nhất để sửa một phần đoạn mà không làm mất định dạng in đậm/nghiêng xung quanh là tác động lên các `Range` con. `Paragraph.search` trả về `Range` cho từng lần xuất hiện của chuỗi cũ; Gọt Chữ lọc theo `range.text` khớp chính xác, ưu tiên khớp theo toạ độ tuyệt đối (`paragraphRange.start + hunk.start`), rồi thay/xóa. Vì các hunk không chồng lấn và được xử lý từ cuối về đầu, toạ độ các hunk phía trước không đổi.

Hạn chế: nếu ký tự cần sửa nằm trong field/content control mà `Paragraph.search` không trả về, adapter ném lỗi trước khi ghi bất cứ thứ gì; không có thay đổi dở dang.

## 3. Mô hình dữ liệu

### 3.1. `Counts`

```js
{ dash, quote, ampersand, commaBeforeVa, pageRange }
```

- `general` / `admin`: dùng `dash`, `quote`, `ampersand`, `commaBeforeVa`.
- `apa`: dùng `quote`, `pageRange`.

### 3.2. `ParagraphStyle`

```js
{
  kind: 'body' | 'quoc-hieu' | 'ten-loai' | 'apa-body' | ...,
  align?: 'left' | 'center' | 'right' | 'justify' | 'keep',
  firstLineIndent?: number,  // pt
  leftIndent?: number,       // pt
  rightIndent?: number,      // pt
  lineSpacing?: number,      // 12 = đơn, 18 = 1.5, 24 = đôi (Word JS API)
  spaceBefore?: number,      // pt
  spaceAfter?: number,       // pt
  font?: { size?: number, bold?: boolean, italic?: boolean }
}
```

`align: 'keep'` nghĩa là không ghi đè canh lề hiện có. `null` nghĩa là bỏ qua đoạn (đoạn trong bảng).

### 3.3. `ApplySummary`

```js
{
  counts, processedParagraphs, replacements, changedParagraphs,
  textApplied, layoutApplied, layoutStandard, layoutCounts, notes
}
```

## 4. Tương thích Word API

| Tính năng | API set tối thiểu | Xử lý khi thiếu |
| --- | --- | --- |
| Đọc/sửa đoạn, bảng, `Body.paragraphs` gồm đoạn trong bảng, `tableNestingLevel`, `Range.search` | WordApi 1.3 | Adapter báo lỗi yêu cầu cập nhật Word; UI cảnh báo, nút bị khóa. |
| Chèn trường số trang `Range.insertField` | WordApi 1.5 | Vẫn đổi khổ giấy/lề/định dạng; bỏ qua số trang, ghi chú. |
| `Section.pageSetup` (kích thước, lề, `differentFirstPageHeaderFooter`, header/footer distance) | WordApiDesktop 1.3 | Bỏ qua toàn bộ phần trang & số trang; vẫn sửa ký tự, dấu câu và định dạng đoạn; ghi chú. |

Manifest không khai báo `<Requirements>` nâng cao; add-in tự kiểm tra runtime bằng `Office.context.requirements.isSetSupported`. Nhờ vậy add-in vẫn cài được trên Word on the web/Mac và tự suy giảm tính năng thay vì treo.

## 5. Chế độ xem trước ngoài Word

Khi mở `index.html` ngoài Word (hoặc Office.js không phản hồi trong 1,8 giây), `detectOfficeHost()` trả `null`, UI hiện `#demoControls` thay vì `#wordControls`. Chế độ này:

- dùng đúng `detectStandard`, `normalizeBlock`, `planAdminLayout`/`planApaLayout` như trong Word;
- không gọi `word-adapter.js`;
- ước tính thể thức theo từng dòng (không biết canh giữa/in đậm thật);
- hữu ích để thử quy tắc, xem giao diện và kiểm thử tự động bằng trình duyệt.

## 6. Kiểm thử

- **Node built-in test runner** (`node --test tests/*.test.mjs`): 50+ test cho normalize, detect, diff, format-plan. Không cần Word, không cần mạng.
- **TypeScript `checkJs`** với `@types/office-js`: kiểm tra kiểu cho `src/core/**` và `src/word-adapter.js`, bắt lỗi tên API/thuộc tính Word.
- **Kiểm thử thủ công trong Word desktop** (đã thực hiện trong quá trình phát triển 1.0.0):
  - Admin: văn bản mẫu có Quốc hiệu/Tiêu ngữ/Tờ trình/Nơi nhận, ký tự `“…”`, `&`, gạch dài, `, và`, in đậm/nghiêng cục bộ; xác nhận A4, lề, Times New Roman 14, giãn 1,5, thụt 1 cm, header có trường `PAGE`, ẩn trang đầu, in đậm/nghiêng được giữ nguyên.
  - APA: xác nhận lề 2,54 cm, TNR 12, giãn dòng đôi, canh trái, thụt đầu dòng 1,27 cm, thụt treo danh mục tham khảo, số trang góc trên phải, `&` và en dash đúng.
  - Quy định chung: xác nhận bảng được xử lý ký tự, phông bảng giữ nguyên, không đổi trang/lề.
  - Vùng chọn: chỉ đoạn được giao với vùng chọn bị sửa; đoạn khác giữ nguyên.
  - Header có sẵn: giữ nguyên header, không thêm số trang, có ghi chú.
  - Hoàn tác: thao tác chỉ sửa ký tự hoàn tác được bằng `Ctrl+Z`/`Undo`; thao tác có đổi thể thức không được Word ghi nhận thành một bước hoàn tác duy nhất — do đó UI cảnh báo lưu bản sao trước.
- **Kiểm thử giao diện** bằng trình duyệt headless (Playwright/Edge) trong quá trình phát triển: chế độ demo, 3 mẫu, sao chép, trạng thái nút; không đưa vào CI để giữ repo nhẹ.

## 7. Bảo mật

- Trang tĩnh, không cookie, không lưu trữ cục bộ, không analytics, không kết nối mạng ngoài việc tải Office.js.
- Manifest chỉ yêu cầu `ReadWriteDocument`; không yêu cầu quyền đọc/ghi tệp hay mạng.
- Không dùng `eval`, `innerHTML` với dữ liệu người dùng, không chèn nội dung tài liệu vào DOM (trừ văn bản xem trước được gán bằng `textContent`).
- Khi không tìm thấy range cần sửa, dừng trước khi ghi (fail-closed).

## 8. Quy trình phát hành

1. `npm run verify` (test + typecheck + build) phải xanh.
2. Cập nhật `CHANGELOG.md` và số phiên bản trong `package.json`, `manifest.xml` (`<Version>` dạng `x.y.z.0`).
3. Push lên `main`; workflow `ci.yml` và `pages.yml` chạy.
4. Kiểm tra trang Pages, thử lại 3 mẫu trong chế độ demo, và nếu có thể thử nhanh trong Word desktop trước khi tạo GitHub Release.
