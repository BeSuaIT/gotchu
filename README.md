<div align="center">

<img src="assets/icon-128.png" width="104" alt="Gọt Chữ" />

# Gọt Chữ · gotchu

**Word add-in và skill văn bản chuẩn hóa tiếng Việt** — đúng ký tự, dấu câu và thể thức,
không phải sửa tay từng lỗi.

[![Giấy phép: CC BY-NC 4.0](https://img.shields.io/badge/Giấy%20phép-CC%20BY--NC%204.0-lightgrey.svg)](LICENSE)
[![Microsoft Word Add-in](https://img.shields.io/badge/Microsoft%20Word-Add--in-2B579A?logo=microsoftword&logoColor=white)](#cài-vào-microsoft-word)
![Node.js >= 20](https://img.shields.io/badge/Node.js-%E2%89%A520-5FA04E?logo=nodedotjs&logoColor=white)
![Không thu thập dữ liệu](https://img.shields.io/badge/Dữ%20liệu-xử%20lý%20cục%20bộ-1E5B45)

[Quy tắc & giới hạn](docs/QUY-TAC.md) · [Hướng dẫn cài đặt](docs/CAI-DAT.md) · [Kiến trúc](docs/KIEN-TRUC.md) · [Báo lỗi](https://github.com/BeSuaIT/gotchu/issues)

</div>

---

## Vì sao gọi là Gọt Chữ?

**Gọt** là làm gọn, làm sạch, tỉa lại cho sắc nét; **Chữ** là con chữ, văn bản. **Gọt Chữ** đọc trại thành *gotchu* (tiếng Anh, “got you”) — nghe như một lời hứa “cứ để đó, tôi lo phần chữ cho”. Tên ngắn, dễ nhớ, đúng việc: **gọt** những chỗ lệch chuẩn trong văn bản Word mà không làm thay đổi nội dung hay văn phong của bạn.

## Gọt Chữ làm được gì?

Gọt Chữ chọn **đúng một chuẩn** theo loại văn bản, không trộn quy tắc:

| Chuẩn | Dùng cho | Gọt Chữ làm gì |
| --- | --- | --- |
| **Quy định chung (V01–V05)** | Thư, ghi chú, báo cáo nội bộ, nội dung web, văn bản tiếng Việt thông thường | Gạch dài → `-`; nháy thẳng → nháy cong; `&` → “và” trong phần tiếng Việt; bỏ phẩy trước “và”; trích lồng dùng nháy đơn cong. |
| **Hành chính & hồ sơ dự án — Nghị định 30/2020/NĐ-CP** | Công văn, tờ trình, quyết định, thông báo, biên bản, hồ sơ/thuyết minh dự án… | Quy tắc ký tự & dấu câu của Quy định chung, cộng với thể thức: A4, lề, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm, định dạng các khối Quốc hiệu / Tiêu ngữ / Số, ký hiệu / ngày tháng / tên loại & trích yếu / Kính gửi / Nơi nhận / quyền hạn ký / Phụ lục, số trang canh giữa ẩn trang đầu. |
| **Học thuật — APA 7** | Bài luận, báo cáo nghiên cứu, luận văn, bài báo, case study có trích dẫn nguồn | Nháy cong; khoảng số/trang dùng en dash `–`; **giữ `&`** trong trích dẫn và danh mục; A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, thụt đầu dòng 1,27 cm, canh trái, thụt treo mục tài liệu tham khảo, số trang góc trên bên phải. |

Gọt Chữ có **hai lớp** dùng chung một bộ quy tắc:

| Lớp | Ở đâu | Dành cho |
| --- | --- | --- |
| **Word add-in** | `src/`, `manifest.xml` | Sửa trực tiếp tài liệu đang mở trong Microsoft Word: ký tự, dấu câu và thể thức. Không cần tài khoản, không có máy chủ xử lý văn bản. |
| **Skill văn bản độc lập** | `skill/` | Đưa cho trợ lý AI (Claude, ChatGPT, Cursor…) khi soạn, sửa, rà soát văn bản. Thư mục chỉ gồm Markdown, **không có script**, tự chứa toàn bộ quy tắc. |

> **Điểm khác biệt:** phần skill văn bản xử lý được cả cấu trúc và cách viết theo chuẩn (Điều, khoản, điểm, viết hoa, mẫu trình bày, trích dẫn APA…). Add-in tự động hóa phần **máy làm chắc chắn được**: ký tự, dấu câu và các khối thể thức nhận diện được. Add-in **không** viết thay nội dung, không bịa số hiệu/căn cứ, không tự dàn trang bìa hay bảng biểu phức tạp.

## Cài vào Microsoft Word

> Yêu cầu: Microsoft Word bản desktop (Microsoft 365 / Word 2019 trở lên khuyên dùng) để có đủ tính năng trang, lề, số trang. Word trên web hoặc bản Mac cũ vẫn chạy phần ký tự, dấu câu và định dạng đoạn; Gọt Chữ tự bỏ qua phần trang nếu máy không hỗ trợ và ghi chú rõ.

### 1. Đưa repo lên GitHub và bật GitHub Pages

1. Tạo repo `gotchu` trên GitHub của bạn (mặc định các URL trong `manifest.xml` trỏ tới `https://besuait.github.io/gotchu/`). Nếu dùng tên tài khoản hoặc tên repo khác, xem [Hướng dẫn cài đặt](docs/CAI-DAT.md#6-đổi-tên-tài-khoản-hoặc-repo).
2. Đẩy mã nguồn lên nhánh `main`.
3. Vào **Settings → Pages → Build and deployment → Source**, chọn **GitHub Actions**. Workflow [`.github/workflows/pages.yml`](.github/workflows/pages.yml) sẽ chạy kiểm thử, dựng `dist/` và triển khai.
4. Mở `https://besuait.github.io/gotchu/` để xem trang xem trước (hoạt động không cần Word).

### 2. Tải và cài manifest

1. Tải tệp [`manifest.xml`](manifest.xml) (bấm **Raw** rồi lưu thành `manifest.xml`).
2. Mở **Microsoft Word** → tab **Home** → nút **Add-ins** → **More Add-ins** (hoặc **My Add-ins**) → **Upload My Add-in** / **Tải lên add-in của tôi** → chọn `manifest.xml`.
   - Tên menu có thể khác đôi chút giữa các phiên bản Word; tìm mục **Upload My Add-in** trong cửa sổ Office Add-ins.
3. Sau khi cài, nhóm **Gọt Chữ** xuất hiện trên tab **Home** với nút **Mở Gọt Chữ**. Nếu chưa thấy, mở **Home → Add-ins** và chọn biểu tượng **Gọt Chữ**.
4. Bấm **Mở Gọt Chữ** để mở bảng điều khiển bên phải.

Chi tiết, ảnh chụp trạng thái và cách xử lý sự cố: [docs/CAI-DAT.md](docs/CAI-DAT.md).

## Cách dùng trong Word

1. **Chọn chuẩn** — để **Tự động nhận diện** (khuyên dùng) hoặc chọn tay Quy định chung / Hành chính NĐ 30 / APA 7.
2. **Phạm vi** — toàn bộ tài liệu hoặc vùng chọn (vùng chọn xử lý trọn các đoạn có chứa phần bôi đen).
3. **Tùy chọn** — sửa ký tự & dấu câu và/hoặc áp dụng thể thức trình bày.
4. Bấm **Xem trước** để xem sẽ đổi những gì (không ghi vào tài liệu), hoặc bấm **Gọt tài liệu** để áp dụng.
5. Xem bảng kết quả: số ký tự/dấu câu đã đổi, các khối thể thức đã nhận diện và ghi chú giới hạn.

> **Lưu ý an toàn:** Gọt Chữ sửa trực tiếp tài liệu đang mở. Hãy lưu bản sao (`Ctrl+S` hoặc **File → Save a Copy**) trước khi Gọt, nhất là khi đổi thể thức. Với thao tác chỉ sửa ký tự/dấu câu, `Ctrl+Z` thường hoàn tác được cả lần chạy; với thao tác có đổi thể thức, Word có thể không hoàn tác hết mọi thay đổi bằng `Ctrl+Z`.

### Gọt Chữ xử lý an toàn đến đâu?

- **Chỉ sửa đúng ký tự đích** bằng `Word.Range.search` + thay thế/xóa trên đoạn ký tự khớp; định dạng xung quanh (in đậm, nghiêng, cỡ chữ, màu…) được giữ nguyên. Nếu không tìm thấy đoạn cần sửa, Gọt Chữ dừng trước khi ghi bất cứ thay đổi nào.
- **Không đụng header/footer đang có nội dung**: nếu phần đầu/cuối trang đã có chữ, Gọt Chữ giữ nguyên và không tự thêm số trang để tránh ghi đè/trùng lặp.
- **Không đụng trang/header của tài liệu nhiều section**: vẫn đổi khổ giấy/lề nếu host hỗ trợ, nhưng giữ nguyên header/footer và không tự thêm số trang.
- **Bỏ qua đoạn trong bảng khi định dạng bố cục** (vẫn chuẩn hóa ký tự/dấu câu trong ô bảng) để không phá bảng.
- **Xử lý cục bộ**: không có backend, không analytics, không gửi nội dung tài liệu đi đâu. Trang tĩnh tải Office.js từ CDN của Microsoft; mọi thao tác đọc/ghi tài liệu diễn ra trong Word trên máy bạn.

## Skill văn bản độc lập

Thư mục [`skill/`](skill/) là một skill hoàn chỉnh, **chỉ gồm văn bản**:

```text
skill/
├── SKILL.md                  # phạm vi, chọn chuẩn, quy tắc chung V01–V05, cách rà
└── references/
    ├── nghi-dinh-30.md       # NĐ 30/2020/NĐ-CP: thể thức, mẫu, viết hoa, chữ viết tắt
    └── apa-7.md              # APA 7: định dạng, trích dẫn, danh mục tham khảo, bảng/hình
```

**Cài cho Claude (claude.ai / Claude Desktop / Claude Code):**

- Claude apps: nén thư mục `skill/` thành `gotchu.zip` (để `SKILL.md` và `references/` nằm trong thư mục gốc khi giải nén), vào **Customize → Skills → Create skill → Upload a skill**, chọn tệp zip.
- Claude Code: sao chép thư mục `skill/` vào `~/.claude/skills/gotchu/` (dùng cho mọi dự án) hoặc `.claude/skills/gotchu/` trong dự án.
- Trợ lý khác: đưa nội dung `skill/SKILL.md` và tệp tham chiếu tương ứng làm hướng dẫn hệ thống/tài liệu đính kèm.

Skill tự kích hoạt khi soạn, sửa, rà soát hoặc chuyển đổi văn bản tiếng Việt hoàn thiện; không áp dụng cho câu trả lời chat thông thường, code, commit message hay văn bản tiếng Anh.

## Ba chuẩn trong Gọt Chữ

### Quy định chung — V01 đến V05

| Mã | Quy tắc | Dùng | Không dùng |
| --- | --- | --- | --- |
| V01 | Gạch ngang, dấu nối | `-` (U+002D) | `—`, `–`, `−`, các gạch U+2010–U+2015 |
| V02 | Nháy kép | `“…”` | `"…"`, nháy đơn thẳng `'…'` (trừ apostrophe tiếng Anh) |
| V03 | Liên từ “và” | chữ “và” | `&` trong phần tiếng Việt (giữ trong R&D, AT&T, Johnson & Johnson…) |
| V04 | Phẩy trước “và” | `A, B và C` | `A, B, và C` |
| V05 | Trích lồng | `‘…’` bên trong `“…”` | nháy đơn thẳng `'…'` |

### Hành chính & hồ sơ dự án — Nghị định 30/2020/NĐ-CP

Đọc chi tiết trong [`skill/references/nghi-dinh-30.md`](skill/references/nghi-dinh-30.md). Add-in tự làm:

- Khổ A4; lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm (mặc định trong khoảng Nghị định cho phép).
- Times New Roman 14, màu đen; thân bài canh đều, giãn dòng 1,5, cách đoạn 6 pt, thụt đầu dòng 1 cm.
- Nhận diện & định dạng: Quốc hiệu (13 đậm), Tiêu ngữ (14 đậm), địa danh ngày tháng (14 nghiêng), Số/Ký hiệu (13), V/v (13), tên loại + trích yếu “Về việc…” (14 đậm), Kính gửi, Nơi nhận (12 đậm nghiêng; danh sách 11), quyền hạn ký `TM./KT./TL./TƯQ./Q.` (14 đậm), Phụ lục.
- Số trang canh giữa lề trên, cỡ 13, ẩn trang đầu — khi header/footer trống và tài liệu có một section.

Add-in **không** tự vẽ đường kẻ ngang trang trí, không tạo khung mật/khẩn, không tự dàn lại bảng biểu, không tự tạo chỗ ký, không xử lý footnote/endnote/hộp văn bản/hình khối. Những phần này có trong skill văn bản để AI hướng dẫn khi soạn.

### Học thuật — APA 7

Đọc chi tiết trong [`skill/references/apa-7.md`](skill/references/apa-7.md). Add-in tự làm:

- Nháy cong; khoảng số/trang dùng en dash `–` (bỏ qua số điện thoại dạng `0901-234-567`); **giữ nguyên `&`** và không tự bỏ phẩy trước “và”.
- A4, lề đều 2,54 cm, Times New Roman 12, giãn dòng đôi, không thêm khoảng cách đoạn, canh trái, thụt đầu dòng 1,27 cm.
- Đoạn đã canh giữa hoặc in đậm toàn đoạn được xem là tiêu đề: giữ canh lề/thụt dòng hiện có, chỉ chuẩn hóa phông, giãn dòng, khoảng cách đoạn.
- Mục “Tài liệu tham khảo” / “References”: canh giữa, in đậm; các mục sau đó thụt treo 1,27 cm đến khi gặp “Phụ lục” / “Appendix”.
- Số trang góc trên bên phải ở mọi trang — khi header/footer trống và tài liệu có một section.

Add-in **không** tự dựng trang bìa, không tự phân cấp tiêu đề, không tự đánh số/định dạng bảng hình, không tự viết/sửa nội dung danh mục tài liệu tham khảo. Hãy dùng skill văn bản hoặc kiểm tra thủ công các phần đó.

## Giới hạn đã biết

- **Tự động hóa là heuristic có chủ đích**: nhận diện `&` tiếng Anh dựa trên chữ Latin viết hoa đầu và không viết hoa toàn bộ ở hai bên; một số tên riêng/viết tắt đặc biệt có thể bị xử lý chưa như ý. Hãy bấm **Xem trước** với văn bản có nhiều tên riêng, tiếng Anh hoặc trích dẫn.
- **Không có ngữ cảnh trích nguyên văn**: add-in không biết một câu trong ngoặc kép là trích dẫn gốc hay lời văn của bạn; quy tắc ký tự vẫn áp dụng bên trong nháy. Với trích dẫn tiếng Anh, nháy cong được tạo nhưng apostrophe trong từ (`client's`, `don't`, `students'`) được giữ nguyên.
- **Không xử lý** footnote, endnote, hộp văn bản, shape, header/footer, comment, tracked changes. Chỉ xử lý phần thân tài liệu và bảng.
- **Word search có thể bỏ sót** ký tự nằm trong field/content control đặc biệt; khi đó add-in báo lỗi và **không ghi thay đổi nào** thay vì sửa nhầm.
- **Hoàn tác**: như cảnh báo ở trên, `Ctrl+Z` không phải lúc nào cũng hoàn tác toàn bộ thao tác có đổi thể thức. Hãy lưu bản sao trước.
- **Phụ thuộc nền tảng**: đổi khổ giấy/lề cần `WordApiDesktop 1.3` (Word desktop); thêm trường số trang cần `WordApi 1.5`. Thiếu API nào, add-in bỏ qua phần đó và ghi chú trong kết quả.
- **Không phải công cụ pháp lý/APA chính thức**: quy tắc Nghị định 30 và APA 7 trong repo là phần tóm tắt, hướng dẫn áp dụng; không thay thế văn bản pháp quy, cẩm nang APA hay quy định của trường/tạp chí.
- **Không tự cập nhật Nghị định/APA**: nếu chuẩn thay đổi, cần cập nhật `skill/` và `src/core/format-plan.js` (kèm kiểm thử).

## Cấu trúc repo

```text
gotchu/
├── .github/workflows/     # ci.yml (test + typecheck + build) và pages.yml (deploy GitHub Pages)
├── assets/                # icon.svg và các PNG 16/32/64/80/128
├── docs/                  # CAI-DAT.md, QUY-TAC.md, KIEN-TRUC.md
├── scripts/               # build.mjs (dựng dist/), serve.mjs (máy chủ tĩnh)
├── skill/                 # SKILL VĂN BẢN ĐỘC LẬP, chỉ Markdown, không script
│   ├── SKILL.md
│   └── references/
│       ├── nghi-dinh-30.md
│       └── apa-7.md
├── src/
│   ├── core/              # quy tắc thuần, không phụ thuộc Word/DOM
│   │   ├── normalize.js   # V01–V05, quy tắc APA, thống kê thay đổi
│   │   ├── detect.js      # nhận diện máy móc theo dấu hiệu
│   │   ├── diff.js        # Myers diff + phân bổ thay đổi
│   │   └── format-plan.js # kế hoạch thể thức NĐ 30 / APA 7
│   ├── index.html         # task pane + trang xem trước
│   ├── taskpane.css
│   ├── taskpane.js
│   ├── word-adapter.js    # cầu nối Office.js / Word API
│   ├── commands.html      # function file tối giản cho ribbon
│   └── commands.js
├── tests/                 # 50+ kiểm thử Node (node --test)
├── manifest.xml           # manifest Office Add-in (trỏ GitHub Pages)
├── package.json           # không có dependency runtime
├── LICENSE                # CC BY-NC 4.0 (toàn văn)
├── NOTICE.md              # ghi công viet-style + miễn trừ
└── README.md
```

## Phát triển

Yêu cầu **Node.js 20 trở lên**. Runtime của add-in không cần cài gói nào; `devDependencies` chỉ dùng cho kiểm tra kiểu TypeScript.

```bash
npm install          # cài devDependencies (typescript, @types/office-js)
npm test             # 50+ kiểm thử: quy tắc, nhận diện, diff, thể thức
npm run typecheck    # kiểm tra kiểu JS với @types/office-js
npm run build        # dựng dist/ tĩnh + kiểm tra tài nguyên manifest
npm run serve        # http://127.0.0.1:4173 — xem thử giao diện ngoài Word
npm run verify       # test + typecheck + build
```

- **Xem thử ngoài Word**: `npm run demo` (build rồi serve) → mở `http://127.0.0.1:4173/`. Trang tự chuyển sang chế độ xem trước với 3 mẫu văn bản (Quy định chung, Hành chính, APA 7).
- **Thử trong Word với manifest local**: xem [docs/CAI-DAT.md](docs/CAI-DAT.md#7-sideload-để-phát-triển).
- **Thêm quy tắc ký tự mới**: sửa `src/core/normalize.js`, thêm kiểm thử trong `tests/normalize.test.mjs`, cập nhật bảng V trong `skill/SKILL.md` và `docs/QUY-TAC.md`; nếu là quy tắc APA, cập nhật thêm `skill/references/apa-7.md`.
- **Thêm nhận diện thể thức mới**: sửa `src/core/format-plan.js`, thêm kiểm thử trong `tests/format-plan.test.mjs`; cập nhật bảng trong `docs/QUY-TAC.md` và mục tương ứng của skill.

## Đổi tên tài khoản hoặc repo

`manifest.xml` đang trỏ tới `https://besuait.github.io/gotchu/`. Nếu repo của bạn ở địa chỉ khác, thay toàn bộ tiền tố đó trong `manifest.xml` (IconUrl, HighResolutionIconUrl, SupportUrl, AppDomains, SourceLocation và các URL trong VersionOverrides). Nên tạo GUID mới cho `<Id>` nếu bạn phát hành bản riêng. Xem hướng dẫn từng bước tại [docs/CAI-DAT.md](docs/CAI-DAT.md#6-đổi-tên-tài-khoản-hoặc-repo).

## Đóng góp

Rất hoan nghênh issue và pull request! Đọc [`CONTRIBUTING.md`](CONTRIBUTING.md) trước khi bắt đầu. Mọi đóng góp được phát hành theo CC BY-NC 4.0 như dự án.

## Giấy phép & ghi công

- **Gọt Chữ** © 2026 **Bé Sữa (BeSuaIT)** — https://github.com/BeSuaIT
- Phỏng theo **viet-style** © 2026 **Sefxvn16** — https://github.com/sefxvn16/viet-style (CC BY-NC 4.0), đã sửa đổi.
- Phát hành theo **CC BY-NC 4.0** (phi thương mại). Xem [`LICENSE`](LICENSE) và [`NOTICE.md`](NOTICE.md).

Nếu dùng Gọt Chữ trong bài viết, khóa học, video hoặc dự án khác, vui lòng giữ dòng ghi công:

> Gọt Chữ © 2026 Bé Sữa (BeSuaIT) — https://github.com/BeSuaIT/gotchu. Phỏng theo viet-style © 2026 Sefxvn16. CC BY-NC 4.0; đã sửa đổi.

---

<details>
<summary><strong>English summary</strong></summary>

**Gọt Chữ (gotchu)** is a Vietnamese text-standardization project by **Bé Sữa (BeSuaIT)**, consisting of:

- a static, privacy-friendly **Microsoft Word add-in** that normalizes Vietnamese characters, punctuation and layout according to general rules, Decree 30/2020/NĐ-CP (administrative documents and project dossiers) and APA 7 (academic writing);
- a standalone, **text-only AI skill** in `skill/` for drafting and reviewing Vietnamese documents.

The Word add-in is a vanilla ES-module web app with no runtime dependencies and no backend; it preserves surrounding character formatting by editing exact text ranges via `Word.Range.search`. It is released under **CC BY-NC 4.0** (non-commercial) and adapts content from [`sefxvn16/viet-style`](https://github.com/sefxvn16/viet-style) with attribution. See [`NOTICE.md`](NOTICE.md) and [`docs/QUY-TAC.md`](docs/QUY-TAC.md) for rules and limitations. The UI and documentation are in Vietnamese.

</details>
