<div align="center">

<img src="assets/icon-128.png" width="104" alt="Gọt Chữ" />

# Gọt Chữ · gotchu

**COM Add-in cho Microsoft Word + skill văn bản chuẩn hóa tiếng Việt** — đúng ký tự, dấu câu và thể thức,
công cụ nằm ngay trên ribbon, không cần task pane.

[![Giấy phép: CC BY-NC 4.0](https://img.shields.io/badge/Giấy%20phép-CC%20BY--NC%204.0-lightgrey.svg)](LICENSE)
[![Word COM Add-in](https://img.shields.io/badge/Microsoft%20Word-COM%20Add--in-2B579A?logo=microsoftword&logoColor=white)](#cài-đặt-vào-word)
![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4?logo=windows&logoColor=white)
![.NET Framework 4.8](https://img.shields.io/badge/.NET%20Framework-4.8-512BD4?logo=dotnet&logoColor=white)
![Không thu thập dữ liệu](https://img.shields.io/badge/Dữ%20liệu-xử%20lý%20cục%20bộ-1E5B45)

[Quy tắc & giới hạn](docs/QUY-TAC.md) · [Hướng dẫn cài đặt](docs/CAI-DAT.md) · [Kiến trúc](docs/KIEN-TRUC.md) · [Báo lỗi](https://github.com/BeSuaIT/gotchu/issues)

</div>

---

## Vì sao gọi là Gọt Chữ?

**Gọt** là làm gọn, làm sạch, tỉa lại cho sắc nét; **Chữ** là con chữ, văn bản. **Gọt Chữ** đọc trại thành *gotchu* (tiếng Anh, “got you”) — nghe như một lời hứa “cứ để đó, tôi lo phần chữ cho”. Tên ngắn, dễ nhớ, đúng việc: **gọt** những chỗ lệch chuẩn trong văn bản Word mà không làm thay đổi nội dung hay văn phong của bạn.

## Gọt Chữ có gì?

Gọt Chữ là **COM Add-in gốc cho Microsoft Word** (C# / .NET Framework 4.8) — hiển thị trong **File → Options → Add-ins → Manage: COM Add-ins → Go…** đúng như một add-in Word truyền thống, với **toàn bộ công cụ nằm trên ribbon**:

- **Tab Home → nhóm “Gọt Chữ”**: `Gọt nhanh`, `Chỉ vùng chọn`, `Tùy chọn…`
- **Tab ribbon riêng “Gọt Chữ”**:
  - Nhóm **Gọt nhanh**: `Gọt nhanh`, `Chỉ vùng chọn`, `Tùy chọn & Xem trước…`
  - Nhóm **Gọt theo chuẩn**: `Quy định chung`, `Hành chính (NĐ 30)`, `APA 7`
  - Nhóm **Thông tin**: `Quy tắc & giới hạn`, `Hướng dẫn cài đặt`, `Báo lỗi`

Kèm theo là **skill văn bản độc lập** trong `skill/` — chỉ gồm Markdown, không có script — để đưa cho trợ lý AI khi soạn, sửa, rà soát văn bản.

| Chuẩn | Dùng cho | Gọt Chữ làm gì |
| --- | --- | --- |
| **Quy định chung (V01–V05)** | Thư, ghi chú, báo cáo nội bộ, nội dung web, văn bản tiếng Việt thông thường | Gạch dài → `-`; nháy thẳng → nháy cong; `&` → “và” trong phần tiếng Việt; bỏ phẩy trước “và”; trích lồng dùng nháy đơn cong. |
| **Hành chính & hồ sơ dự án — Nghị định 30/2020/NĐ-CP** | Công văn, tờ trình, quyết định, thông báo, biên bản, hồ sơ/thuyết minh dự án… | Quy tắc ký tự & dấu câu của Quy định chung, cộng với thể thức: A4, lề, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm, định dạng các khối Quốc hiệu / Tiêu ngữ / Số, ký hiệu / ngày tháng / tên loại & trích yếu / Kính gửi / Nơi nhận / quyền hạn ký / Phụ lục, số trang canh giữa ẩn trang đầu. |
| **Học thuật — APA 7** | Bài luận, báo cáo nghiên cứu, luận văn, bài báo, case study có trích dẫn nguồn | Nháy cong; khoảng số/trang dùng en dash `–`; **giữ `&`** trong trích dẫn và danh mục; A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, thụt đầu dòng 1,27 cm, canh trái, thụt treo mục tài liệu tham khảo, số trang góc trên bên phải. |

## Cài đặt vào Word

**Yêu cầu:** Windows 10/11, Microsoft Word desktop **64-bit** (Microsoft 365, Word 2021/2019), .NET Framework 4.8 (có sẵn trên Windows 10/11). Không cần quyền Administrator. Bản 1.0.0 chưa hỗ trợ Office 32-bit (x86), Word trên web hay Word cho Mac.

### Cách 1 — Cài từ gói phát hành (nhanh nhất)

1. Tải `Gotchu-1.0.0-win-x64.zip` trong mục **Releases** (nếu đã có), hoặc tự đóng gói bằng `scripts\package.ps1` (Cách 2), hoặc tải artifact của workflow **CI** nếu job build add-in trên GitHub thành công.
2. Giải nén vào một thư mục, ví dụ `C:\Gotchu`.
3. Mở PowerShell tại thư mục đó và chạy:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1
   ```

4. Đóng hẳn Word nếu đang mở, rồi mở lại Word.
5. Trên tab **Home** sẽ có nhóm **Gọt Chữ**; cạnh tab Home xuất hiện thêm tab ribbon **Gọt Chữ**.
6. Kiểm tra: **File → Options → Add-ins → Manage: COM Add-ins → Go…** — “Gọt Chữ” đã được tích. (Đây chính là hộp thoại quản lý COM Add-ins của Word.)

Gỡ cài đặt: `powershell -ExecutionPolicy Bypass -File .\uninstall.ps1`.

### Cách 2 — Build từ mã nguồn

Yêu cầu thêm: Microsoft Office đã cài trên máy (để có bộ PIAs `office.dll`, `Microsoft.Office.Interop.Word.dll`, `Extensibility.dll`, `stdole.dll`) và .NET Framework 4.x. Không cần Visual Studio, không cần Node.js, không cần Internet.

```powershell
cd D:\VibeCoding\gotchu
powershell -ExecutionPolicy Bypass -File scripts\build.ps1      # tạo dist\Gotchu.AddIn.dll + Gotchu.Tests.exe
powershell -ExecutionPolicy Bypass -File scripts\test.ps1       # chạy 40 kiểm thử lõi
powershell -ExecutionPolicy Bypass -File scripts\install.ps1    # cài vào Word (HKCU, không cần admin)
```

Sau khi cài, DLL được sao chép vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll`; các khóa COM và add-in được ghi trong `HKCU` (không đụng `HKLM`). Đóng hẳn Word rồi mở lại để nạp add-in.

### Cách 3 — Đóng gói và tạo GitHub Release

```powershell
powershell -ExecutionPolicy Bypass -File scripts\package.ps1
# → dist\Gotchu-1.0.0-win-x64.zip
```

Sau đó vào GitHub repo → **Releases → Draft a new release**, tạo tag `v1.0.0` và đính kèm tệp zip vừa tạo. (Build add-in cần PIAs Office, nên bước đóng gói thực hiện trên máy Windows có cài Microsoft Office.)

Chi tiết, ảnh hưởng hệ thống và xử lý sự cố: [docs/CAI-DAT.md](docs/CAI-DAT.md).

## Dùng trên ribbon

| Nút | Nằm ở | Tác dụng |
| --- | --- | --- |
| **Gọt nhanh** | Home + tab Gọt Chữ | Tự nhận diện chuẩn, sửa ký tự/dấu câu và áp dụng thể thức phù hợp (Hành chính / APA 7 nếu nhận diện được; Quy định chung thì chỉ sửa ký tự). |
| **Chỉ vùng chọn** | Home + tab Gọt Chữ | Nút bật/tắt (toggle). Bật: mọi nút Gọt chỉ xử lý các đoạn giao với vùng đang bôi đen. Tắt: toàn bộ tài liệu. Trạng thái hiện trên ribbon và thanh trạng thái Word. |
| **Tùy chọn & Xem trước…** | Home + tab Gọt Chữ | Mở hộp thoại chọn chuẩn / phạm vi / quy tắc, **xem trước** văn bản sau khi Gọt, số thay đổi và các khối thể thức dự kiến, rồi Áp dụng hoặc Đóng. |
| **Quy định chung** | Tab Gọt Chữ | Áp dụng ngay V01–V05 (chỉ ký tự & dấu câu; không đổi trang, lề, phông). |
| **Hành chính (NĐ 30)** | Tab Gọt Chữ | Áp dụng ngay ký tự/dấu câu + thể thức Nghị định 30/2020/NĐ-CP. |
| **APA 7** | Tab Gọt Chữ | Áp dụng ngay ký tự/dấu câu + thể thức APA 7. |
| **Quy tắc & giới hạn**, **Hướng dẫn cài đặt**, **Báo lỗi** | Tab Gọt Chữ | Mở tài liệu / trang Issues trên GitHub. |

Sau mỗi lần Gọt, một hộp thoại **Gọt Chữ — Kết quả** hiển thị: chuẩn đã áp dụng (và dấu hiệu nhận diện nếu là tự động), số thay đổi theo từng loại, các khối thể thức đã định dạng và ghi chú. Không có task pane.

### An toàn & hoàn tác

- **Chỉ sửa đúng ký tự đích**: bộ quy tắc tính các đoạn ký tự tối thiểu cần đổi (Myers diff), kiểm tra từng `Range` trong Word khớp chính xác văn bản gốc trước khi ghi; nếu có gì lệch (field, content control, tracked changes…), add-in **dừng trước khi thay đổi bất cứ thứ gì**. Định dạng xung quanh (in đậm, nghiêng, cỡ chữ, màu) được giữ nguyên.
- **Một lần Gọt = một bước hoàn tác**: add-in dùng `Application.UndoRecord` của Word để gom toàn bộ thay đổi (ký tự, định dạng đoạn, trang, header) vào một bước **“Gọt Chữ”**. Nhấn `Ctrl+Z` một lần là trở về nguyên trạng trước khi Gọt. (Vẫn nên lưu bản sao trước khi sửa tài liệu quan trọng.)
- **Không ghi đè header/footer đang có nội dung**; không tự thêm số trang nếu tài liệu có nhiều section.
- **Đoạn trong bảng** vẫn được chuẩn hóa ký tự/dấu câu nhưng không bị áp định dạng bố cục để giữ bảng.
- **Xử lý cục bộ**: không backend, không analytics, không gửi nội dung tài liệu đi đâu. Add-in chỉ mở trình duyệt khi bạn bấm các nút “Quy tắc / Hướng dẫn / Báo lỗi”.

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

- **Chỉ Windows + Word desktop 64-bit**: dùng COM/Object Model của Word nên không chạy trên Word cho web, Word cho Mac hay Office 32-bit.
- **Không xử lý** footnote, endnote, hộp văn bản, shape, comment, tracked changes, header/footer (trừ việc thêm số trang khi header/footer đang trống). Chỉ xử lý phần thân tài liệu và bảng.
- **Tự động hóa là heuristic có chủ đích**: nhận diện `&` tiếng Anh dựa trên chữ Latin viết hoa đầu và không viết hoa toàn bộ ở hai bên; nhận diện chuẩn theo từ khóa; nhận diện khối thể thức theo mẫu dòng. Hãy dùng **Tùy chọn & Xem trước** với văn bản có nhiều tên riêng, tiếng Anh hoặc trích dẫn.
- **Không có ngữ cảnh trích nguyên văn**: add-in không biết một câu trong ngoặc kép là trích dẫn gốc hay lời văn của bạn; quy tắc ký tự vẫn áp dụng bên trong nháy. Apostrophe trong từ tiếng Anh (`client's`, `don't`, `students'`) được giữ nguyên.
- **Vị trí ký tự phải khớp tuyệt đối**: nếu đoạn chứa field/content control/theo dõi thay đổi làm lệch vị trí, add-in báo lỗi và không ghi thay đổi nào.
- **Không phải công cụ pháp lý/APA chính thức**: quy tắc Nghị định 30 và APA 7 trong repo là phần tóm tắt, hướng dẫn áp dụng; không thay thế văn bản pháp quy, cẩm nang APA hay quy định của trường/tạp chí.
- **Không tự cập nhật Nghị định/APA**: nếu chuẩn thay đổi, cần cập nhật `skill/` và `src/Gotchu.Core/FormatPlanner.cs` (kèm kiểm thử).

## Cấu trúc repo

```text
gotchu/
├── .github/workflows/     # ci.yml: kiểm thử lõi luôn chạy; build add-in + artifact zip khi runner có PIAs Office
├── assets/                # icon.svg và PNG 16/32/64/80/128
├── docs/                  # CAI-DAT.md, QUY-TAC.md, KIEN-TRUC.md
├── scripts/
│   ├── build.ps1          # csc.exe (.NET Framework) → dist/Gotchu.AddIn.dll, Gotchu.Tests.exe
│   ├── test.ps1           # chạy bộ kiểm thử lõi C#
│   ├── install.ps1        # cài COM Add-in vào Word (HKCU, không cần Admin)
│   ├── uninstall.ps1      # gỡ add-in
│   └── package.ps1        # đóng gói zip phát hành
├── skill/                 # SKILL VĂN BẢN ĐỘC LẬP, chỉ Markdown, không script
│   ├── SKILL.md
│   └── references/
│       ├── nghi-dinh-30.md
│       └── apa-7.md
├── src/
│   ├── Gotchu.Core/       # quy tắc thuần C#, không phụ thuộc Word
│   │   ├── Models.cs      # Counts, Hunk, ParagraphStyle, PageLayoutSpec, nhãn tiếng Việt
│   │   ├── Normalizer.cs  # V01–V05, quy tắc APA
│   │   ├── Diff.cs        # Myers diff → các hunk ký tự tối thiểu
│   │   ├── Detector.cs    # nhận diện heuristic theo dấu hiệu
│   │   └── FormatPlanner.cs # kế hoạch thể thức NĐ 30 / APA 7
│   ├── Gotchu.AddIn/      # COM Add-in + ribbon + WinForms
│   │   ├── AddIn.cs       # IDTExtensibility2, IRibbonExtensibility, callbacks, trạng thái static
│   │   ├── WordAdapter.cs # đọc/ghi Word Object Model, UndoRecord, header số trang
│   │   ├── ResultForm.cs  # hộp thoại kết quả
│   │   ├── OptionsForm.cs # hộp thoại Tùy chọn & Xem trước
│   │   ├── UiHelpers.cs, RibbonResources.cs, Log.cs, AssemblyInfo.cs
│   │   └── Resources/     # ribbon.xml + icon-16/32/64.png (nhúng làm resource)
│   └── Gotchu.Tests/      # bộ kiểm thử C# chạy bằng exe (không cần framework ngoài)
├── LICENSE                # CC BY-NC 4.0 (toàn văn)
├── NOTICE.md              # ghi công viet-style + miễn trừ
└── README.md
```

## Kiểm thử & phát triển

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\test.ps1
powershell -ExecutionPolicy Bypass -File scripts\package.ps1
```

- **40 kiểm thử lõi C#** (không cần Word): V01–V05, quy tắc APA, idempotent, nhận diện chuẩn, Myers diff (gồm 250 cặp chuỗi ngẫu nhiên), kế hoạch thể thức NĐ 30 & APA 7, nhãn hiển thị.
- **Kiểm chứng thủ công trong Word desktop (Microsoft 365 x64 trên Windows 11)**:
  - Ribbon: tab **Home → nhóm Gọt Chữ** và tab **Gọt Chữ** hiển thị đúng; biểu tượng tùy chỉnh hiển thị; nút toggle **Chỉ vùng chọn** đổi trạng thái và đồng bộ thanh trạng thái.
  - **Gọt nhanh** trên văn bản hành chính: tự nhận diện NĐ 30, sửa ký tự/dấu câu, định dạng đúng Quốc hiệu/Tiêu ngữ/ngày tháng/Số, ký hiệu/tên loại & trích yếu/Kính gửi/Nơi nhận; A4, lề, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm; header có trường `PAGE`, ẩn trang đầu; in đậm/nghiêng cục bộ (`“in đậm”`, `“trích lồng”`) được giữ nguyên.
  - **APA 7** trên bài mẫu: A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, canh trái, thụt đầu dòng 1,27 cm; tiêu đề canh giữa/in đậm giữ nguyên; mục Tài liệu tham khảo canh giữa đậm, các mục thụt treo; số trang góc trên phải; `&` được giữ, khoảng trang thành en dash.
  - **Quy định chung** trên văn bản thường và bảng: sửa ký tự trong cả ô bảng, giữ nguyên phông bảng, không đổi trang/lề.
  - **Chỉ vùng chọn**: chỉ đoạn được chọn bị sửa; đoạn khác giữ nguyên.
  - **Header có sẵn nội dung**: giữ nguyên header, không thêm số trang, có ghi chú.
  - **Hoàn tác**: `Ctrl+Z`/`Undo(1)` hoàn tác **toàn bộ** lần Gọt (ký tự + định dạng + trang + header) trong một bước “Gọt Chữ”.
  - **Tùy chọn & Xem trước**: xem trước văn bản, số thay đổi, khối thể thức dự kiến; Áp dụng từ hộp thoại hoạt động đúng.
- **CI** (`.github/workflows/ci.yml`): chạy trên `windows-latest`. Job `test-core` luôn dựng bộ kiểm thử bằng `-CoreOnly` và chạy 40 kiểm thử (không cần Office). Job `build-addin` thử build DLL + đóng gói zip và tải lên artifact nếu runner có bộ PIAs Office; nếu thiếu, job đưa cảnh báo rõ ràng và không chặn CI — hãy build/đóng gói trên máy Windows có cài Microsoft Office.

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

- a native **COM Add-in for Microsoft Word** (C# / .NET Framework 4.8, Windows x64) — registered under `HKCU`, listed in **File → Options → Add-ins → COM Add-ins**, with a dedicated **ribbon tab “Gọt Chữ”** and a **Gọt Chữ group on the Home tab** (no task pane). Buttons: quick auto-detect normalize, selection-only toggle, options & preview dialog, general rules, Decree 30/2020/NĐ-CP administrative layout, APA 7 layout, plus help/rule links;
- a standalone, **text-only AI skill** in `skill/` for drafting and reviewing Vietnamese documents.

The add-in normalizes characters and punctuation (general rules, Decree 30, APA 7) and applies conservative layout formatting. It edits only the exact target ranges, preserves surrounding character formatting, fails closed on position mismatches, and wraps each run in a single Word `UndoRecord` so one `Ctrl+Z` reverts everything. No backend, no telemetry, no document content leaves the machine. Released under **CC BY-NC 4.0** (non-commercial) and adapts content from [`sefxvn16/viet-style`](https://github.com/sefxvn16/viet-style) with attribution; see [`NOTICE.md`](NOTICE.md) and [`docs/QUY-TAC.md`](docs/QUY-TAC.md). UI and documentation are in Vietnamese.

</details>
