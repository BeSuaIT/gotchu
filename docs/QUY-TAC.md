# Quy tắc & giới hạn

Tài liệu này đối chiếu ba chuẩn trong Gọt Chữ, nói rõ **phần nào add-in tự làm**, **phần nào skill văn bản hướng dẫn**, và **những gì cố ý không tự động hóa**. Quy tắc gốc đầy đủ nằm trong [`skill/SKILL.md`](../skill/SKILL.md), [`skill/references/nghi-dinh-30.md`](../skill/references/nghi-dinh-30.md) và [`skill/references/apa-7.md`](../skill/references/apa-7.md).

## 1. Chọn chuẩn

Mỗi văn bản chỉ theo một chuẩn:

| Loại văn bản | Chuẩn | Trong add-in |
| --- | --- | --- |
| Học thuật: bài luận, bài báo, đề tài, luận văn, case study, bài thi có trích dẫn nguồn | **APA 7** | Chế độ `apa` |
| Hành chính: quyết định, công văn, tờ trình, thông báo, biên bản, báo cáo gửi cơ quan nhà nước; **hồ sơ dự án**, thuyết minh, dự án | **Nghị định 30/2020/NĐ-CP** (thể thức, kỹ thuật trình bày); chỗ Nghị định không quy định thì dùng Quy định chung | Chế độ `admin` |
| Khác: thư, báo cáo nội bộ, ghi chú, nội dung website, văn bản thông thường | **Quy định chung** (V01–V05) | Chế độ `general` |

> Giao diện tiếng Anh dùng tên tương ứng: **General rules** (`general`), **Administrative (Decree 30)** (`admin`), **APA 7** (`apa`); hộp thoại **Options & Preview** và **Result** hiển thị cùng các thông tin như bản tiếng Việt. Quy tắc áp dụng không phụ thuộc ngôn ngữ giao diện.

**Tự động nhận diện** trong add-in là heuristic theo từ khóa, không phải phân loại ngữ nghĩa:

- Tín hiệu hành chính: Quốc hiệu `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM` (+6), Tiêu ngữ `Độc lập - Tự do - Hạnh phúc` (+5) sau khi bỏ dấu và chuẩn hóa gạch; dòng bắt đầu `Số:` (+2); `Kính gửi:` (+2); `Nơi nhận:` (+2); tên loại văn bản hành chính (+1,5); cụm từ hành chính như `Ủy ban nhân dân`, `căn cứ` (+0,75).
- Tín hiệu học thuật: `Tài liệu tham khảo` (+5); dòng `References` / `Reference list` / `Bibliography` (+4); DOI (+2); `et al.` (+1,5); trích dẫn dạng `(Tác giả, năm)` (+2 mỗi lần, tối đa 3 lần); từ khóa học thuật (+0,75); `pp.` + số trang (+1).
- Chọn `admin` nếu điểm hành chính ≥ 5,5 và ≥ điểm học thuật; hoặc điểm hành chính ≥ 4 với ít nhất 2 tín hiệu (bản trích không có Quốc hiệu) và điểm học thuật < 5. Chọn `apa` nếu điểm học thuật ≥ 5 và > điểm hành chính. Còn lại `general`.
- **Luôn có thể chọn tay** ở mục 1; lựa chọn thủ công ghi đè nhận diện. Bấm **Xem trước** để xem lý do nhận diện.

Vì là heuristic, một văn bản vừa có Quốc hiệu vừa có danh mục tham khảo (ví dụ hồ sơ dự án kèm tài liệu tham khảo) có thể được nhận diện là hành chính — đúng nếu đó là hồ sơ dự án. Khi không chắc, hãy chọn tay.

## 2. Quy định chung V01–V05

| Mã | Quy tắc | Add-in (general, admin, APA nếu ghi rõ) | Skill văn bản |
| --- | --- | --- | --- |
| V01 | Gạch ngang/dấu nối: dùng `-` (U+002D), không dùng `—` (U+2014), `–` (U+2013), `−` (U+2212), U+2010–U+2015 | `general`, `admin`: thay mọi ký tự U+2010–U+2015, U+2212, U+FE58, U+FE63, U+FF0D bằng `-`. `apa`: **không** thay gạch; giữ en dash/em dash theo APA. | Có; hướng dẫn cách viết lại câu thay gạch dài. |
| V02 | Nháy kép: dùng `“…”`; không dùng `"…"`; nháy đơn thẳng `'…'` không dùng làm nháy trích dẫn | Cả ba chế độ: chuyển nháy thẳng thành nháy cong theo trạng thái mở/đóng; cặp nháy đơn cấp ngoài thành nháy kép cong. Apostrophe tiếng Anh trong từ (`client's`, `don't`, `students'`) giữ nguyên. | Có. |
| V03 | Liên từ “và”: dùng chữ “và”, không dùng `&` trong phần tiếng Việt | `general`, `admin`: thay `&` bằng “và” (viết hoa “Và” nếu đứng đầu đoạn). Giữ `&` trong token dính liền (`R&D`, `AT&T`, `P&G`, `M&A`, `Q&A`, URL) và tên tiếng Anh dạng `Từ Viết Hoa & Từ Viết Hoa` (ví dụ `Johnson & Johnson`, `Apple & Google`). `apa`: **không** thay `&`. | Có; nhắc giữ `&` trong trích dẫn ngoặc và danh mục APA. |
| V04 | Không đặt dấu phẩy trước “và” | `general`, `admin`: `,\s*và` → ` và` (sau khi V03 chạy, nên `A, & B` cũng thành `A và B`). `apa`: **không** tự bỏ phẩy trước “và”. | Có; câu văn xuôi tiếng Việt theo quy tắc này, tiếng Anh theo APA. |
| V05 | Trích lồng trong trích dẫn: nháy đơn cong `‘…’` bên trong nháy kép | Cả ba chế độ: nháy đơn/đôi lồng bên trong nháy kép thành `‘…’`; trạng thái được xử lý theo từng đoạn, không rò sang đoạn sau. | Có. |

### 2.1. Trạng thái nháy (V02/V05)

Bộ chuyển nháy là máy trạng thái theo từng đoạn:

- Ngoài nháy: `"` mở → `“`, đóng → `”`; `"` đứng sau khoảng trắng/dấu mở ngoặc và trước chữ được coi là mở; đứng sau chữ và trước khoảng trắng/dấu kết câu được coi là đóng.
- Trong nháy kép: `'` hoặc `"` lồng bên trong được chuyển thành `‘…’`.
- Cặp nháy đơn cấp ngoài `'…'` được đổi thành nháy kép cong `“…”` (V02 không dùng nháy đơn làm nháy chính).
- Apostrophe giữa hai chữ cái hoặc sau chữ cái cuối từ (sở hữu cách) giữ nguyên dấu thẳng; `'90s` và `rock 'n' roll` được nhận diện là apostrophe.
- Nhánh xử lý nháy đã cong sẵn: giữ nguyên `“…”`, `‘…’`; chuyển `‘…’` cấp ngoài thành `“…”`; chuyển nháy kép cong lồng bên trong thành `‘…’`. Nhờ vậy chạy lại lần hai không đổi gì (idempotent).

**Giới hạn:** trường hợp mở/đóng nháy lắt léo (nhiều đoạn trích lồng, nháy dùng làm inch/ký hiệu phút, đoạn văn không có dấu câu rõ ràng) có thể bị đoán sai. Luôn xem trước với văn bản nhiều trích dẫn.

### 2.2. Ampersand (V03)

`&` được **giữ nguyên** khi:

1. Là một phần token dính liền: ký tự ngay trước và ngay sau đều là chữ Latin/số (`R&D`, `P&G`, `AT&T`, `Q&A`, `?a=1&b=2`).
2. Hai phía (bỏ khoảng trắng) là hai từ Latin đầy đủ, mỗi từ bắt đầu bằng chữ in hoa, không chứa ký tự tiếng Việt có dấu, và **ít nhất một từ không viết hoa toàn bộ** (`Johnson & Johnson`, `Apple & Google`, `Samsung & LG`, `Research & Development`).

`&` bị đổi thành “và” trong các trường hợp còn lại, kể cả:

- Một hoặc hai phía có chữ tiếng Việt có dấu: `Sở Kế hoạch & Đầu tư`, `Nguyễn Văn A & Trần Thị B`, `an toàn & tiết kiệm`.
- Hai phía đều là chữ viết hoa toàn bộ: `A & B`, `Bộ NN & PTNT`, `UBND & CP`.
- `&` đứng cạnh dấu câu/ngoặc: `Sở&Đầu tư` → `Sở và Đầu tư`.

**Giới hạn:** tên riêng tiếng Anh viết hoa toàn bộ (`ACME & CO`) hoặc tên tiếng Việt không dấu (`Hanoi & Halong`) có thể bị xử lý theo hướng ngược lại; tên tiếng Anh có chữ thường đầu (`eBay & PayPal`) bị đổi thành “và”. Đây là đánh đổi có chủ đích để không phá các tên/viết tắt tiếng Anh phổ biến.

### 2.3. Khoảng số trong APA

- `apa`: mọi mẫu `<chữ số>[ \t]*[-–][ \t]*<chữ số>` được đưa về `<số>–<số>` dùng en dash U+2013, không khoảng trắng: `45-67` → `45–67`, `2018 - 2023` → `2018–2023`, `45 – 67` → `45–67`.
- Bỏ qua dãy giống số điện thoại bắt đầu bằng `0` và có 2–3 nhóm số cách nhau bởi `-` hoặc khoảng trắng (ví dụ `0901-234-567`, `024-3123-4567`).
- **Không** đổi `COVID-19`, `-12` (không có chữ số bên trái), hay `12-abc`.
- **Không** tự xóa `pp.` hay `tr.` trong trích dẫn; không tự sửa khoảng trang thành `pp.` — việc dùng `p.`/`pp.`/`tr.` phụ thuộc ngữ cảnh (trích dẫn nguyên văn, chương sách, danh mục tham khảo) và nằm trong phần hướng dẫn của skill.
- **Giới hạn:** mã số có dạng `số-số` (ví dụ số hiệu `12-345`) cũng có thể bị đổi thành en dash; kiểm tra lại nếu tài liệu có nhiều mã số.

## 3. Nghị định 30/2020/NĐ-CP — add-in làm gì?

### 3.1. Trang, lề, phông, số trang

| Hạng mục | Giá trị add-in áp dụng | Nguồn |
| --- | --- | --- |
| Khổ giấy | A4: 21,0 × 29,7 cm (595,28 × 841,89 pt) | Phụ lục I, Phần I, Mục I |
| Lề | Trên 2,0 cm; dưới 2,0 cm; trái 3,0 cm; phải 1,6 cm | Mặc định trong khoảng Nghị định cho phép (trên/dưới 2–2,5 cm; trái 3–3,5 cm; phải 1,5–2 cm) |
| Phông chữ | Times New Roman, màu đen | Nghị định |
| Cỡ chữ nền | 14 pt (một số khối 11–13 pt theo quy định) | Bộ cỡ mặc định (a) |
| Giãn dòng thân bài | 1,5 dòng (`LineSpacingRule = 1` trong Word Object Model); cách đoạn sau 6 pt; thụt đầu dòng 1 cm | Trong khoảng cho phép (đơn đến 1,5 dòng; cách đoạn tối thiểu 6 pt; thụt 1–1,27 cm) |
| Số trang | Canh giữa lề trên, Times New Roman 13, ẩn trang đầu, bắt đầu từ 1 | Nghị định |
| Khoảng cách header/footer | 1,0 cm | Lựa chọn của Gọt Chữ |

Điều kiện áp dụng phần trang & số trang (add-in là COM native trên Word desktop nên luôn có đủ Word Object Model, không phụ thuộc API set):

- Chỉ áp dụng khi phạm vi là **toàn bộ tài liệu**. Khi áp dụng cho **vùng chọn**: không đổi khổ giấy/lề/số trang; chỉ định dạng các đoạn giao với vùng chọn.
- Chỉ tự thêm số trang khi tài liệu có **đúng 1 section** và header/footer (primary + first page của cả header và footer) **đang trống**.
- Nếu header/footer đã có nội dung: giữ nguyên tất cả, không đổi `DifferentFirstPageHeaderFooter`, không thêm số trang; ghi chú rõ.
- Nếu tài liệu nhiều section: đổi khổ giấy/lề cho mọi section, nhưng giữ nguyên header/footer và không tự thêm số trang; ghi chú rõ.

### 3.2. Các khối được nhận diện và định dạng

Các khối dưới đây chỉ xét **đoạn cấp thân tài liệu** (không xử lý đoạn trong bảng: giữ nguyên định dạng bảng). So khớp không phân biệt hoa/thường, bỏ dấu tiếng Việt, gộp khoảng trắng, chuẩn hóa các loại gạch về `-`, bỏ dấu hai chấm cuối khi so khớp khóa.

| Khối | Cách nhận diện | Định dạng add-in áp dụng |
| --- | --- | --- |
| Quốc hiệu | Khóa khớp `cong hoa xa hoi chu nghia viet nam` (tức `CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM` sau khi bỏ dấu) | Canh giữa, Times New Roman 13, in đậm, không nghiêng, giãn dòng đơn, không thụt đầu dòng, cách sau 0 |
| Tiêu ngữ | Khóa khớp `doc lap - tu do - hanh phuc` | Canh giữa, 14 đậm, không nghiêng, đơn, cách sau 6 pt |
| Địa danh, ngày tháng | Cả dòng dạng `[Địa danh,] ngày D tháng M năm YYYY` (cho phép dấu chấm cuối) | Canh giữa, 14 nghiêng, không đậm, đơn, cách sau 0 |
| Số, ký hiệu | Bắt đầu `Số:` (không phân biệt hoa thường) | Canh giữa, 13 thường, không đậm/nghiêng, đơn, cách sau 0 |
| Trích yếu công văn `V/v` | Bắt đầu `V/v ` (có chữ sau) | Canh giữa, 13 thường, không đậm/nghiêng, đơn, cách sau 6 pt |
| Tên loại văn bản | Dòng (sau khi bỏ dấu, viết thường, bỏ dấu hai chấm) thuộc danh sách tên loại (nghị quyết, quyết định, chỉ thị, quy chế, quy định, thông cáo, thông báo, hướng dẫn, chương trình, kế hoạch, phương án, đề án, dự án, báo cáo, biên bản, tờ trình, công văn, công điện, bản ghi nhớ, bản thỏa thuận, hợp đồng, giấy ủy quyền, giấy mời, giấy giới thiệu, giấy nghỉ phép, phiếu gửi, phiếu chuyển, phiếu báo, thư công, thuyết minh, sao y, trích sao, sao lục) **và** toàn bộ chữ cái đang in hoa | Canh giữa, 14 đậm, không nghiêng, đơn, cách trước 6 pt, cách sau 0 |
| Trích yếu “Về việc…” | Dòng không rỗng ngay sau tên loại văn bản (cho phép có dòng trống giữa) và bắt đầu `Về việc` | Canh giữa, 14 đậm, không nghiêng, đơn, cách sau 6 pt |
| Kính gửi | Bắt đầu `Kính gửi:` | Canh trái, 14 thường, không đậm/nghiêng, giãn dòng 1,5, không thụt đầu dòng, cách sau 6 pt |
| Danh sách nơi nhận của Kính gửi | Các dòng bắt đầu `-` ngay sau dòng Kính gửi (cho đến dòng không phải `-`) | Canh trái, 14 thường, không thụt đầu dòng, giãn dòng 1,5, cách sau 6 pt |
| Nơi nhận | Bắt đầu `Nơi nhận:` | Canh trái, 12 đậm nghiêng, đơn, không thụt, cách sau 0 |
| Danh sách Nơi nhận | Các dòng bắt đầu `-` hoặc `Lưu:` sau dòng Nơi nhận (bỏ qua dòng trống) | Canh trái, 11 thường, không nghiêng/đậm, đơn, không thụt, cách sau 0 |
| Quyền hạn người ký | Bắt đầu `TM.`, `KT.`, `TL.`, `TƯQ.` hoặc `Q.` | Canh giữa, 14 đậm, không nghiêng, đơn, cách trước 6 pt, cách sau 0 |
| Phụ lục | Dòng chỉ gồm `Phụ lục` hoặc `Phụ lục <số La Mã>` (cho phép dấu `:`/`.` cuối) | Canh giữa, 14 đậm, đơn, cách trước 6 pt |
| Tên phụ lục | Dòng không rỗng ngay sau dòng Phụ lục, không bắt đầu bằng `(` | Canh giữa, 14 đậm, đơn, cách sau 0 |
| Ghi chú phụ lục | Dòng bắt đầu `(` ngay sau dòng Phụ lục hoặc tên phụ lục | Canh giữa, 14 nghiêng, không đậm, đơn, cách sau 6 pt |
| Đoạn đã canh giữa | Đoạn cấp thân có `alignment = Centered` nhưng không khớp các khối trên | Giữ canh giữa (`keep`), bỏ thụt đầu dòng, giãn dòng đơn, cách sau 6 pt; không đổi phông/cỡ/in đậm |
| Thân bài | Mọi đoạn cấp thân còn lại (kể cả dòng trống) | Canh đều hai lề, 14 (thừa hưởng phông nền), giữ nguyên in đậm/nghiêng hiện có, thụt đầu dòng 1 cm, trái 0, phải 0, giãn dòng 1,5, cách trước 0, cách sau 6 pt |

**Không tự động (cố ý):**

- Đường kẻ ngang dưới Quốc hiệu/Tiêu ngữ/tên cơ quan/trích yếu (add-in không chèn thêm bảng, shape hay đối tượng lạ để tránh phá cấu trúc tài liệu).
- Bố cục hai cột trên/dưới kiểu mẫu Nghị định (tên cơ quan bên trái – Quốc hiệu bên phải; chữ ký bên phải – Nơi nhận bên trái). Gọt Chữ định dạng trên dòng hiện có, không tự tạo bảng/khung.
- Khung độ mật, khung mức độ khẩn, dấu chỉ phạm vi lưu hành, địa chỉ cơ quan ở chân trang, ký hiệu người soạn thảo/số lượng bản.
- Chức vụ và họ tên người ký (không đủ tin cậy để đoán; chỉ nhận diện dòng quyền hạn `TM./KT./…`).
- Định dạng chi tiết Điều/Khoản/Điểm, Phần/Chương/Mục, căn cứ ban hành in nghiêng, viện dẫn văn bản: các phần này nằm trong hướng dẫn của skill; add-in giữ chúng ở dạng thân bài để tránh làm đậm/in nghiêng nhầm cả đoạn văn dài.
- Bảng biểu, sơ đồ, hình ảnh, chữ ký số, bản sao (sao y/sao lục/trích sao).
- Nội dung trích yếu không bắt đầu bằng “Về việc” (ví dụ “Ban hành Kế hoạch…”) sẽ giữ kiểu thân bài.

### 3.3. Vì sao chọn lề 2,0 / 2,0 / 3,0 / 1,6 cm?

Nghị định cho phép các khoảng: lề trên và dưới 20–25 mm, lề trái 30–35 mm, lề phải 15–20 mm. Gọt Chữ chọn các giá trị mặc định hợp lệ và phổ biến trong thực hành: trên/dưới 20 mm, trái 30 mm, phải 16 mm (gần 15–20 mm). Nếu cơ quan/trường yêu cầu mốc khác trong khoảng cho phép, sửa `PAGE_LAYOUTS.admin` trong `src/core/format-plan.js` và cập nhật ghi chú/kiểm thử.

## 4. APA 7 — add-in làm gì?

### 4.1. Trang, phông, đoạn, số trang

| Hạng mục | Giá trị add-in áp dụng |
| --- | --- |
| Khổ giấy | A4: 21,0 × 29,7 cm |
| Lề | 2,54 cm cả bốn cạnh (1 inch) |
| Phông chữ nền | Times New Roman 12, màu đen |
| Giãn dòng | Đôi (`lineSpacing = 24`), trước 0, sau 0 |
| Canh lề thân bài | Trái (không canh đều), thụt đầu dòng 1,27 cm, trái 0, phải 0 |
| Mục tài liệu tham khảo | Dòng tiêu đề (xem 4.2): canh giữa, in đậm; mục sau đó: thụt treo 1,27 cm (`LeftIndent = 36 pt`, `FirstLineIndent = -36 pt`), canh trái, giãn dòng đôi |
| Số trang | Góc trên bên phải, Times New Roman 12, hiển thị mọi trang (`differentFirstPageHeaderFooter = false`) |

Điều kiện áp dụng trang & số trang giống mục 3.1: chỉ khi toàn bộ tài liệu, đúng 1 section và header/footer trống.

### 4.2. Các khối được nhận diện

| Khối | Cách nhận diện | Định dạng add-in |
| --- | --- | --- |
| Tiêu đề danh mục tài liệu tham khảo | Khóa khớp `tai lieu tham khao`, `danh muc tai lieu tham khao`, `danh muc tham khao`, `references`, `reference list` | Canh giữa, in đậm, không nghiêng, thụt đầu dòng 0, trái 0, giãn dòng đôi, trước/sau 0. Bật trạng thái “đang trong danh mục tham khảo”. |
| Mục tài liệu tham khảo | Mọi đoạn cấp thân sau tiêu đề danh mục, cho đến khi gặp `Phụ lục` / `Appendix` / `Appendices` | Canh trái, thụt treo 1,27 cm, trái 1,27 cm, phải 0, giãn dòng đôi, trước/sau 0. Kể cả dòng trống giữa các mục cũng được định dạng thụt treo (vô hại). |
| Đoạn đã canh giữa hoặc in đậm toàn đoạn (ngoài danh mục) | `Alignment = wdAlignParagraphCenter` (1) hoặc `Range.Font.Bold = -1` (không phải `9999999` mixed) | Coi là tiêu đề: giữ nguyên canh lề/thụt dòng hiện có, chỉ chuẩn hóa phông nền TNR 12, giãn dòng đôi, trước/sau 0. Không tự đổi thành canh giữa hay in đậm. |
| Phụ lục / Appendix / Appendices (sau danh mục) | Khóa khớp chính xác | Kết thúc trạng thái danh mục; giữ canh lề/thụt dòng hiện có (như tiêu đề), chuẩn hóa phông/giãn dòng/trước sau. Các đoạn sau đó trở lại thân bài APA. |
| Thân bài APA | Các đoạn cấp thân còn lại (kể cả dòng trống) | Canh trái, thụt đầu dòng 1,27 cm, trái 0, phải 0, giãn dòng đôi, trước/sau 0; giữ nguyên in đậm/nghiêng cục bộ. |

**Không tự động (cố ý):**

- Trang bìa, tóm tắt, từ khóa, phân cấp tiêu đề 5 mức (add-in chỉ “đoán” tiêu đề đã canh giữa/in đậm để không phá định dạng hiện có; không tự tạo tiêu đề).
- Nội dung trích dẫn trong bài, danh mục tài liệu tham khảo (thứ tự, in nghiêng tên sách/tạp chí, DOI, `et al.`, `&`, dấu câu quanh nháy) — nằm trong skill văn bản và cần người dùng/người kiểm tra đối chiếu.
- Bảng, hình, ghi chú bảng/hình, phụ lục, chú thích cuối.
- Chuyển động dấu câu vào/ra trong nháy: add-in chỉ đổi ký tự nháy, không tự dời dấu phẩy/chấm câu.
- Tiêu đề in đậm một phần hoặc đoạn thân có cụm in đậm đầu câu: `Range.Font.Bold` trả về `9999999` (mixed), nên đoạn đó vẫn được xử lý như thân bài (tốt); nhưng đoạn thân **in đậm toàn bộ** sẽ bị coi là tiêu đề và bỏ thụt đầu dòng. Kiểm tra lại nếu bạn in đậm cả đoạn.
- Trường hợp tiêu đề danh mục viết khác (ví dụ “Tài liệu tham khảo chính”, “Works Cited”) không được nhận diện.

### 4.3. Vì sao add-in giữ `&` trong APA?

APA dùng `&` trong trích dẫn trong ngoặc và giữa các tác giả trong danh mục tài liệu tham khảo; dùng “and” (tiếng Anh) hoặc “và” (tiếng Việt) trong câu văn xuôi tường thuật. Vì add-in không đủ tin cậy để phân biệt mọi vị trí trích dẫn với văn xuôi có tên riêng, chế độ APA **không thay `&` nào**. Nếu câu văn xuôi tiếng Việt của bạn lỡ viết `&` (ví dụ “Nguyễn & Trần cho rằng…”), hãy sửa tay thành “và”; skill văn bản sẽ nhắc.

## 5. Vì sao dùng diff rồi sửa theo toạ độ `Range`?

1. `normalizeText()` (C++ thuần trong `src/native/core/normalizer.cpp`, không gọi Word) tạo văn bản đích cho từng đoạn.
2. `hunkDiff()` (Myers diff theo ký tự trong `src/native/core/diff.cpp`, cắt tiền tố/hậu tố chung trước) tìm các đoạn ký tự tối thiểu cần thay đổi giữa văn bản cũ và mới, thay vì thay cả đoạn.
3. `wd::apply()` (`src/native/addin/word_adapter.cpp`) đọc toàn bộ dữ liệu cần thiết trước (đoạn bài chính, văn bản, `Range.Start`, canh lề, in đậm, section, header/footer; **từ 2.6.0** đọc thêm footnote, endnote, hộp chữ/hình khối và header/footer khi bật tùy chọn; đoạn có ký tự ẩn được dựng lại với `U+FFFC` + `posMap`), rồi **kiểm tra từng hunk**: tạo `Range` con trong đúng story (`doc.Range` cho bài chính; `Range.Duplicate` + `SetRange` cho footnote/endnote/hộp chữ/header/footer) và so `Range.Text` với đúng chuỗi cũ. Nếu lệch (field, content control, tracked changes…), add-in ném lỗi và **dừng trước khi ghi bất cứ thay đổi nào**.
4. Chỉ sau khi tất cả hunk khớp, add-in mới bắt đầu ghi trong một `UndoRecord` (“Gọt Chữ”) nếu Word hỗ trợ (Word 2010 trở lên):
   - sửa ký tự từ **cuối tài liệu về đầu** (gồm cả vùng mở rộng) để toạ độ các hunk phía trước không đổi; hunk thay bằng `Range.Text = chuỗiMới` hoặc `Range.Delete()` nếu rỗng (xoá sát cuối đoạn dùng `Range.Text = ""` để Word không để sót space);
   - sau đó mới định dạng đoạn, trang và header (chỉ bài chính; đọc lại collection đoạn sau khi sửa chữ).
5. Nhờ sửa đúng đoạn ký tự đích, phần chữ xung quanh giữ nguyên định dạng in đậm/nghiêng/cỡ chữ/màu (kể cả định dạng trong header/footer hay footnote). Trên Word 2010 trở lên, toàn bộ thay đổi (bài chính + vùng mở rộng: ký tự, định dạng, trang, header) nằm trong một bước hoàn tác: `Ctrl+Z` một lần là trở về nguyên trạng. Nếu có lỗi giữa chừng, add-in đóng UndoRecord và gọi `Undo` một lần để trả lại trạng thái trước đó. **Word 2007 không có `UndoRecord`:** add-in vẫn sửa bình thường nhưng không gom được thành một bước hoàn tác duy nhất — hộp thoại Kết quả sẽ ghi chú điều này.

**Kiểm thử:** `src/native/tests/tests.cpp` gồm 60 kiểm thử C++ native: V01–V05, APA, idempotent, nhận diện chuẩn, Myers diff (250 cặp chuỗi ngẫu nhiên + ca biên), kế hoạch thể thức NĐ 30/APA 7, nhãn hiển thị, từ điển bảo vệ (V01–V05/APA, không phân biệt hoa/thường, cụm chồng nhau, đọc/ghi danh sách), vùng bỏ qua (planner bỏ qua đoạn bị đánh dấu), preset (ghi/đọc, chịu lỗi, khóa chuẩn, `headersFooters`), **8 kiểm thử quy tắc tùy chọn V06–V10** (mặc định tắt; từng quy tắc; kết hợp APA + Từ điển bảo vệ; idempotent; roundtrip preset + tương thích `presets.txt` cũ) và **2 kiểm thử Thể thức riêng** (preset `standard=custom` với đủ 17 khóa `custom*`, tương thích `presets.txt` cũ, parse dấu phẩy/kẹp khoảng; `planCustom`, `PageLayoutSpec::fromCustom`, quy tắc ký tự Custom = General) và **2 kiểm thử Trợ lý APA 7** (gợi ý Heading 1–5; kiểm tra danh mục tham khảo ABC/trích dẫn). `WordAdapter` được kiểm chứng thủ công/automation trong Word desktop 64-bit (Microsoft 365 trên Windows): admin, APA, quy định chung, bảng, vùng chọn, header có sẵn, hoàn tác một bước, theo dõi thay đổi, vùng bỏ qua/từ điển bảo vệ, preset/mặc định, quy tắc tùy chọn V06–V10, vùng mở rộng footnote/endnote/hộp chữ/header-footer, Gọt hàng loạt, Thể thức riêng và Trợ lý APA 7; xem [`KIEN-TRUC.md`](KIEN-TRUC.md) mục 6.

## 6. Bảo mật & quyền riêng tư

- Không backend, không telemetry, không lưu nội dung tài liệu.
- Toàn bộ xử lý chạy trong tiến trình Word trên máy; add-in là DLL native C++ (COM in-proc) đăng ký trong `HKCU` (không cần quyền Admin, không cần .NET Framework).
- Không có kết nối mạng tự động; chỉ mở trình duyệt tới GitHub khi người dùng bấm các nút **Quy tắc / Hướng dẫn / Báo lỗi**.
- Log `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi sự kiện nạp/ngắt và lỗi kỹ thuật, không ghi văn bản tài liệu.
- Khi báo lỗi công khai, xóa thông tin nhạy cảm khỏi văn bản mẫu.

## 7. Danh sách kiểm tra trước khi Gọt

- [ ] Đã lưu bản sao tài liệu (`Ctrl+S` / **Save a Copy**) — khuyến nghị, dù trên Word 2010 trở lên mỗi lần Gọt đều hoàn tác được bằng một lần `Ctrl+Z` (Word 2007 không gom được một bước hoàn tác).
- [ ] Đã chọn đúng chuẩn (hoặc kiểm tra lại chuẩn tự động nhận diện bằng **Xem trước**).
- [ ] Đã chọn đúng phạm vi (toàn bộ hay vùng chọn).
- [ ] Với tài liệu có nhiều tên riêng tiếng Anh, trích dẫn lồng hoặc mã số dạng `số-số`: đã xem trước các chỗ đổi.
- [ ] Đã biết header/footer hiện có sẽ được giữ nguyên (không tự thêm số trang).
- [ ] Sau khi Gọt: kiểm tra lại trang bìa, tiêu đề mục, bảng/hình, danh mục tài liệu tham khảo và các khối thể thức chưa được tự động hóa.
- [ ] Nếu đã bật **Theo dõi thay đổi**: duyệt các revision trong thẻ **Review** (Accept/Reject) trước khi Gọt tiếp hoặc lưu bản cuối.
- [ ] Đã thêm tên riêng/thương hiệu/tiêu đề đặc biệt vào **Từ điển bảo vệ** (nếu cần) và tô nền vàng / đặt bookmark `gotchu_skip` cho đoạn muốn giữ nguyên hoàn toàn (xem mục 9).
- [ ] Nếu dùng thường xuyên một chuẩn/phạm vi: đã chọn đúng preset hoặc bấm **Lưu làm mặc định** trong Tùy chọn để **Gọt nhanh** dùng đúng thiết lập (xem mục 10).
- [ ] Đã bấm **Xem trước**, xem chỗ sửa tô đỏ gạch ngang/xanh trong tab **Xem trước** và danh sách Trước → Sau ở tab **Chi tiết thay đổi**; muốn lưu lại thì bấm **Sao chép báo cáo** (xem mục 11).
- [ ] Nếu muốn chuẩn hóa thêm khoảng trắng, dấu ba chấm, gạch đầu dòng, vị trí dấu thanh hoặc ngày tháng: đã bật đúng quy tắc trong tab **Quy tắc thêm** (mặc định tắt) và kiểm tra lại Xem trước (xem mục 12).
- [ ] Tài liệu có footnote/endnote/hộp chữ/hình khối hoặc cần sửa chữ trong header/footer có sẵn: đã xem lại Xem trước/Chi tiết (các vùng này chỉ sửa ký tự, không áp thể thức) và bật tùy chọn **Sửa chữ trong đầu/chân trang có sẵn** nếu muốn (xem mục 13).
- [ ] Nếu Gọt hàng loạt: đã sao lưu thư mục/tệp gốc (nhất là khi chọn **Ghi đè** — không thể hoàn tác bằng `Ctrl+Z`), chọn đúng chuẩn/quy tắc/kiểu lưu và đóng các tệp cần Gọt đang mở trong Word (xem mục 14).
- [ ] Nếu dùng Thể thức riêng: đã kiểm tra khổ giấy, lề, phông, cỡ, giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn, vị trí/ẩn số trang và xem trước; đã lưu thành preset riêng (“Đại học X”, “Cơ quan Y”…) hoặc lưu làm mặc định nếu dùng thường xuyên (xem mục 15).
- [ ] Nếu dùng **Trợ lý APA 7**: đã tạo trang bìa từ biểu mẫu (kiểm tra lại tiêu đề/tác giả/đơn vị/môn học/giảng viên/ngày), xem lại danh sách gợi ý Heading 1–5 (dùng “Bỏ qua” cho dòng không phải tiêu đề, kiểm tra cấp 4–5 có dấu chấm cuối) và đọc kỹ báo cáo kiểm tra danh mục tham khảo — báo cáo **chỉ để tham khảo, không tự sửa tài liệu** (xem mục 16).

## 8. Theo dõi thay đổi (Track Changes)

Gọt Chữ có thể ghi mọi thay đổi của mình thành **revision của Word** để bạn duyệt như bình thường thay vì sửa trực tiếp.

### 8.1. Bật/tắt

- Nút **Theo dõi thay đổi** trên tab **Gọt Chữ** (toggle) hoặc ô **Theo dõi thay đổi (Track Changes)** trong **Tùy chọn & Xem trước** — hai nơi đồng bộ với nhau.
- Lựa chọn được ghi nhớ trong `HKCU\Software\BeSuaIT\Gotchu\TrackChanges` (`1` = bật, `0` = tắt; mặc định tắt). Khi bật, thanh trạng thái Word hiển thị thêm “Theo dõi thay đổi: bật”.
- Nút này **độc lập** với nút Track Changes của Word: nếu Word đang bật Track Changes sẵn thì mọi sửa đổi vẫn được Word ghi revision dù nút của Gọt Chữ đang tắt.

### 8.2. Khi bật, Gọt Chữ làm gì?

1. Ghi nhớ trạng thái hiện tại của Word: `Document.TrackRevisions`, `Document.TrackFormatting` (và không đụng tới nếu tài liệu đang được bảo vệ).
2. Bật `TrackRevisions = true` và `TrackFormatting = true` trong lúc ghi.
3. Sửa ký tự/dấu câu, định dạng đoạn, khổ giấy/lề và số trang như bình thường — mọi thay đổi thành revision (chèn/xoá ký tự, định dạng đoạn, thuộc tính section/header…).
4. Khôi phục **đúng trạng thái ban đầu** của `TrackRevisions`/`TrackFormatting` sau khi ghi xong, kể cả khi có lỗi giữa chừng (Word đang bật sẵn thì vẫn bật; đang tắt thì trở về tắt).
5. Toàn bộ lần Gọt vẫn nằm trong một `UndoRecord` trên Word 2010+: nhấn `Ctrl+Z` một lần sẽ hoàn tác cả lần Gọt (và xoá các revision vừa tạo).

### 8.3. Sau khi Gọt

- Hộp thoại **Kết quả** có mục **THEO DÕI THAY ĐỔI (TRACK CHANGES)** ghi số revision đã tạo (ví dụ “Đã ghi 9 thay đổi thành revision của Word…”) và nhắc duyệt trong thẻ **Review**.
- Nếu Word đang bật Track Changes sẵn nhưng nút của Gọt Chữ đang tắt, mục này ghi “Word đang bật Track Changes nên … thay đổi được ghi thành revision”.
- Nút **Theo dõi thay đổi** chỉ điều khiển cách Gọt Chữ ghi; nó không tự bật/tắt Track Changes của Word sau khi Gọt xong (Word được khôi phục như trước).
- Các revision được tạo theo đúng tác giả Word hiện tại của bạn; Gọt Chữ không đổi màu hiển thị markup (theo thiết lập Word).

### 8.4. Giới hạn

- **Tài liệu đang có revision chưa duyệt:** Gọt Chữ dừng trước khi sửa và báo “Tài liệu đang có thay đổi chưa được duyệt (Track Changes)…”. Hãy **Accept/Reject** hết trong thẻ **Review** rồi Gọt lại. Điều này áp dụng cả khi revision đến từ lần Gọt trước hoặc từ Word.
- **Tài liệu đang được bảo vệ** (Protect Document): Gọt Chữ không bật `TrackRevisions`/`TrackFormatting` để tránh để lại trạng thái dư (Word không cho tắt lại TrackRevisions khi đã bảo vệ); thao tác ghi báo lỗi như trước và tài liệu không đổi thiết lập Track Changes.
- **Word 2007:** `TrackRevisions`, `TrackFormatting`, `Revisions` đều có trong Word Object Model từ Word 2007; tuy nhiên Word 2007 không có `UndoRecord` nên không gom được một bước hoàn tác (các revision vẫn được ghi và duyệt bình thường).
- Nếu lần Gọt chỉ đổi thiết lập trang/định dạng mà Word không ghi nhận revision nào, hộp thoại Kết quả ghi chú rõ điều đó.
- Theo dõi thay đổi định dạng làm tăng số revision (mỗi đoạn/khối có thể có một revision định dạng) — đây là hành vi của Word, không phải lỗi.

## 9. Từ điển bảo vệ & vùng bỏ qua

Hai cơ chế bổ trợ cho các giới hạn heuristic của quy tắc V01–V05/APA (và V06–V10 khi bật), cấu hình trong **Tùy chọn & Xem trước**.

### 9.1. Từ điển bảo vệ

- **Mục đích:** giữ nguyên chính xác một từ/cụm từ (tên riêng, thương hiệu, tiêu đề đặc biệt, viết tắt…) mà không muốn bất kỳ quy tắc ký tự/dấu câu nào đụng tới — ví dụ `ACME & CO`, `eBay & PayPal`, `Works Cited`, `A, B, và C`, `2020-2025`.
- **Nhập liệu:** ô **TỪ ĐIỂN BẢO VỆ** (tab **Từ điển bảo vệ** trong Tùy chọn) — mỗi dòng một từ/cụm; dòng trống bị bỏ qua; dòng bắt đầu bằng `#` là ghi chú; khoảng trắng đầu/cuối mỗi dòng bị cắt; tối đa 1.000 mục, mỗi mục tối đa 300 ký tự. Có thể sửa trực tiếp tệp `%LOCALAPPDATA%\Gotchu\protected-terms.txt` (UTF-8, mỗi dòng một mục).
- **Khớp:** chuỗi con (substring) **không phân biệt hoa/thường**; các lần khớp chồng lấn được gộp thành một vùng bảo vệ; nếu một mục nằm trong mục dài hơn thì cả vùng đó được giữ nguyên.
- **Tác dụng:** mọi quy tắc V01–V05/APA (gạch, nháy, `&`, phẩy trước “và”, khoảng số en dash) và V06–V10 khi bật (khoảng trắng, dấu ba chấm, gạch đầu dòng, dấu thanh, ngày tháng) **không sửa** ký tự bên trong vùng bảo vệ; phần văn bản ngoài vùng bảo vệ vẫn được Gọt bình thường (dấu nháy bao quanh một cụm được bảo vệ vẫn được chuyển cong). Số thay đổi trong Kết quả/Xem trước chỉ tính phần thực sự được sửa (không tính ký tự trong vùng bảo vệ).
- **Không tác dụng lên thể thức:** từ điển bảo vệ không ngăn việc áp thể thức NĐ 30/APA cho đoạn chứa cụm đó (canh lề, giãn dòng, phông chữ… vẫn theo chuẩn); muốn giữ cả đoạn, dùng vùng bỏ qua bên dưới.
- **Lưu:** tệp từ điển được ghi ngay khi đóng hộp thoại Tùy chọn (kể cả bấm **Đóng**/Esc), không cần bấm Áp dụng; nội dung chuẩn hoá (bỏ trùng, bỏ ghi chú) được lưu lại. Gỡ cài đặt sẽ xoá thư mục `%LOCALAPPDATA%\Gotchu` (gồm tệp từ điển).

### 9.2. Vùng bỏ qua

- **Bỏ qua đoạn tô nền vàng** (mặc định bật): đoạn có `HighlightColorIndex = wdYellow` (7) — hoặc đoạn chỉ được tô vàng một phần (Word trả về `wdUndefined`, Gọt Chữ kiểm tra từng từ để tìm màu vàng) — được bỏ qua **hoàn toàn**: không sửa ký tự/dấu câu và không áp thể thức (phông, cỡ, canh lề, giãn dòng, thụt dòng… giữ nguyên như trước khi Gọt).
- **Bỏ qua đoạn có bookmark `gotchu_skip`** (mặc định bật): đoạn giao với vùng bookmark tên `gotchu_skip` (không phân biệt hoa/thường) được bỏ qua hoàn toàn như trên.
  - **Lưu ý tên bookmark:** Word không cho phép dấu gạch nối `-` trong tên bookmark (báo “Bad bookmark name”), nên tên thực tế trong Word là **`gotchu_skip`**. Gọt Chữ vẫn nhận thêm `gotchu-skip` nếu tài liệu có sẵn bookmark đó.
  - Bookmark nên bao trùm toàn bộ đoạn (chọn đoạn → Insert → Bookmark → gõ `gotchu_skip` → Add). Nếu bookmark chỉ phủ một phần đoạn, cả đoạn vẫn được bỏ qua.
  - **Vùng mở rộng (từ 2.6.0):** đoạn trong footnote, endnote, hộp chữ/hình khối hoặc header/footer được bỏ qua khi **tô nền vàng** (kiểm tra trên chính đoạn đó); bookmark `gotchu_skip` chỉ áp dụng cho đoạn trong bài chính (bookmark của Word thuộc story bài chính).
- **Tắt tùy chọn:** bỏ tích ô tương ứng trong Tùy chọn (lưu trong registry `SkipYellowHighlight`, `SkipBookmark`; mặc định thiếu khóa = bật). Tắt xong đoạn sẽ được Gọt bình thường như mọi đoạn khác.
- **Tác dụng phụ có chủ đích:**
  - Đoạn bị bỏ qua không được tính vào số đoạn đã kiểm tra và không tham gia nhận diện chuẩn tự động; hộp thoại Kết quả ghi “Đã bỏ qua N đoạn…”.
  - Trong dàn thể thức (NĐ 30/APA), đoạn bị bỏ qua được planner coi như “không định dạng”: các đoạn sau vẫn được nhận diện bình thường nhưng không dựa vào nội dung đoạn bị bỏ qua (ví dụ dòng “Về việc…” ngay sau tên loại bị bỏ qua sẽ không được nhận là trích yếu).
  - Nếu **tất cả** đoạn trong phạm vi đều bị bỏ qua, Gọt Chữ báo lỗi “Tất cả đoạn trong phạm vi đã chọn đều bị bỏ qua…” và không sửa gì.
  - Khổ giấy/lề/số trang (khi áp NĐ 30/APA cho toàn tài liệu) vẫn được áp dụng như bình thường — vùng bỏ qua chỉ tác động tới đoạn.
- **Tương tác với Theo dõi thay đổi:** đoạn bị bỏ qua không tạo revision nào; phần còn lại vẫn được ghi revision bình thường khi bật Theo dõi thay đổi.

## 10. Thiết lập mặc định & preset

Mỗi **profile** lưu 6 lựa chọn cơ bản, 1 tùy chọn đầu/chân trang và 5 quy tắc tùy chọn V06–V10 (mặc định tắt):

| Trường | Ý nghĩa | Giá trị mặc định nhà máy |
| --- | --- | --- |
| `standard` | Chuẩn áp dụng: `auto` (tự nhận diện), `general`, `admin`, `apa` | `auto` |
| `scope` | Phạm vi: `document` (toàn bộ) hoặc `selection` (vùng chọn) | `document` |
| `text` | Bật/tắt **Sửa ký tự & dấu câu** | bật |
| `layout` | Bật/tắt **Áp dụng thể thức trình bày (NĐ 30 / APA 7)** | bật |
| `skipYellow` | Bỏ qua đoạn tô nền vàng | bật |
| `skipBookmark` | Bỏ qua đoạn có bookmark `gotchu_skip` | bật |
| `headersFooters` | **Sửa chữ trong đầu/chân trang có sẵn** (chỉ sửa ký tự, không đổi bố cục) | tắt |
| `v06Spaces` | Bật/tắt **V06 — Khoảng trắng thừa** | tắt |
| `v07Ellipsis` | Bật/tắt **V07 — Dấu ba chấm** (`...` → `…`) | tắt |
| `v08Bullets` | Bật/tắt **V08 — Gạch đầu dòng** (`•`, `▪`, `+` → `-`) | tắt |
| `v09Tone` | **V09 — Vị trí dấu thanh**: `keep` (giữ nguyên), `old` (kiểu cũ: hoà, thuỷ, khoẻ), `new` (kiểu mới: hòa, thủy, khỏe) | `keep` |
| `v10Dates` | Bật/tắt **V10 — Ngày tháng NĐ 30** (`ngày 5 tháng 1 năm 2026` → `ngày 05 tháng 01 năm 2026`) | tắt |

**Theo dõi thay đổi (Track Changes)** không nằm trong profile — nút bật/tắt trên ribbon và ô trong Tùy chọn vẫn là thiết lập riêng, đã được ghi nhớ độc lập. **Từ điển bảo vệ** cũng là danh sách dùng chung, không thuộc preset. Chi tiết 5 quy tắc tùy chọn: xem mục 12.

### 10.1. Mặc định, thiết lập hiện tại và nút Áp dụng

- **Mặc định** là profile lưu trong khối `[default]` của `%LOCALAPPDATA%\Gotchu\presets.txt`. Khi Word nạp add-in, *thiết lập hiện tại* được khởi tạo từ mặc định (gồm cả phạm vi → nút **Chỉ vùng chọn** trên ribbon bật/tắt tương ứng).
- **Gọt nhanh** dùng *thiết lập hiện tại*: nếu `standard` khác `auto`, Gọt nhanh dùng đúng chuẩn đó (không tự nhận diện — Kết quả không có dòng “Tự động nhận diện”); nếu `text` và `layout` đều tắt (hoặc chuẩn là Quy định chung mà `text` tắt) → báo “Hãy chọn ít nhất một việc…”. Nút **Chỉ vùng chọn** trên ribbon luôn đổi được phạm vi cho phiên hiện tại và cập nhật vào thiết lập hiện tại.
- **Áp dụng** trong Tùy chọn & Xem trước: áp dụng các lựa chọn trong hộp thoại cho lần Gọt này, đồng thời đặt chúng làm *thiết lập hiện tại* của phiên (và ghi nhớ ô Theo dõi thay đổi / tùy chọn bỏ qua như trước). **Không** tự thay đổi *mặc định* đã lưu hay preset.
- **Lưu làm mặc định**: lưu toàn bộ profile (6 lựa chọn cơ bản + tùy chọn `headersFooters` + 5 quy tắc tùy chọn V06–V10) đang chọn trong hộp thoại thành khối `[default]`; thiết lập hiện tại cũng được đặt bằng mặc định mới. Lần mở Word sau, Gọt nhanh dùng mặc định này.
- **Khôi phục mặc định**: hỏi xác nhận, đặt `[default]` về giá trị nhà máy trong bảng trên, nạp lại vào hộp thoại và áp dụng cho thiết lập hiện tại. **Các preset đã lưu không bị xóa.**
- Ô **Theo dõi thay đổi** trong hộp thoại vẫn chỉ có hiệu lực khi bấm **Áp dụng** (như trước).

### 10.2. Preset và chuyển nhanh

- **Thanh PRESET** trên cùng hộp thoại Tùy chọn: `— Tùy chỉnh —`, `Mặc định`, rồi các preset đã lưu. Chọn một mục để nạp profile vào các ô (chuẩn, phạm vi, sửa ký tự, áp thể thức, bỏ qua), tùy chọn **Sửa chữ trong đầu/chân trang có sẵn** **và** 5 quy tắc tùy chọn V06–V10; sửa bất kỳ ô nào sẽ tự chuyển về `— Tùy chỉnh —` (khi giá trị không còn trùng `Mặc định` hay preset nào). Ô Theo dõi thay đổi và Từ điển bảo vệ không đổi khi chọn preset.
- **Lưu thành preset…**: mở hộp thoại đặt tên (gợi ý sẵn theo chuẩn đang chọn hoặc tên preset đang chọn); tên tối đa 60 ký tự, không được trùng tên dành riêng (`Mặc định`, `Tùy chỉnh`, `Default`, `Custom`). Nếu tên đã tồn tại → hỏi ghi đè. Tối đa **30 preset**.
- **Xóa preset**: chỉ xóa được preset đã lưu (không xóa Mặc định/Tùy chỉnh), có hỏi xác nhận.
- **Menu Áp dụng preset** trên tab **Gọt Chữ** (Word 2007–365): gồm *Áp dụng thiết lập mặc định*, từng preset đã lưu, và *Quản lý preset…* (mở Tùy chọn & Xem trước). Chọn preset → đặt làm thiết lập hiện tại (kể cả phạm vi của preset) rồi **Gọt ngay** trên tài liệu/vùng chọn theo đúng profile đó; Kết quả hiển thị như bình thường. Chọn *Áp dụng thiết lập mặc định* cũng chạy ngay với profile mặc định (không đổi khối `[default]`).
- Preset mẫu (chỉ tạo khi chưa có `presets.txt`): **Văn bản cơ quan** (Hành chính NĐ 30, toàn tài liệu, bật sửa ký tự/thể thức/bỏ qua) và **Tiểu luận APA** (APA 7, tương tự); cả hai để **tắt** 5 quy tắc tùy chọn V06–V10. Có thể sửa đè hoặc xóa như preset thường.

### 10.3. Lưu trữ & giới hạn

- Tệp `%LOCALAPPDATA%\Gotchu\presets.txt` (UTF-8 có BOM) gồm khối `[default]` và các khối `[preset]`; mỗi khối có `name=…` (với preset) và các dòng `standard=`, `scope=`, `text=`, `layout=`, `skipYellow=`, `skipBookmark=`, `headersFooters=`, `v06Spaces=`, `v07Ellipsis=`, `v08Bullets=`, `v09Tone=`, `v10Dates=`; dòng bắt đầu bằng `#`/`;` là ghi chú; khóa lạ bị bỏ qua; giá trị boolean chấp nhận `1/0`, `true/false`, `on/off`, `yes/no`; `v09Tone` nhận `keep`/`old`/`new` (hoặc `0`/`1`/`2`); giá trị sai/thiếu dùng mặc định an toàn (`auto`, `document`, bật; quy tắc tùy chọn và `headersFooters` thiếu khóa = tắt/`keep`). Tên preset trùng (không phân biệt hoa/thường) hoặc rỗng bị bỏ qua khi đọc.
- Tệp được ghi khi đóng hộp thoại Tùy chọn (kể cả **Đóng**/Esc) nếu có thay đổi preset/mặc định. Xóa tệp = quay về mặc định nhà máy kèm 2 preset mẫu (riêng tùy chọn bỏ qua được lấy từ registry `SkipYellowHighlight`/`SkipBookmark` nếu đang có, để nâng cấp mềm từ 2.2.0).
- Registry `SkipYellowHighlight`/`SkipBookmark` tiếp tục được ghi theo thiết lập hiện tại để tương thích tài liệu; nguồn chính thức từ 2.3.0 là profile trong `presets.txt`.
- Gỡ cài đặt xóa cả `presets.txt` và `protected-terms.txt` trong `%LOCALAPPDATA%\Gotchu`.
- Nếu nhiều preset có cùng profile, mục **Mặc định** được ưu tiên khi tự chọn trong thanh PRESET; nếu không trùng, mục đầu tiên trùng được chọn.

## 11. Xem trước trực quan & Chi tiết thay đổi

Từ **2.4.0**, vùng bên phải hộp thoại **Tùy chọn & Xem trước** là một thanh tab gồm **Xem trước**, **Chi tiết thay đổi** và **Từ điển bảo vệ**; từ **2.5.0** có thêm tab **Quy tắc thêm** (V06–V10). Nút **Xem trước** vẫn là nơi duy nhất tính toán bản xem trước; đổi bất kỳ thiết lập nào (preset, chuẩn, phạm vi, sửa ký tự/thể thức, Theo dõi thay đổi, tùy chọn bỏ qua, nội dung Từ điển bảo vệ, quy tắc tùy chọn V06–V10, Khôi phục mặc định) sẽ **xóa bản xem trước cũ** và tắt nút **Sao chép báo cáo** cho tới khi bấm **Xem trước** lại.

### 11.1. Tab Xem trước (tô màu thay đổi)

- Văn bản xem trước hiển thị **thay đổi nội tuyến** ngay trong dòng:
  - **Đỏ + gạch ngang**: phần ký tự cũ sẽ bị bỏ (ví dụ `&`, dấu `"` thẳng, `–` dài, dấu phẩy bị xóa).
  - **Xanh đậm**: phần ký tự mới được thêm (ví dụ `và`, nháy cong `“…”`, `-` ngắn, en dash `–` của APA).
  - **Không màu**: phần giữ nguyên.
- Dòng chú thích ngay trên khung xem trước ghi rõ quy ước màu và giới hạn **30.000 ký tự**; văn bản dài hơn được cắt ở 30.000 ký tự đầu kèm dòng “(còn … ký tự; bản xem trước đã rút gọn)”.
- Bản xem trước dùng đúng dữ liệu thật của lần Gọt: chuẩn áp dụng (tự nhận diện hoặc chọn tay), phạm vi, từ điển bảo vệ, đoạn bỏ qua (tô vàng/bookmark — hiển thị nguyên văn, không tô màu) và tùy chọn **Sửa ký tự & dấu câu** cùng các quy tắc tùy chọn V06–V10 đang bật/tắt.
- **Thể thức** (NĐ 30 / APA 7) không được dàn trang trong khung xem trước — chỉ liệt kê trong ô **Kết quả xem trước** (số khối dự kiến) và trong tab **Chi tiết thay đổi**.
- Kỹ thuật: khung xem trước là **RichEdit** (`Msftedit.dll` → lớp `RICHEDIT50W`; nếu không có thì `Riched20.dll` → `RichEdit20W`); nếu cả hai đều không tải được, Gọt Chữ lùi về ô `EDIT` văn bản thuần (hiển thị văn bản sau khi Gọt, dòng chú thích đổi thành “Xem trước dạng văn bản thuần (không tô màu)”).

### 11.2. Tab Chi tiết thay đổi

- **Theo đoạn:** mỗi đoạn có thay đổi mở đầu bằng `Đoạn N — X thay đổi:`; mỗi thay đổi một dòng `• [Quy tắc] Trước: […] → Sau: […]`. Phần rỗng hiển thị `(trống)` (ví dụ khi bỏ phẩy: `Trước: [,] → Sau: [(trống)]`).
- **So khớp theo token (từ 2.5.0):** danh sách dùng diff theo token (từ/số, cụm khoảng trắng, dấu câu) thay vì từng ký tự rời, nên đọc dễ hơn: `Trước: [hoà] → Sau: [hòa]`, `Trước: [5] → Sau: [05]`, `Trước: ["...  ] → Sau: [”… ]`. Các thay đổi sát nhau (cách nhau 1–2 khoảng trắng) được gộp chung một dòng; chuỗi chỉ gồm khoảng trắng hiển thị bằng `·` cho space và `→` cho tab (ví dụ `Trước: [··] → Sau: [·]`, `Trước: [·] → Sau: [(trống)]`). Đoạn quá dài (hơn ~1.200 token) tự quay về diff ký tự.
- **Nhãn quy tắc** được gán theo heuristic từ cặp cũ → mới (một thay đổi có thể mang nhiều nhãn, nối bằng ` + `):
  - **V01 — gạch dài → gạch ngắn**, **V02 — nháy thẳng → nháy cong** (nháy kép), **V03 — “&” → “và”**, **V04 — bỏ phẩy trước “và”**, **V05 — nháy đơn cong (trích lồng)**, **APA — khoảng số → gạch en dash** (khi chuẩn là APA 7), còn lại là **Khác**.
  - Với quy tắc tùy chọn đang bật: **V06 — khoảng trắng thừa**, **V07 — dấu ba chấm → …**, **V08 — gạch đầu dòng → -**, **V09 — vị trí dấu thanh** (kiểu cũ ↔ kiểu mới), **V10 — ngày tháng NĐ 30** (đệm `0`, ví dụ `5` → `05`).
- **Theo thể thức:** khi lần xem trước có áp thể thức, sau phần ký tự là mục `Thể thức dự kiến (<chuẩn>):` liệt kê từng đoạn `• Đoạn N — <kiểu khối>` (ví dụ `đoạn thân bài APA`, `Quốc hiệu`, `Nơi nhận`…). Nếu tắt **Sửa ký tự & dấu câu**, danh sách chỉ còn phần thể thức.
- **Giới hạn danh sách:** hiển thị tối đa **500** thay đổi ký tự và **500** dòng thể thức; phần còn lại ghi “(còn … thay đổi khác; danh sách đã rút gọn)”. Không có thay đổi nào ghi “Không có thay đổi ký tự/dấu câu hay thể thức.”
- Trước khi bấm **Xem trước**, tab hiển thị gợi ý “Bấm ‘Xem trước’ để xem danh sách thay đổi theo đoạn và quy tắc.”

### 11.3. Nút Sao chép báo cáo

- Chỉ bật sau khi **Xem trước** thành công; bấm để sao chép **báo cáo văn bản thuần** (UTF-16, `CF_UNICODETEXT`) vào clipboard, gồm 3 phần: tiêu đề `Gọt Chữ — Báo cáo xem trước`, phần tóm tắt của ô **Kết quả xem trước**, mục **CHI TIẾT THAY ĐỔI** (đúng nội dung tab Chi tiết) và mục **VĂN BẢN SAU KHI GỌT** (văn bản cuối cùng **không** chứa ký tự cũ bị gạch ngang; rút gọn 30.000 ký tự nếu quá dài).
- Sau khi sao chép, Gọt Chữ báo “Đã sao chép báo cáo vào clipboard.” (hoặc lỗi “Không sao chép được vào clipboard.” nếu clipboard bị chiếm). Bấm khi chưa xem trước (nút bị vô hiệu) không có tác dụng.
- Báo cáo tiện để dán vào email/ghi chú/kiểm tra chéo trước khi bấm **Áp dụng**. Bản xem trước và báo cáo chỉ đọc — không sửa tài liệu.

### 11.4. Giới hạn

- Nhãn quy tắc trong Chi tiết chỉ mang tính **heuristic** theo cặp ký tự cũ/mới của từng thay đổi; khi một thay đổi gộp nhiều phép sửa, nhãn có thể gồm nhiều quy tắc hoặc rơi vào **Khác** dù kết quả cuối vẫn đúng.
- Cỡ chữ/màu trong khung xem trước chỉ để minh họa (Consolas 9,5 pt, đỏ gạch ngang/xanh đậm); không phản ánh phông, cỡ hay thể thức thật của tài liệu sau khi Gọt.
- **Xem trước** không thay đổi tài liệu, không tạo revision, không đổi Undo stack; mọi thay đổi chỉ xảy ra khi bấm **Áp dụng** (hoặc các nút Gọt nhanh/preset trên ribbon).

## 12. Quy tắc tùy chọn V06–V10 (mặc định tắt)

Từ **2.5.0**, tab **Quy tắc thêm** trong **Tùy chọn & Xem trước** cung cấp 5 quy tắc mới. **Mặc định tất cả đều tắt** (V09 = *Giữ nguyên*) để hành vi của Gọt Chữ giống hệt bản trước: chỉ khi bạn bật ô (hoặc chọn kiểu cho V09) thì quy tắc đó mới chạy. Quy tắc đang bật được áp dụng cho **Xem trước**, **Chi tiết thay đổi**, **Áp dụng**, **Gọt nhanh**, các nút Gọt theo chuẩn và preset.

Thứ tự chạy: V01–V05/APA trước, rồi **V07 → V08 → V09 → V10 → V06** (V06 dọn khoảng trắng sau cùng). Mọi quy tắc tôn trọng **Từ điển bảo vệ** (không sửa bên trong cụm được bảo vệ) và **vùng bỏ qua** (đoạn tô vàng / bookmark `gotchu_skip` không bị sửa gì).

### 12.1. V06 — Khoảng trắng thừa

- Bỏ space/tab **trước dấu câu**: `. , ; : ! ? …` và trước dấu đóng ngoặc `) ] }` — ví dụ `nói :` → `nói:`, `( xem )` → `(xem)`, `chờ …` → `chờ…`.
- Bỏ space/tab **ngay sau dấu mở ngoặc** `( [ {` — ví dụ `( xem` → `(xem`.
- **Gộp nhiều space/tab liền nhau** thành một space — ví dụ `Anh  nói` → `Anh nói`; dãy tab cũng gộp thành một space.
- Bỏ space/tab **cuối đoạn**.
- **Không đụng** khoảng trắng thụt lề đầu đoạn (và đầu dòng sau ngắt dòng mềm `Shift+Enter`), không đổi khoảng trắng không ngắt (NBSP), không sửa khoảng trắng bên trong Từ điển bảo vệ.
- Mỗi lần bỏ/gộp tính 1 thay đổi (`khoảng trắng thừa`). Trong **Chi tiết thay đổi**, phần chỉ có khoảng trắng hiển thị bằng `·` (space) / `→` (tab).

### 12.2. V07 — Dấu ba chấm

- `...` (3 dấu chấm liên tiếp) → `…` (U+2026). Ví dụ `chờ chút ...` → `chờ chút …`.
- `..` (2 dấu chấm) giữ nguyên; `....` → `….`; `......` → `……`. Chạy lại không đổi (idempotent).
- Nếu bật kèm V06, space trước `…` cũng bị bỏ (`chờ chút…`).

### 12.3. V08 — Gạch đầu dòng

- Ở **đầu đoạn** (sau khoảng trắng thụt lề hoặc sau ngắt dòng mềm), thống nhất các ký hiệu gạch đầu dòng `•` (U+2022), `▪` (U+25AA) và `+` thành `-` — ví dụ `• Mục một` → `- Mục một`, `▪Mục` → `-Mục`, `+ Mục ba` → `- Mục ba`.
- `+` chỉ được đổi khi theo sau là khoảng trắng/tab hoặc chữ cái (đầu mục kiểu `+Mục`), nhờ vậy **không** đổi `+84 123…` (số điện thoại), `+5`, `+ (biểu thức)` hay phép cộng giữa dòng (`A + B`). `•`/`▪` giữa dòng cũng không đổi.
- Không tự thêm space sau `-` nếu vốn không có; nếu bật kèm V06, nhiều space sau `-` được gộp còn một.
- Hữu ích nhất khi chuẩn hóa văn bản NĐ 30 (các danh sách thường trộn nhiều kiểu ký hiệu gạch đầu dòng).

### 12.4. V09 — Vị trí dấu thanh kiểu cũ/mới

- Chỉ áp dụng cho **vần mở** `oa`, `oe`, `uy` ở **cuối âm tiết** (không có phụ âm cuối), là chỗ hai kiểu đặt dấu thanh khác nhau:
  - **Kiểu cũ** (`old`): `hoà, thuỷ, khoẻ, thoả, tuỳ, nguỵ` — dấu thanh trên nguyên âm thứ hai.
  - **Kiểu mới** (`new`): `hòa, thủy, khỏe, thỏa, tùy, ngụy` — dấu thanh trên nguyên âm thứ nhất.
- Chọn một trong ba mức trong ô **V09 — Vị trí dấu thanh**: *Giữ nguyên (mặc định)* / *Kiểu cũ* / *Kiểu mới*. Quy tắc đổi qua lại cả hai chiều (kiểu cũ → mới hoặc mới → cũ), xử lý cả chữ hoa (`HOÀ` ↔ `HÒA`, `THUỶ` ↔ `THỦY`, `KHOẺ` ↔ `KHỎE`).
- **Không đổi**: âm tiết có phụ âm cuối như `hoàn`, `toàn`, `hoàng` (dấu luôn nằm trên nguyên âm chính) và các từ có `qu` như `quý`, `quỳ`, `quỷ`, `quỹ`, `quỵ` (`qu` là phụ âm đầu, không phải vần `uy`).
- Chỉ đổi vị trí dấu thanh, không đổi chính tả/nội dung khác; chạy lại không đổi. Mỗi âm tiết được đổi tính 1 thay đổi (`vị trí dấu thanh`).

### 12.5. V10 — Ngày tháng NĐ 30

- Chuẩn hóa dạng ngày tháng đầy đủ: `ngày D tháng M năm YYYY` → `ngày 0D tháng 0M năm YYYY` (đệm `0` cho ngày/tháng chỉ có 1 chữ số) — ví dụ `Hà Nội, ngày 5 tháng 1 năm 2026` → `Hà Nội, ngày 05 tháng 01 năm 2026`.
- Không phân biệt hoa/thường ở các từ khóa (`Ngày`, `Tháng`, `Năm`, `NGÀY`…); cho phép khoảng trắng/tab giữa các phần và **giữ nguyên** khoảng trắng gốc (bật kèm V06 sẽ gộp lại). Ngày/tháng đã đủ 2 chữ số được giữ nguyên.
- Chỉ nhận ngày **1–31**, tháng **1–12**, năm **đúng 4 chữ số**; dạng thiếu năm (`ngày 5 tháng 1`), năm 2 chữ số (`năm 26`) hoặc giá trị không hợp lệ (`ngày 35 tháng 13 năm 2026`) được giữ nguyên. Không xử lý dạng số `5/1/2026` hay `05-01-2026`.
- Mỗi chữ số `0` được đệm tính 1 thay đổi (`ngày tháng → 05/01`), nên `ngày 5 tháng 1 năm 2026` được tính 2 thay đổi.
- Quy tắc chạy khi bạn bật ô này ở bất kỳ chuẩn nào (Quy định chung, Hành chính, APA 7); tên “NĐ 30” phản ánh văn phong đích (dòng ngày tháng trong văn bản hành chính đều có 2 chữ số).

### 12.6. Lưu trong preset & giới hạn

- Cả 5 quy tắc nằm trong profile (xem bảng mục 10): khóa `v06Spaces`, `v07Ellipsis`, `v08Bullets`, `v09Tone`, `v10Dates` trong `%LOCALAPPDATA%\Gotchu\presets.txt` (khối `[default]` và từng `[preset]`). `presets.txt` cũ thiếu các khóa này được đọc là **tắt/`keep`** — không tự bật khi nâng cấp. Preset mẫu (Văn bản cơ quan, Tiểu luận APA) cũng để tắt cả 5.
- Bật/tắt một quy tắc (hoặc đổi V09) sẽ chuyển thanh PRESET sang `— Tùy chỉnh —`, xóa bản xem trước cũ và tắt nút **Sao chép báo cáo**; cần bấm **Xem trước** lại. Chọn preset sẽ nạp lại đúng trạng thái quy tắc của preset đó (ví dụ preset mẫu → tắt hết).
- Tóm tắt **Xem trước** thêm dòng `Quy tắc thêm: V06, V07, V08, V09 kiểu mới, V10.` khi có quy tắc bật; dòng `Ký tự & dấu câu: … thay đổi: …` và hộp thoại **Kết quả** liệt kê riêng từng loại (`khoảng trắng thừa`, `dấu ba chấm → …`, `gạch đầu dòng → -`, `vị trí dấu thanh`, `ngày tháng → 05/01`).
- Các quy tắc này cố ý **không** sửa: nội dung bên trong Từ điển bảo vệ/đoạn bỏ qua, khoảng trắng thụt lề đầu đoạn, `qu` và vần có phụ âm cuối (V09), số điện thoại/biểu thức có `+` (V08), ngày tháng thiếu/sai (V10). Với tài liệu có nhiều ngoại lệ, hãy bật từng quy tắc và kiểm tra kỹ tab **Xem trước** + **Chi tiết thay đổi** trước khi **Áp dụng** (hoặc dùng **Theo dõi thay đổi** để duyệt revision).

## 13. Mở rộng phạm vi xử lý ký tự (footnote, endnote, hộp chữ, đầu/chân trang)

Từ **2.6.0**, khi **Sửa ký tự & dấu câu** bật, Gọt Chữ không chỉ sửa bài chính mà còn sửa ký tự/dấu câu trong các **story mở rộng** — đặc biệt cần cho APA 7 vì trích dẫn và khoảng số thường nằm trong footnote/endnote.

### 13.1. Phạm vi

| Vùng | Xử lý | Ghi chú |
| --- | --- | --- |
| **Bài chính** (kể cả bảng) | Ký tự/dấu câu + thể thức (NĐ 30 / APA 7) | Như trước; đoạn có footnote/endnote reference mark hoặc neo hình vẫn được sửa đúng nhờ xử lý ký tự ẩn (mục 13.3) |
| **Footnote** (`doc.Footnotes`) | Chỉ ký tự/dấu câu | Mọi đoạn trong từng footnote, kể cả footnote nhiều đoạn; không áp thể thức |
| **Endnote** (`doc.Endnotes`) | Chỉ ký tự/dấu câu | Tương tự footnote; rất hữu ích cho APA 7 (`45-67` → `45–67`, nháy cong, giữ `&`) |
| **Hộp chữ/hình khối** (`doc.Shapes`) | Chỉ ký tự/dấu câu | Mọi shape có `TextFrame.HasText`, kể cả text box nằm trong **nhóm** (`GroupItems`, đệ quy); mọi đoạn trong hộp; không áp thể thức |
| **Header/footer đã có nội dung** | Chỉ ký tự/dấu câu — **chỉ khi bật tùy chọn** | Tùy chọn **Sửa chữ trong đầu/chân trang có sẵn** (mặc định **tắt**, khóa `headersFooters` trong profile/preset); cả 3 loại primary / first page / even pages của từng section; bỏ qua header/footer đang `LinkToPrevious`; không đổi bố cục, không chèn/đổi số trang |

- Quy tắc áp dụng cho vùng mở rộng giống hệt bài chính: V01–V05/APA (theo chuẩn đang dùng) và các quy tắc tùy chọn V06–V10 đang bật (mục 12), tôn trọng **Từ điển bảo vệ**.
- **Không áp thể thức** cho vùng mở rộng: không đổi phông/cỡ/in đậm/nghiêng, không canh lề/thụt dòng/giãn dòng, không đổi PageSetup hay thêm số trang trong footnote/endnote/hộp chữ/header/footer. Header/footer chỉ được sửa đúng những ký tự đích, phần định dạng xung quanh giữ nguyên.
- Header/footer **đang trống** vẫn để nguyên cho cơ chế thêm số trang tự động của NĐ 30/APA (như trước); header/footer có nội dung mà bật tùy chọn thì phần số trang tự động vẫn không được thêm (đã có nội dung) và thông báo “Header/footer đang có nội dung…” được cập nhật để giải thích.

### 13.2. Phạm vi “Chỉ vùng chọn”, bỏ qua & báo cáo

- **Chỉ vùng chọn** (nút trên ribbon hoặc ô **Vùng chọn** trong Tùy chọn): chỉ xử lý các đoạn được chọn trong **bài chính**; không đụng footnote, endnote, hộp chữ/hình khối hay header/footer (giữ nguyên hành vi cũ).
- **Vùng bỏ qua:** đoạn trong vùng mở rộng bị **tô nền vàng** (cả đoạn hoặc một phần) sẽ được bỏ qua (không sửa ký tự); bookmark `gotchu_skip` chỉ áp dụng cho đoạn bài chính (bookmark của Word thuộc story bài chính).
- **Xem trước:** văn bản các vùng mở rộng được nối sau bài chính (cùng kiểu tô màu đỏ/xanh), dòng tóm tắt thêm `Vùng mở rộng: chú thích chân trang: N đoạn, chú thích cuối trang: N đoạn, hộp chữ/hình khối: N, đầu/chân trang: N đoạn.` (kèm `bỏ qua (tô vàng): N đoạn` nếu có).
- **Chi tiết thay đổi:** mỗi vùng có tiêu đề riêng thay cho `Đoạn N`: `Chú thích chân trang 1 — …`, `Chú thích cuối trang 1 — …`, `Hộp chữ/hình khối 1 — …`, `Đầu trang (mục 1) — …`, `Chân trang (mục 1) — …` (thêm `(trang đầu)` / `(trang chẵn)` cho first-page / even-pages).
- **Kết quả:** thêm mục **VÙNG MỞ RỘNG (CHÚ THÍCH, HÌNH KHỐI, ĐẦU/CHÂN TRANG)** liệt kê số đoạn đã xử lý từng loại (và số đoạn bỏ qua nếu có); số vị trí đã sửa / số đoạn đã kiểm tra trong mục Ký tự & dấu câu đã gồm cả vùng mở rộng.
- **Sao chép báo cáo:** phần `VĂN BẢN SAU KHI GỌT` nối tiếp văn bản đã sửa của các vùng mở rộng sau bài chính (mỗi đoạn một dòng).

### 13.3. Ký tự ẩn, kiểm tra toạ độ & hoàn tác

- Trong Word, đoạn có **footnote/endnote reference mark** (hoặc neo hình nội tuyến…) chiếm vị trí ký tự trong `Range` nhưng `Range.Text` không trả về ký tự đó. Gọt Chữ dựng lại văn bản với ký hiệu giữ chỗ `U+FFFC` tại đúng vị trí các ký tự ẩn (tìm bằng tìm kiếm nhị phân độ dài `Range.Text` tiền tố, chỉ chạy khi độ dài `Range` lớn hơn `Range.Text`), nhờ vậy:
  - hunk không bao giờ cắt ngang ký tự ẩn → **không làm mất dấu tham chiếu footnote/endnote**;
  - toạ độ hunk ↔ `Range` luôn 1:1 với Word (kể cả đoạn có nhiều footnote/endnote hoặc nội tuyến trong cùng đoạn);
  - ký hiệu `U+FFFC` được lọc bỏ khi hiển thị Xem trước/Chi tiết/báo cáo và khi tính layout/detection.
- **Kiểm tra toạ độ (fail-closed):** trước khi ghi, mọi hunk trong mọi story đều được tạo `Range` con đúng story (bài chính dùng `Document.Range`; footnote/endnote/text box/header/footer dùng `Range.Duplicate` + `SetRange` trên story gốc) và so `Range.Text` với văn bản cũ; lệch → dừng ngay, báo “Không xác định được dùng vị trí ký tự cần sửa trong Word…” và **chưa sửa gì**.
- **Hoàn tác & Track Changes:** toàn bộ thay đổi (bài chính + mọi vùng mở rộng, kể cả header/footer) nằm trong **cùng một `UndoRecord`**, ghi theo thứ tự ngược từ cuối về đầu; `Ctrl+Z` một lần khôi phục tất cả (đã kiểm chứng automation: một `Undo(1)` trả lại nguyên trạng bài chính, footnote nhiều đoạn, endnote, hộp chữ, nhóm hình và header/footer cùng định dạng). Khi bật **Theo dõi thay đổi**, sửa đổi trong vùng mở rộng cũng được Word ghi revision như bình thường.

### 13.4. Giới hạn

- Không xử lý **comment** (chưa có trong phạm vi), **tracked changes có sẵn** (vẫn chặn như trước khi tài liệu còn revision chưa duyệt), **hộp chữ/hình khối nằm trong header/footer** và **hình nội tuyến** (`InlineShapes` không có `TextFrame`).
- Chỉ xử lý text box/hình khối ở lớp thân tài liệu (`Document.Shapes` + `GroupItems`); text box lồng trong canvas/khung vẽ phức tạp có thể không được nhận diện.
- **Field** (ví dụ số trang, cross-reference) trong header/footer/hộp chữ: nếu kết quả field chứa ký tự bị quy tắc sửa, Gọt Chữ có thể thay ký tự trong vùng kết quả field; số trang chỉ gồm chữ số nên không bị ảnh hưởng bởi V01–V05/APA (trừ khi bật V06–V10 tác động khoảng trắng/ngày tháng xung quanh).
- **Chọn một phần chú thích/hộp chữ** không được hỗ trợ: **Chỉ vùng chọn** chỉ áp dụng cho bài chính; muốn giới hạn trong footnote/hộp chữ, hãy tô vàng phần cần giữ nguyên hoặc dùng **Xem trước** kiểm tra trước.
- Với tài liệu quan trọng, vẫn nên lưu bản sao hoặc bật **Theo dõi thay đổi**; kiểm tra kỹ tab **Chi tiết thay đổi** (các tiêu đề `Chú thích…`, `Hộp chữ/hình khối…`, `Đầu trang…`, `Chân trang…`) trước khi **Áp dụng**.

## 14. Gọt hàng loạt (nhiều tệp `.docx` / cả thư mục)

Từ **2.7.0**, nút **Gọt hàng loạt…** trên tab **Gọt Chữ** mở hộp thoại cùng tên (`IDD_BATCH`, `src/native/addin/batch.cpp`) để Gọt lần lượt nhiều tệp mà không cần mở từng tệp.

### 14.1. Thêm tệp & thư mục

- **Thêm tệp…**: hộp thoại Open cho chọn **nhiều tệp** một lúc; chỉ tệp có đuôi `.docx` (không phân biệt hoa/thường) mới được thêm. Tệp có đuôi khác (`.doc`, `.docm`, `.pdf`, `.txt`…) bị bỏ qua.
- **Thêm thư mục…**: chọn thư mục bằng hộp thoại thư mục chuẩn (`IFileOpenDialog` + `FOS_PICKFOLDERS`); quét các tệp `.docx` trực tiếp trong thư mục theo thứ tự tên (không phân biệt hoa/thường). Bật **Gồm cả thư mục con khi thêm thư mục** để quét cả thư mục con (đệ quy). Tệp tạm của Word (`~$…docx`) luôn bị bỏ qua.
- Danh sách hiển thị đường dẫn đầy đủ, không thêm trùng (so sánh đường dẫn không phân biệt hoa/thường), tối đa **2000 tệp**. **Xóa hết** làm trống danh sách. Thư mục không có `.docx` nào sẽ báo “Không tìm thấy tệp .docx nào trong thư mục đã chọn.”.
- Khi thêm thư mục không bật đệ quy, chỉ tệp ở lớp ngoài cùng được thêm; muốn lấy thêm thư mục con, bật ô đệ quy rồi thêm lại (tệp đã có không bị trùng). Thao tác thêm chỉ thay đổi danh sách chờ, **chưa sửa tệp nào**.

### 14.2. Thiết lập trong hộp thoại

Các ô được điền sẵn theo **thiết lập hiện tại** (giống **Gọt nhanh**/lần Gọt gần nhất) nhưng thay đổi trong đây **không** ghi đè thiết lập hiện tại, preset hay mặc định đã lưu:

- **Chuẩn áp dụng**: `Tự động nhận diện (khuyên dùng)` — mỗi tệp được nhận diện riêng bằng cùng bộ dấu hiệu như Gọt nhanh; hoặc ép `Quy định chung — V01 đến V05`, `Hành chính & hồ sơ dự án — NĐ 30/2020/NĐ-CP`, `Học thuật — APA 7`, `Thể thức riêng (tùy chỉnh)` — dùng đúng `CustomLayout` của **thiết lập hiện tại** (muốn dùng preset “Đại học X”, hãy chọn preset đó trong **Tùy chọn & Xem trước** hoặc menu **Áp dụng preset** trước, rồi mở Gọt hàng loạt; xem mục 15).
- **Sửa ký tự & dấu câu** (mặc định bật), **Áp dụng thể thức (NĐ 30 / APA 7 / riêng)** (mặc định bật; chỉ có tác dụng khi chuẩn áp dụng là Hành chính, APA hoặc Thể thức riêng — ví dụ ép Hành chính cho tệp vốn là văn bản thường vẫn áp thể thức), **Sửa chữ trong đầu/chân trang có sẵn** (mặc định tắt) — cùng ý nghĩa như trong **Tùy chọn & Xem trước**.
- **Quy tắc thêm**: V06 khoảng trắng thừa, V07 dấu ba chấm, V08 gạch đầu dòng, V10 ngày tháng NĐ 30 (đều mặc định tắt) và V09 vị trí dấu thanh (`Giữ nguyên (mặc định)` / kiểu cũ / kiểu mới).
- Nếu tắt cả **Sửa ký tự & dấu câu** lẫn **Áp dụng thể thức** (hoặc chuẩn không có thể thức) thì mỗi tệp báo lỗi “Không có việc để làm với chuẩn đã nhận diện…”.
- **Từ điển bảo vệ** đang dùng và tùy chọn bỏ qua mặc định (tô vàng + bookmark `gotchu_skip`) luôn được áp dụng cho từng tệp.
- Hộp thoại không có nút Gọt nhanh riêng: muốn dùng đúng thiết lập đã lưu, hãy chọn chuẩn/quy tắc tương ứng trong hộp thoại.

### 14.3. Kiểu lưu

- **Lưu bản sao cạnh tệp gốc (hậu tố `-gotchu`)** (mặc định): tệp kết quả là `<tên>-gotchu.docx` trong **cùng thư mục** với tệp gốc (`01-general.docx` → `01-general-gotchu.docx`). Nếu tệp bản sao đã tồn tại, nó bị ghi đè; tệp gốc không bị sửa. Tệp gốc chỉ đọc vẫn sao chép được (bản sao có thuộc tính bình thường).
- **Ghi đè tệp gốc (có xác nhận)**: trước khi chạy, hộp thoại hỏi `Ghi đè sẽ thay thế trực tiếp N tệp gốc và không thể hoàn tác nếu chưa sao lưu. Tiếp tục ghi đè?`; chọn **No** thì không làm gì (danh sách, tệp giữ nguyên), chọn **Yes** mới ghi đè. Tệp chỉ đọc bị từ chối với thông báo riêng; tệp gốc được ghi đè không thể khôi phục bằng `Ctrl+Z` — hãy sao lưu trước.
- **Tệp không có thay đổi** (không có hunk ký tự nào và không áp thể thức mới): báo `• … (không có thay đổi — bỏ qua)`, **không** tạo bản sao và **không** ghi đè. Vì vậy ở chế độ ghi đè, tệp đã chuẩn được giữ nguyên tuyệt đối.
- **Tệp đang mở trong Word** (cùng phiên Word đang chạy lệnh) hoặc **đang bị khóa bởi chương trình khác**: báo lỗi riêng và bỏ qua tệp đó, các tệp khác vẫn tiếp tục. Tệp bản sao `-gotchu.docx` đang mở trong Word cũng được kiểm tra tương tự.

### 14.4. Cách xử lý từng tệp

1. Kiểm tra tệp: tồn tại, không phải thư mục, đọc được; ở chế độ ghi đè thì không chỉ đọc; đọc 4 byte đầu phải là chữ ký ZIP (`PK`) của gói OOXML — tệp hỏng hoặc đã đặt mật khẩu/mã hóa (thực chất là tệp OLE, không phải ZIP) bị từ chối ngay với thông báo rõ ràng, tránh để Word treo ở hộp thoại mật khẩu/sửa lỗi.
2. Mở tệp bằng `Documents.Open` (Word đang chạy ẩn cảnh báo, tắt `ScreenUpdating`), kích hoạt tài liệu, tạm đặt `TrackRevisions = false` để kết quả không kèm revision mới bất kể tệp gốc có bật Track Changes. (Tài liệu có tracked changes chưa duyệt vẫn bị chặn bởi cơ chế fail-closed của `wd::apply` như khi Gọt thường.)
3. Xác định chuẩn: **Tự động** → `detect(snapshot.processableText)` trên chính tệp đó; hoặc dùng chuẩn ép trong hộp thoại.
4. Gọi `wd::apply(..., useSelection=false, ...)` — đúng chuẩn, ký tự, thể thức, quy tắc V06–V10, **Từ điển bảo vệ**, bỏ qua tô vàng/`gotchu_skip`; mọi kiểm tra toạ độ `Range.Text` và một `UndoRecord` vẫn diễn ra như khi Gọt trong tài liệu đang mở (không có “Chỉ vùng chọn” cho hàng loạt).
5. Nếu có thay đổi: ghi đè bằng `Save`, hoặc lưu bản sao bằng `SaveAs(<tên>-gotchu.docx, 12)` (tương thích cả Word 2007 lẫn 2010+). Nếu không có thay đổi: không lưu. Đóng tài liệu (`Close(0)`) trước khi sang tệp kế tiếp.
6. Sau khi xong tất cả, kích hoạt lại tài liệu người dùng đang mở trước đó và khôi phục `ScreenUpdating`/`DisplayAlerts` của Word. Lỗi ở một tệp chỉ ảnh hưởng tệp đó; các tệp khác vẫn được xử lý.

### 14.5. Báo cáo & trạng thái

- Trong lúc chạy: dòng trạng thái hiện `Đang xử lý i/N: <tên tệp>`, danh sách/thiết lập và nút **Gọt hàng loạt**/**Đóng** bị khóa (không đóng hộp thoại giữa chừng). Khung **KẾT QUẢ** được cập nhật dần theo từng tệp.
- Mỗi dòng kết quả:
  - `✓ <nguồn> → <bản sao> (N vị trí đã sửa)` hoặc thêm `, có áp thể thức` khi có áp thể thức;
  - `✓ <tệp> (đã ghi đè, N vị trí đã sửa[, có áp thể thức])` ở chế độ ghi đè;
  - `• <tệp> (không có thay đổi — bỏ qua)`;
  - `✗ <tệp>: <lý do>` — lý do cụ thể: tệp đang mở trong Word, tệp bản sao đang mở, tệp chỉ đọc, tệp đang được chương trình khác sử dụng, không có quyền đọc, không phải `.docx` hợp lệ (hoặc đặt mật khẩu), không mở/không kích hoạt/lưu được, không có việc để làm với chuẩn đã chọn…
- Dòng trạng thái cuối: `Xong: N tệp — X thành công, Y lỗi.` (tệp không có thay đổi vẫn tính là “thành công” vì đã xử lý không lỗi). Kết quả được giữ cho đến lần **Gọt hàng loạt** kế tiếp hoặc khi bấm **Xóa hết**.

### 14.6. Giới hạn & lưu ý

- Chỉ xử lý tệp `.docx` thường (không `.doc`, `.docm`, `.dotx`, `.pdf`, tệp mã hóa/mật khẩu). Không xử lý tệp đang mở trong Word.
- Không có **Chỉ vùng chọn**, không xem trước/chi tiết từng tệp trước khi ghi, không dừng/hủy giữa chừng, không gộp nhiều tệp thành một, không ghi log ra tệp. Muốn xem trước một tệp đặc biệt, hãy mở tệp đó và dùng **Tùy chọn & Xem trước** như bình thường.
- Ghi đè là thao tác trực tiếp trên đĩa, **không thể hoàn tác bằng `Ctrl+Z`**; hãy sao lưu trước. Bản sao `-gotchu` bị ghi đè nếu đã tồn tại; tệp gốc có tên đã kết thúc bằng `-gotchu` sẽ sinh thêm `-gotchu-gotchu.docx` (không tự nhận biết).
- Tệp trên ổ đĩa mạng/OneDrive phải có sẵn trên máy (đã đồng bộ) và ghi được; tệp đang đồng bộ/khóa có thể báo lỗi mở hoặc lưu.
- Hộp thoại chạy trên luồng Word nên giao diện Word tạm không phản hồi trong lúc xử lý nhiều tệp lớn; chờ dòng trạng thái `Xong: …` trước khi tiếp tục.
- Tệp kết quả dùng đúng cơ chế của Gọt thường: vùng mở rộng (footnote/endnote/hộp chữ/header-footer) chỉ sửa ký tự, header/footer có sẵn chỉ sửa chữ khi bật tùy chọn, bảng chỉ sửa ký tự, không xử lý comment/tracked changes có sẵn… (xem mục 13). Với văn bản quan trọng, hãy thử trên bản sao và kiểm tra kỹ một vài tệp đại diện trước khi chạy cả thư mục.

## 15. Thể thức riêng (Custom layout) — tự định nghĩa thể thức trường/cơ quan

Từ **2.8.0**, ngoài **Quy định chung**, **Hành chính (NĐ 30)** và **Học thuật (APA 7)**, Gọt Chữ cho phép tự định nghĩa thể thức trình bày và lưu thành nhiều **preset riêng** — ví dụ “Đại học X”, “Cơ quan Y”, “Báo cáo dự án” — để dùng lại cho **Xem trước**, **Áp dụng**, **Gọt nhanh**, menu **Áp dụng preset** và **Gọt hàng loạt**.

### 15.1. Mở & chỉnh thể thức riêng

1. Mở **Tùy chọn & Xem trước** → tab thứ 5 **Thể thức riêng**.
2. Chọn chuẩn **Thể thức riêng (tùy chỉnh)** ở ô **CHUẨN ÁP DỤNG**, hoặc chỉ cần sửa bất kỳ ô nào trong tab — Gọt Chữ tự chuyển chuẩn sang Thể thức riêng, tự bật ô **Áp dụng thể thức**, xóa bản xem trước cũ và cập nhật bảng **CHUẨN NÀY LÀM GÌ?** với tóm tắt thể thức đang dùng.
3. Các mục có thể đặt:

| Mục | Ý nghĩa & giới hạn |
| --- | --- |
| **Khổ giấy** | Combo `A4` (21 × 29,7 cm), `A5` (14,8 × 21 cm), `Letter` (21,59 × 27,94 cm), `Legal` (21,59 × 35,56 cm), `Tùy chỉnh` + hai ô **Rộng (cm)** / **Cao (cm)** (5–60 cm). Chọn combo tự điền Rộng/Cao; sửa Rộng/Cao trùng một khổ mẫu tự chọn lại combo, không trùng thì `Tùy chỉnh`. **Đặt Rộng > Cao để xoay ngang (landscape)** — Gọt Chữ đặt `Orientation` tương ứng. |
| **Lề** | **Lề trên / dưới / trái / phải (cm)** — mỗi lề 0–10 cm; tổng lề trái + phải (hoặc trên + dưới) phải nhỏ hơn khổ giấy ít nhất 1 cm (còn vùng nội dung). |
| **Cách đầu/chân trang** | **Cách đầu trang (cm)**, **Cách chân trang (cm)** — 0–10 cm (`HeaderDistance`/`FooterDistance`). |
| **Phông chữ** | Chọn nhanh Times New Roman, Arial, Calibri, Cambria, Georgia, Verdana, Tahoma, Courier New hoặc tự nhập tên phông khác (không để trống, tối đa 64 ký tự). |
| **Cỡ chữ** | 6–72 pt (nhập số thập phân được, vd `12.5`). |
| **Giãn dòng** | Số **lần** 0,8–5,0: `1` = dòng đơn (`LineSpacingRule 0`), `1,5` = 1,5 dòng (`1`), `2` = dòng đôi (`2`); các mức khác (vd `1,15`, `1,25`) dùng bội số của Word (`LineSpacingRule 5`, `LineSpacing = 12 × lần` điểm). |
| **Thụt đầu dòng** | −5…5 cm. Dương = thụt đầu dòng; **âm = thụt treo** (hanging indent) — hữu ích cho danh mục tài liệu tham khảo kiểu trường. |
| **Canh lề** | `Trái`, `Giữa`, `Phải`, `Đều hai bên` — canh lề thân bài. |
| **Trước đoạn / Sau đoạn** | Khoảng cách trước/sau đoạn (pt) 0–100 (`SpaceBefore`/`SpaceAfter`). |
| **Vị trí số trang** | `Không đánh số trang`, `Đầu trang — trái/giữa/phải`, `Chân trang — trái/giữa/phải`. Số trang dùng chính phông và cỡ chữ đã chọn. |
| **Ẩn số trang ở trang đầu** | Bật `DifferentFirstPageHeaderFooter` để trang đầu không có số trang (áp dụng khi có đánh số trang). |

4. Số thập phân nhập bằng dấu chấm (`2.5`) hoặc dấu phẩy (`2,5`) đều được; trong bản xem trước/kết quả, số hiển thị theo ngôn ngữ giao diện (tiếng Việt dùng dấu phẩy).
5. Giá trị sai (chữ trong ô số, ngoài khoảng, lề vượt khổ giấy, phông rỗng) bị chặn ngay khi **Xem trước**, **Áp dụng**, **Lưu thành preset…** hoặc **Lưu làm mặc định** kèm thông báo nêu rõ mục và khoảng hợp lệ; con trỏ được đưa về ô sai và hộp thoại vẫn mở. Các ô khi đang gõ dở chỉ dùng giá trị mặc định/kẹp tạm cho bảng tóm tắt, không ghi vào tài liệu.

### 15.2. Thể thức riêng được áp dụng thế nào

- **Quy tắc ký tự:** chuẩn Thể thức riêng dùng đúng quy tắc ký tự/dấu câu của **Quy định chung** (V01–V05) cùng các quy tắc tùy chọn **V06–V10** đang bật, Từ điển bảo vệ và vùng bỏ qua. Nó **không** dùng quy tắc APA (giữ `&`, en dash khoảng số) — nếu cần kiểu APA, hãy chọn chuẩn APA 7.
- **Đoạn được áp thể thức:** mọi đoạn cấp thân bài **trừ** đoạn nằm trong bảng và đoạn bị bỏ qua (tô vàng / bookmark `gotchu_skip`); đoạn trong bảng vẫn được sửa ký tự nhưng giữ nguyên phông/cỡ/canh lề/giãn dòng.
- **Đoạn đã canh giữa** (thuộc tính canh giữa có sẵn của đoạn): được giữ **canh giữa** và **không thụt đầu dòng**, vẫn nhận phông/cỡ/giãn dòng/khoảng cách đoạn theo thể thức riêng — tiện cho tiêu đề đang canh giữa.
- **In đậm / nghiêng** có sẵn của từng đoạn/chữ được giữ nguyên (chỉ đặt phông, cỡ, màu đen).
- **Phần trang:** áp cho **mọi section** của tài liệu khổ giấy, hướng giấy, 4 lề, khoảng cách đầu/chân trang (khi không ở chế độ **Chỉ vùng chọn**). Ở chế độ **Chỉ vùng chọn**, chỉ đoạn được chọn nhận định dạng, không đổi khổ giấy/lề/số trang (như NĐ 30/APA).
- **Số trang:** chỉ thêm khi tài liệu có **một section** và **vùng sẽ chèn số trang** (đầu trang nếu chọn Đầu trang, hoặc chân trang nếu chọn Chân trang) đang trống (cả trang đầu lẫn trang thường). Khác với NĐ 30/APA (kiểm tra cả header lẫn footer), Thể thức riêng chỉ kiểm tra đúng vùng đích — nhờ vậy có thể có sẵn tên trường/cơ quan ở đầu trang mà vẫn chèn số trang ở chân trang. Nếu vùng đích đã có nội dung, Gọt Chữ giữ nguyên và ghi chú “Vùng đầu/chân trang dành cho số trang đang có nội dung…” (`note.page_number_area_present`). Tài liệu nhiều section: vẫn áp khổ giấy/lề nhưng không tự thêm số trang (giữ nguyên header/footer hiện có).
- **Không đụng:** footnote/endnote/hộp chữ/header/footer có sẵn (trừ sửa ký tự như mục 13), không tự tạo tiêu đề, đường kẻ, khung, không dàn lại bảng, không sửa nội dung danh mục tài liệu tham khảo.
- **Một `Ctrl+Z`** hoàn tác toàn bộ lần Gọt (Word 2010 trở lên).

### 15.3. Lưu thành nhiều preset (“Đại học X”, “Cơ quan Y”…)

- Chỉnh xong thể thức trong tab **Thể thức riêng**, bấm **Lưu thành preset…** (thanh PRESET phía trên) → đặt tên (vd `Đại học X`) → **Lưu preset**. Preset lưu **toàn bộ** lựa chọn hiện tại: chuẩn (thường là Thể thức riêng), phạm vi, sửa ký tự/thể thức, bỏ qua, quy tắc V06–V10, tùy chọn đầu/chân trang và **toàn bộ thể thức riêng** (khổ giấy, lề, phông, cỡ, giãn dòng, thụt dòng, canh lề, khoảng cách đoạn, khoảng cách đầu/chân trang, vị trí số trang, ẩn trang đầu).
- Tạo tiếp “Cơ quan Y” bằng cách sửa các ô rồi **Lưu thành preset…** lần nữa. Tối đa 30 preset, tên tối đa 60 ký tự; trùng tên sẽ hỏi ghi đè; không thể đặt tên “Mặc định”/“Tùy chỉnh” (và các dạng tiếng Anh tương ứng).
- Các preset được ghi vào `%LOCALAPPDATA%\Gotchu\presets.txt` khi **đóng hộp thoại** (kể cả **Đóng**/Hủy, không cần Áp dụng). Thiếu khóa `custom*` (tệp từ bản ≤ 2.7.0 hoặc preset không phải Thể thức riêng) = thể thức riêng mặc định (A4, lề 2/2/3/1,5 cm, Times New Roman 14, giãn dòng 1,5, thụt đầu dòng 1 cm, canh đều, trước 0/sau 6 pt, số trang chân trang giữa, không ẩn trang đầu).
- **Dùng lại:**
  - Chọn preset ở thanh **PRESET** trong Tùy chọn & Xem trước → các ô phản ánh đúng thể thức của preset; bấm **Xem trước** / **Áp dụng**.
  - Menu **Áp dụng preset** trên tab **Gọt Chữ** → chọn `Đại học X` / `Cơ quan Y` → Gọt ngay theo preset đó (không cần mở Tùy chọn).
  - **Lưu làm mặc định** → mọi lần **Gọt nhanh** sau đó (kể cả sau khi mở lại Word) đều dùng thể thức riêng đó.
  - **Gọt hàng loạt**: chọn chuẩn `Thể thức riêng (tùy chỉnh)` trong hộp thoại Gọt hàng loạt để dùng thể thức riêng của **thiết lập hiện tại** (muốn dùng preset nào, hãy chọn preset đó trước bằng menu **Áp dụng preset** hoặc **Lưu làm mặc định**).
- **Khóa lưu trong `presets.txt`:** `standard=custom` cùng 17 khóa `customPageWidth`, `customPageHeight`, `customMarginTop`, `customMarginBottom`, `customMarginLeft`, `customMarginRight`, `customHeaderDistance`, `customFooterDistance`, `customFont`, `customFontSize`, `customLineSpacing`, `customFirstLineIndent`, `customAlign` (`left|center|right|justify`), `customSpaceBefore`, `customSpaceAfter`, `customPageNumber` (`none|header-left|header-center|header-right|footer-left|footer-center|footer-right`), `customHideFirstPage` (`1|0`). Giá trị số dùng dấu chấm; đọc chịu lỗi: số sai/ngoài khoảng giữ mặc định hoặc bị kẹp trong khoảng hợp lệ.

### 15.4. Xem trước, Kết quả & giới hạn

- **Xem trước** ghi rõ `Chuẩn áp dụng: Thể thức riêng (tùy chỉnh) (chọn tay)`, mục `Thể thức dự kiến (Thể thức riêng):` với số đoạn thân bài / đoạn canh giữa, và dòng `Thể thức riêng: khổ 16 × 24 cm, lề T/B/Tr/P 1,5/2,5/2/1,8 cm, Arial 12,5 pt, giãn dòng 1,25 lần, thụt đầu dòng 0,6 cm, canh Phải, trước đoạn 4 pt, sau đoạn 8 pt, số trang: Chân trang — phải, ẩn số trang ở trang đầu.` (khi chọn Không đánh số trang: `không đánh số trang.`).
- **Chi tiết thay đổi** có các dòng `• Đoạn N — thân bài` / `• Đoạn N — đoạn canh giữa` dưới mục `Thể thức dự kiến (Thể thức riêng):`; báo cáo Sao chép có đầy đủ tóm tắt/chi tiết/văn bản sau Gọt.
- **Kết quả** có mục `THỂ THỨC — Thể thức riêng (tùy chỉnh)`, dòng `→ Thiết lập: …` và 2 ghi chú riêng (đoạn canh giữa; đoạn trong bảng/đoạn bỏ qua).
- **Giới hạn:** không tự nhận diện block tiêu đề/trích yếu như NĐ 30 hay tiêu đề/mục tham khảo như APA; chỉ áp một kiểu thân bài + giữ đoạn canh giữa. Không tạo khung/đường kẻ/trang bìa, không dàn lại bảng, không đổi phông/định dạng bảng, không đổi phông chữ ký/ghi chú. Không áp thể thức cho footnote/endnote/hộp chữ. Số trang chỉ áp cho tài liệu một section. Word có thể làm tròn/snap giá trị lề, khoảng cách theo đơn vị twip (sai số rất nhỏ). Tên phông phải có trên máy; Word sẽ thay thế nếu thiếu. Với văn bản nhiều section hoặc có header/footer phức tạp, hãy kiểm tra lại sau khi Áp dụng và dùng `Ctrl+Z` nếu chưa vừa ý.

## 16. Trợ lý APA 7 (trang bìa, gán Heading 1–5, kiểm tra danh mục tham khảo)

Từ **2.9.0**, nút **Trợ lý APA 7…** trên tab **Gọt Chữ** mở hộp thoại `Trợ lý APA 7` (`IDD_APA`, 3 tab). Đây là công cụ **hỗ trợ thêm** cho bài viết APA 7, tách khỏi chuẩn APA 7 của Gọt Chữ; hai thao tác ghi (trang bìa, Heading) đều gom trong một `UndoRecord` để `Ctrl+Z` hoàn tác một lần, còn kiểm tra danh mục **chỉ đọc**.

### 16.1. Tab “Trang bìa” — tạo trang bìa APA 7 (sinh viên) từ biểu mẫu

- **Trường nhập:** **Tiêu đề bài/đề tài** (bắt buộc), **Tác giả** (bắt buộc), **Đơn vị / Khoa / Trường**, **Mã và tên môn học**, **Giảng viên**, **Ngày nộp**. Ô ngày được điền sẵn ngày hôm nay theo ngôn ngữ giao diện (`Ngày 29 tháng 12 năm 2026` / `December 29, 2026`); có thể sửa tự do. Các trường không bắt buộc để trống sẽ **không chèn dòng** (không để lại dòng trống thừa). Thiếu tiêu đề hoặc tác giả sẽ báo lỗi riêng và đưa con trỏ về ô đó.
- **Nội dung chèn vào đầu tài liệu** (trước toàn bộ nội dung hiện có):
  1. **3 dòng trống** (tiêu đề bắt đầu khoảng dòng thứ 4, theo mẫu trang bìa APA 7 sinh viên);
  2. **Tiêu đề** (giữ nguyên chữ bạn nhập, **in đậm**, canh giữa);
  3. **1 dòng trống** nếu có ít nhất một trường phụ;
  4. lần lượt **Tác giả**, **Đơn vị/Khoa/Trường**, **Mã và tên môn học**, **Giảng viên**, **Ngày nộp** (bỏ qua trường trống).
- **Định dạng từng dòng trang bìa:** style Normal, Times New Roman 12, màu đen, canh giữa, giãn dòng **đôi**, thụt đầu dòng/trái/phải 0, khoảng cách trước/sau 0, không in hoa tự động/không gạch chân/không nghiêng; chỉ dòng tiêu đề in đậm; `OutlineLevel` = body text. Trang bìa không bị coi là Heading.
- **Ngắt trang:** nếu tài liệu đã có nội dung chữ/số, đoạn nội dung cũ đầu tiên được đặt `PageBreakBefore` để sang trang mới; không xoá/sửa nội dung cũ.
- **Khổ giấy & lề:** đặt cho **mọi section** theo APA 7: A4 (21 × 29,7 cm), hướng dọc, 4 lề 2,54 cm, cách đầu/chân trang 1,27 cm.
- **Số trang:** nếu tài liệu có **đúng 1 section** và header chính (primary) đang trống, Gọt Chữ thêm field `PAGE` vào đầu trang, canh **phải**, Times New Roman 12, đen, và tắt `DifferentFirstPageHeaderFooter` để số trang hiện cả ở trang bìa (trang 1). Nếu header đã có nội dung hoặc tài liệu nhiều section, Gọt Chữ **không** thêm số trang và dòng trạng thái ghi rõ lý do; footer không bị đụng tới.
- Dòng trạng thái báo `Đã tạo trang bìa APA 7 ở đầu tài liệu. Nhấn Ctrl+Z để hoàn tác.` kèm `Đã thêm số trang góc trên phải.` hoặc lưu ý không thêm số trang.
- **Lưu ý:** công cụ chèn trang bìa mới mỗi lần bấm; nếu bấm nhầm hãy `Ctrl+Z` trước khi bấm lại. Công cụ không tự sửa các đoạn thân bài (hãy dùng chuẩn **APA 7** / **Gọt nhanh** cho phần thân), không tạo trang bìa chuyên nghiệp (professional paper) và không xoá trang bìa cũ.

### 16.2. Tab “Gán Heading 1–5” — gợi ý dòng tiêu đề & áp định dạng APA

- **Cách gợi ý (`suggestApaHeadings`):** quét các đoạn cấp thân bài (bỏ đoạn trong bảng, đoạn tô vàng/bookmark), bỏ dòng rỗng, câu kết thúc bằng `.`/`!`/`?`, dòng bắt đầu bằng gạch đầu dòng (`-`, `–`, `—`, `•`, `▪`, `+`, `*`, `·`), dòng quá dài (>120 ký tự hoặc >18 từ). Một dòng được gợi ý khi có ít nhất một tín hiệu:
  - **Định dạng:** in đậm, in nghiêng hoặc canh giữa (đọc từ Word);
  - **Viết hoa toàn bộ** (≥3 chữ cái, không có chữ thường);
  - **Đánh số:** `1.`, `1.1`, `1.1.1`, `1.1.1.1`, `1.1.1.1.1` ở đầu dòng (tối đa 5 cấp);
  - **Từ khóa:** `Chương`/`Phần`/`Chapter`/`Part`/`Section` → cấp 1; `Mục`/`Tiểu mục`/`Subsection` → cấp 2; các mục chính `Giới thiệu`, `Phương pháp`/`Phương pháp nghiên cứu`, `Kết quả`, `Bàn luận`/`Thảo luận`, `Kết luận`, `Tổng quan`, `Cơ sở lý thuyết`, `Literature review`, `Tài liệu tham khảo`/`References`, `Lời cảm ơn`/`Acknowledgments`, `Tóm tắt`/`Abstract`, `Phụ lục`/`Appendix` (và tiếng Anh tương ứng) → cấp 1. Chữ có dấu được giữ khi so từ khóa để `phần` không nhầm với `phân tích`, `mục` không nhầm với `mức`.
- **Cấp gợi ý:** số cấp đánh số (ưu tiên) → cấp từ khóa → canh giữa = 1 → in nghiêng = 3 → in đậm = 2 → viết hoa = 1 → còn lại 1. Tối đa 80 dòng gợi ý.
- **Giao diện:** danh sách hiển thị `[Cấp N] <dòng>` hoặc `[Bỏ qua] <dòng>`. Chọn một dòng → combo **Cấp cho dòng đang chọn** hiện cấp hiện tại; đổi combo (**Bỏ qua (không đổi)** hoặc **Cấp 1–5**) cập nhật ngay dòng đó trong danh sách. **Quét lại gợi ý** đọc lại tài liệu và đặt lại toàn bộ gợi ý. **Áp dụng Heading 1–5** chỉ áp cho các dòng có cấp 1–5 (dòng “Bỏ qua” giữ nguyên mọi thứ); nếu tất cả đều bỏ qua sẽ báo “Chưa chọn dòng nào để áp dụng”.
- **Định dạng khi áp dụng** (một `UndoRecord`; duyệt từ đoạn cuối về đầu):
  - Gán **style Word built-in Heading 1–5** (`Styles.Item(-2…-6)`) để có **Outline level 1–5** (hiện trong Navigation Pane/TOC) và `KeepWithNext`.
  - Phủ định dạng trực tiếp APA 7: Times New Roman 12, màu đen, in đậm, giãn dòng **đôi**, khoảng cách trước/sau 0, thụt trái/phải 0, bỏ in hoa/thường nhỏ/gạch chân:

| Cấp | Canh lề | In đậm | In nghiêng | Thụt đầu dòng | Dấu kết thúc |
| --- | --- | --- | --- | --- | --- |
| **1** | Giữa | Có | Không | 0 | Không thêm |
| **2** | Trái | Có | Không | 0 | Không thêm |
| **3** | Trái | Có | Có | 0 | Không thêm |
| **4** | Trái | Có | Không | 1,27 cm | **Thêm `.` nếu thiếu** |
| **5** | Trái | Có | Có | 1,27 cm | **Thêm `.` nếu thiếu** |

  - Cấp 4–5 theo APA là tiêu đề **chạy cùng dòng** (run-in heading) với nội dung theo sau; công cụ chỉ định dạng dòng tiêu đề (thụt 1,27 cm, đậm/(đậm nghiêng), thêm dấu chấm cuối nếu thiếu) và **không** gộp dòng sau vào cùng đoạn — bạn tự nối hoặc gõ tiếp nội dung sau dấu chấm.
  - Dòng không được chọn/bỏ qua không bị đổi style, phông, chữ hay dấu câu.
- **Giới hạn:** gợi ý dựa trên tín hiệu hình thức/từ khóa nên có thể bỏ sót tiêu đề không định dạng hoặc gợi ý nhầm dòng in đậm/canh giữa không phải tiêu đề; dòng đã có dấu chấm cuối (kể cả tiêu đề cấp 4–5 đã có dấu chấm) sẽ không được gợi ý; tiêu đề nhiều dòng hoặc dòng dài >120 ký tự/18 từ bị bỏ qua; không tự đánh số mục, không tạo mục lục, không xoá Heading cũ. Hãy kiểm tra danh sách trước khi **Áp dụng** và dùng `Ctrl+Z` nếu cần.

### 16.3. Tab “Danh mục tham khảo” — kiểm tra ABC & đối chiếu trích dẫn (chỉ báo cáo)

- **Nguyên tắc:** chỉ đọc tài liệu và hiển thị báo cáo trong ô chỉ đọc — **không sửa bất kỳ ký tự, thứ tự, style hay trích dẫn nào**. Nút **Sao chép báo cáo** chép toàn bộ báo cáo vào clipboard để dán sang nơi khác.
- **Tìm mục tham khảo:** dòng đầu tiên khớp (sau khi bỏ dấu/hoa thường, bỏ dấu hai chấm cuối) một trong `Tài liệu tham khảo`, `Danh mục tài liệu tham khảo`, `Danh mục tham khảo`, `Tài liệu trích dẫn`, `References`, `Reference list`, `Bibliography`. Không tìm thấy → báo `Không tìm thấy mục “Tài liệu tham khảo” / “References”…` (vẫn quét trích dẫn trong toàn bộ tài liệu để báo thiếu).
- **Tách mục tham khảo:** mỗi đoạn không rỗng sau tiêu đề là **một mục** cho đến khi gặp `Phụ lục`/`Appendix`/`Appendices` (dừng) hoặc hết tài liệu; bỏ qua đoạn trống. Mỗi mục lấy:
  - **Tác giả đầu tiên:** phần trước dấu `(`/`[` của năm (hoặc trước năm nếu không có ngoặc), cắt trước dấu phẩy đầu tiên (`Smith, J., & Jones, K.` → `Smith`; `Nguyễn Văn A. (2020)` → `Nguyễn Văn A`; `Bộ Giáo dục và Đào tạo. (2020)` → cả tên tổ chức), bỏ `& …` nếu có.
  - **Năm:** 4 chữ số đầu tiên trong `(YYYY)`/`[YYYY]` (nhận cả `2020a`), nếu không có thì tìm 4 chữ số đứng riêng; mục không có năm được cảnh báo `không nhận diện được năm`.
  - **Khóa so khớp/sắp xếp:** chữ thường, bỏ dấu tiếng Việt (fold), bỏ dấu câu/`&`/`/`, gộp khoảng trắng (`apaSortKey`).
- **A. Thứ tự ABC:** sắp xếp theo khóa tác giả đầu tiên tăng dần; cùng tác giả thì theo năm tăng dần; cùng năm thì theo toàn văn. Đã đúng → `✓ Đã đúng thứ tự ABC.`; sai → `✗ Chưa đúng thứ tự ABC — thứ tự đề xuất…` kèm danh sách đánh số toàn bộ mục theo thứ tự đúng (tối đa 80 mục, phần dư ghi rõ). Không có mục nào → `Không có mục nào để sắp xếp.`
- **B. Trích dẫn trong bài ↔ danh mục:** chỉ quét các đoạn **trước** mục tham khảo (sau Phụ lục không quét). Nhận diện:
  - **Trong ngoặc:** `(Tác giả, năm)`, `(Tác giả, năm, p. 12)`, nhiều trích dẫn cách `;`, tiền tố `e.g.,`/`vd.,`/`see`/`xem`, `et al.`; tác giả lấy phần trước dấu phẩy ngay trước năm, tách tác giả đầu tiên trước `&`/`and`/`và`/`et al.`/`và cộng sự`.
  - **Kể chuyện:** `Smith (2020)`, `Smith et al. (2021)`, `Theo Nguyễn Văn A (2020)`, `Smith & Jones (2019)`, `Smith và Jones (2019)`, `Jones & Lee (2018)` — lùi về đầu cụm trước `(năm)`, bỏ từ dẫn dắt (`Theo`, `According to`, …) và từ nối cuối; yêu cầu cụm có chữ hoa và ≤7 từ để tránh nhầm danh từ chung.
  - Gom trùng theo (khóa tác giả, năm). Với mỗi trích dẫn: không có tác giả trong danh mục → **Thiếu trong danh mục** (kèm đoạn); có tác giả nhưng không có năm tương ứng → **Không khớp năm** (kèm các năm danh mục đang có); mục trong danh mục không có trích dẫn nào → **Có trong danh mục nhưng không thấy trích dẫn trong bài**. Không có thiếu/sai năm/không trích dẫn → `✓ Không phát hiện…`.
- **C. Ghi chú & giới hạn:** báo cáo luôn kèm ghi chú heuristic (tên tổ chức, tên tiếng Việt có/không dấu, `et al.`, `&`/`và`/`and`, cách ghi khác có thể bị bỏ sót), ghi chú **chỉ báo cáo, KHÔNG tự sửa** và cách tách danh mục.
- **Giới hạn:** chỉ hiểu cấu trúc “mỗi mục một đoạn” sau tiêu đề mục đến Phụ lục; không xử lý danh mục trải nhiều đoạn/mục, bảng, text box, footnote; không kiểm tra định dạng treo (hanging indent), in nghiêng tên sách/tạp chí, DOI/URL hay thứ tự nhiều tác giả trong cùng mục; trích dẫn không theo mẫu `(Tác giả, năm)` / `Tác giả (năm)` (vd. “theo nghiên cứu năm 2020 của Smith”, “[1]”, chú thích số) có thể không được nhận diện; tên tác giả tổ chức viết tắt (`WHO` ↔ `World Health Organization`) không được tự nối; năm trong ngoặc không có dấu phẩy trước (`(Smith 2020)`) không được tính là trích dẫn; một cụm có thể bị nhận nhầm nếu viết hoa đầu câu trước `(năm)` — hãy kiểm tra thủ công các cảnh báo. Công cụ **không sửa** thứ tự hay nội dung: hãy dùng báo cáo làm danh sách kiểm tra rồi tự sửa trong Word.

## 17. Ghi nhớ chuẩn theo tài liệu, chèn thêm số trang & thay đổi 3.0.0

### 17.1. Ghi nhớ chuẩn theo từng tài liệu (`GotchuStandard`)

- Từ **3.0.0**, sau mỗi lần Gọt thành công (Gọt nhanh, nút theo chuẩn, Áp dụng trong Tùy chọn hoặc Gọt hàng loạt), chuẩn đã áp dụng được ghi vào **document variable** tên `GotchuStandard` của tài liệu: `general`, `admin`, `apa` hoặc `custom`.
- **Gọt nhanh** trên tài liệu đã có biến này dùng ngay chuẩn đã ghi nhớ thay vì chạy lại bộ nhận diện — tránh nhận diện lệch khi nội dung thay đổi giữa các lần Gọt. Biến đi theo tệp `.docx`; không ảnh hưởng nội dung hiển thị, không in ra, không tính vào số đoạn.
- **Tùy chọn & Xem trước** hiển thị chuẩn đã nhớ khi thiết lập hiện tại là Tự động nhận diện. Muốn nhận diện lại: chọn **Tự động nhận diện (khuyên dùng)** rồi **Áp dụng**; kết quả mới được ghi đè vào biến.
- Gỡ cài đặt add-in không xóa document variable khỏi các tệp đã lưu.

### 17.2. Tùy chọn “Chèn thêm số trang (giữ nội dung cũ)”

- Mặc định (tắt) giữ hành vi cũ: nếu vùng đầu/chân trang sẽ chèn số trang đã có nội dung (hoặc với NĐ 30/APA 7 là bất kỳ đầu hoặc chân trang nào có nội dung) thì **không** chèn số trang và ghi chú lý do.
- Khi bật tùy chọn này (lưu trong profile/preset, khóa `addPageNumberWhenHeaderNotEmpty=1`):
  - Vùng đích trống nhưng vùng kia có nội dung → chèn số trang vào vùng đích, giữ nguyên vùng kia.
  - Vùng đích đã có nội dung → **chỉ chèn thêm** dấu tab + trường `PAGE` vào cuối nội dung hiện có (trước dấu đoạn cuối), **không xóa/sửa nội dung cũ**, không đổi canh lề/thụt dòng/giãn dòng của đoạn hiện có; chỉ đặt phông/cỡ/màu/in đậm/in nghiêng cho trường số trang theo chuẩn.
  - Tài liệu nhiều section vẫn không tự thêm số trang (giữ nguyên header/footer hiện có).
- Tùy chọn này áp dụng cho cả Gọt nhanh, nút chuẩn, Tùy chọn & Xem trước, preset và Gọt hàng loạt (theo thiết lập hiện tại).

### 17.3. Kiểm tra cập nhật, báo lỗi, tài liệu offline & cài đặt im lặng

- **Kiểm tra cập nhật:** tự động khi mở Word (tối đa 1 lần/24 giờ, chỉ gọi `api.github.com/repos/BeSuaIT/gotchu/releases/latest`, không gửi tài liệu/dữ liệu cá nhân; thất bại im lặng) và thủ công bằng nút mở trang Releases. Bật/tắt tự động lưu ở registry `AutoUpdateCheck`.
- **Báo lỗi / đề xuất:** hộp thoại nhập email (không bắt buộc), tên issue, chi tiết, ảnh đính kèm; mở trang GitHub `issues/new` với nội dung điền sẵn (kèm phiên bản Gọt Chữ, phiên bản Word, ngôn ngữ giao diện). Ảnh được sao chép vào clipboard để dán `Ctrl+V` vào issue. **Không có dữ liệu nào được gửi đi trước khi người dùng bấm “Submit new issue” trên GitHub.**
- **Tài liệu offline:** **Quy tắc & giới hạn** và **Hướng dẫn sử dụng** là hai tệp PDF nhúng trong DLL (RCDATA), ghi ra `%LOCALAPPDATA%\Gotchu\docs` và mở bằng trình xem PDF mặc định; không cần mạng, không phải văn bản Word có thể sửa trực tiếp.
- **Cài đặt im lặng:** `Gotchu-Setup.exe /silent /lang=vi|en` và `/uninstall /silent`; vẫn chỉ ghi HKCU, không cần Administrator. Mã thoát: 0 thành công, 1 lỗi, 2 Word đang mở, 3 tham số không hợp lệ.

## 18. Tiện ích 3.1.0 — Đọc số tiền & Trình bày

> **Ghi công:** nhóm **Tiện ích** và cách dùng biểu tượng gốc của Word trên ribbon lấy cảm hứng từ add-in **“Chuẩn hóa thể thức”** của **Nguyễn Ngọc Tiến** (@tiennn.ict) — <https://ngoctien.id.vn/> / <https://ngoctien.ng/chuan-hoa-the-thuc> (Apache-2.0). Gọt Chữ triển khai độc lập bằng C++/Win32, không sao chép mã VBA hay tài nguyên của add-in gốc. Dòng ghi công nằm ở chân bộ cài, `NOTICE.md` và tài liệu (không đặt trên ribbon/hộp thoại).

### 18.1. Đọc số tiền (`money_text.cpp`, `tools_ui.cpp`, `IDD_MONEY`)

- **Nhập liệu:** tự điền chuỗi đang bôi đen (tối đa 78 ký tự; bôi đen dài hơn được bỏ qua) hoặc người dùng gõ/dán. Chuỗi được chuẩn hóa: bỏ khoảng trắng đầu/cuối, bỏ ký hiệu tiền tệ `đ`, `₫`, `VNĐ`, `VND`, `$` (không phân biệt hoa/thường, kể cả dạng `VNĐ`/`VND` đứng sau số), nhận dấu `-`/`−` ở đầu là số âm (đọc bắt đầu bằng “âm”).
- **Phân tách:** hỗ trợ dấu phân cách nghìn `.` hoặc `,` (nhóm 3 chữ số) và dấu thập phân còn lại (`.` hoặc `,`); tối đa **2 chữ số thập phân**. Phần nguyên tối đa **18 chữ số**; vượt quá hoặc sai định dạng → không hợp lệ.
- **Cách đọc phần nguyên:** đọc theo lớp nghìn (tỷ/triệu/nghìn), trong mỗi lớp 3 chữ số theo quy tắc tiếng Việt chuẩn (mười/mươi, mốt, lăm, linh, tư/bốn…). Tùy chọn:
  - **Đọc 4 là “tư”** (`fourAsTu`): hàng đơn vị 4 sau hàng chục ≥ 2 đọc “tư” (24 → *hai mươi tư*) thay vì “bốn”.
  - **“lẻ” thay “linh”** (`leAsLe`): hàng đơn vị khác 0 sau hàng trăm bỏ trống đọc “lẻ” (105 → *một trăm lẻ năm*) thay vì “linh”.
  - **“ngàn” thay “nghìn”** (`nganAsNgan`): lớp nghìn đọc “ngàn” (2000 → *hai ngàn*) thay vì “nghìn”.
- **Phần thập phân:** đọc theo từng chữ số (không đọc theo lớp), bỏ các số `0` thừa ở cuối; phần lẻ ghép sau “phẩy” (vd `1,5` → *một phẩy năm*; `1,50` → *một phẩy năm*).
- **Đơn vị:** số tiền đọc kèm “đồng” ở cuối; luôn viết hoa chữ đầu khi hiển thị/chèn.
- **Xem trước & nút chèn:** ô xem trước cập nhật ngay khi chuỗi hoặc tùy chọn thay đổi; chuỗi rỗng hiện gợi ý, chuỗi sai hiện “(Chưa phải số tiền hợp lệ)” (“(Not a valid amount yet)”) và nút chèn bị tắt.
- **Chèn:** giữ nguyên phần đang chọn, chèn thêm ` (<Cách đọc>)` ngay sau đó (một `UndoRecord`); nếu không có vùng chọn hợp lệ sẽ báo lỗi. Bấm **Hủy**/Esc không đổi tài liệu.

### 18.2. Nhóm Trình bày (`word_tools.cpp`, `tools_ui.cpp`)

- Chỉ tác động **bài chính** (MainTextStory); mỗi thao tác nằm trong một `UndoRecord` (khi Word hỗ trợ) và tắt cập nhật màn hình khi chạy; kết quả báo bằng hộp thoại (tiêu đề “Gọt Chữ — Tiện ích” / “Gọt Chữ — Tools”).
- **Căn giữa bảng:** đếm mọi bảng trong tài liệu; hỏi xác nhận; đặt `Rows.Alignment = wdAlignRowCenter` (1) và `AutoFitBehavior(wdAutoFitWindow)` cho từng bảng. Không có bảng → thông báo.
- **Căn giữa ảnh:** đếm mọi ảnh **nội tuyến** (`InlineShapes`); hỏi xác nhận; căn giữa đoạn chứa ảnh (`ParagraphFormat.Alignment = wdAlignParagraphCenter`) và nếu ảnh rộng hơn chiều ngang vùng nội dung (PageWidth − LeftMargin − RightMargin) thì thu về đúng chiều ngang đó (giữ tỉ lệ; tạm tắt LockAspectRatio nếu cần rồi bật lại). Ảnh nổi/Hình khối không xử lý.
- **Lặp dòng tiêu đề bảng:** đặt `Rows(1).HeadingFormat = True` cho mọi bảng (tối thiểu 1 dòng; bảng 1 dòng vẫn đặt).
- **Căn giữa ô / Căn trên ô:** xác định (các) bảng giao với vùng chọn hoặc chứa con trỏ; căn giữa ô đặt `Cell.VerticalAlignment = wdCellAlignVerticalCenter` (1) và canh giữa ngang đoạn trong ô; căn trên ô đặt `VerticalAlignment = wdCellAlignVerticalTop` (0). Con trỏ ngoài bảng → hướng dẫn đặt con trỏ/bôi đen trong bảng.
- **Giữ cùng đoạn sau:** đặt `ParagraphFormat.KeepWithNext = True` cho các đoạn được chọn hoặc đoạn chứa con trỏ.
- **Tô vàng chỗ trống (...):** tìm trong bài chính mọi đoạn chứa `...` (ba dấu chấm) hoặc `…` (U+2026); hỏi xác nhận số chỗ; tô vàng (`HighlightColorIndex = wdYellow`, 7) đúng các dấu ba chấm đó, không đổi nội dung văn bản và không tô dấu chấm đơn lẻ cuối câu. Không tìm thấy → thông báo.
- Ghi công tác giả ý tưởng chỉ đặt trong tài liệu và chân bộ cài (không đặt trong menu/hộp thoại).

### 18.3. Giới hạn

- **Đọc số tiền:** không đọc số viết bằng chữ/La Mã, không xử lý đơn vị tiền tệ khác (USD, EUR… vẫn đọc “đồng”), không đọc phần thập phân theo lớp, không tự sửa số gốc; chuỗi bôi đen dài hơn 78 ký tự không được tự điền.
- **Trình bày:** *Căn giữa bảng* và *Lặp dòng tiêu đề bảng* áp cho mọi bảng trong tài liệu (không chọn từng bảng); *Căn giữa ảnh* không xử lý ảnh nổi, hình vẽ, nhóm hình; *Căn giữa ô*/*Căn trên ô* chỉ áp cho bảng chứa con trỏ/vùng chọn; *Tô vàng chỗ trống* nhận dạng dấu ba chấm (không nhận dạng `..` hai chấm hay dấu chấm đơn), chỉ trong bài chính, không xử lý footnote/endnote/hộp chữ/header-footer.

## 19. Thông tin, tài liệu song ngữ & cập nhật (3.2.0)

### 19.1. Menu Thông tin & Thông tin Add-in

- Nhóm **Thông tin** trên tab **Gọt Chữ** gồm một menu động **Thông tin** (callback `GetInfoMenu`): **Quy tắc & giới hạn**, **Hướng dẫn sử dụng**, chọn ngôn ngữ **Tiếng Việt / English** (dấu ✓ ở mục đang dùng), **Kiểm tra cập nhật…**, **Báo lỗi / đề xuất…**, **Thông tin Add-in**.
- **Thông tin Add-in** hiển thị: bản quyền, phiên bản add-in, phiên bản Word (Version + Build), bitness của add-in (32/64-bit), phiên bản Windows, ngôn ngữ giao diện, đường dẫn DLL, giấy phép CC BY-NC 4.0 và liên kết dự án; có nút **Sao chép thông tin** (clipboard) và **Trang dự án**. Không hiển thị credit tác giả ý tưởng trong hộp thoại (credit chỉ ở chân bộ cài và tài liệu).
- **Đổi ngôn ngữ:** chọn Tiếng Việt/English trong menu Thông tin (từ 3.3.0 không còn mục ngôn ngữ trong Tùy chọn) → ghi ngay `HKCU\Software\BeSuaIT\Gotchu\Language` (`vi`/`en`) và hiện thông báo nhắc lưu tài liệu, đóng hẳn Word rồi mở lại. Ngôn ngữ có hiệu lực từ lần khởi động Word kế tiếp (ribbon, hộp thoại, thông báo, tài liệu PDF).

### 19.2. Tài liệu offline song ngữ

- DLL nhúng 4 PDF: `quy-tac.pdf`, `quy-tac-en.pdf`, `huong-dan-su-dung.pdf`, `huong-dan-su-dung-en.pdf` (RCDATA 120–123). Khi mở, tài liệu được chọn **theo ngôn ngữ giao diện** (`vi` → bản Việt, `en` → bản Anh; hình ảnh trong bản Anh dùng giao diện tiếng Anh) và ghi ra `%LOCALAPPDATA%\Gotchu\docs`.
- `scripts/build_pdf_docs.py` dựng cả 4 PDF từ `docs/QUY-TAC.md`, `docs/QUY-TAC.en.md`, `docs/HUONG-DAN-SU-DUNG.md`, `docs/HUONG-DAN-SU-DUNG.en.md` (ảnh nhúng cục bộ dạng `file://`, chú thích `<figcaption>`).

### 19.3. Cập nhật ở bộ cài

- Khi mở, bộ cài đọc bản phát hành mới nhất (`/releases/latest`, có thể ghi đè URL bằng biến môi trường `GOTCHU_UPDATE_FEED`) và so sánh **cả** phiên bản bộ cài đang chạy lẫn phiên bản Add-in đang cài (registry `InstalledVersion` / phiên bản tệp DLL).
- Nếu phiên bản bộ cài trên GitHub mới hơn: khóa **Cài đặt**, **Gỡ cài đặt**, **Mở Word**; hiện khối **Có phiên bản bộ cài mới kèm changelog** (các gạch đầu dòng ngắn từ trường `body` của release) và nút **Cập nhật bộ cài**. Bấm nút này sẽ tải bộ cài mới về cùng thư mục với bản cũ (xác minh SHA-256 nếu có), chạy tiến trình helper chờ bản cũ thoát, **xóa bộ cài cũ** rồi mở bộ cài mới.
- Khi bộ cài đang chạy đã là bản mới nhất, bộ cài mới kiểm tra tiếp Add-in đang cài: nếu cũ hơn phiên bản đi kèm, hiện khối **Có bản cập nhật Gọt Chữ x.y.z cho Word** kèm changelog và đổi nút chính thành **Cập nhật Add-in** (cài bản DLL đi kèm). Bộ cài không tự cài Add-in khi chưa có người dùng bấm.

### 19.4. Cập nhật trong Word (add-in)

- **Tự động** (`AutoUpdateCheck=1`, tối đa 1 lần/24 giờ, lưu `LastUpdateCheck`): khi `OnStartupComplete`, add-in gọi `releases/latest`; nếu có bản mới hơn thì **tự tải bộ cài mới** (xác minh SHA-256 từ asset `.sha256`), mở bộ cài bằng `LoadLibraryEx(LOAD_LIBRARY_AS_DATAFILE)` để **rút DLL x64/x86 nhúng sẵn** (RCDATA 202/201), ghi đè `Gotchu.AddIn.x64.dll`/`x86.dll` trong `%LOCALAPPDATA%\Gotchu` (đổi tên bản cũ thành `.old.<pid>`, ghi tệp mới, dọn `.old*` ở lần khởi động sau), cập nhật `InstalledVersion`, lưu `PendingUpdateNotice`/`PendingUpdateNotes` rồi hiện thông báo kèm changelog: lưu tất cả tài liệu, đóng hẳn Word và mở lại. Lần mở kế tiếp, add-in hiện thông báo **cập nhật thành công** (khi phiên bản đang chạy khớp `PendingUpdateNotice`) và xóa cờ chờ. Lỗi tải/cài ở chế độ tự động thất bại im lặng.
- **Thủ công** (`Thông tin → Kiểm tra cập nhật…`): hộp thoại `IDD_UPDATE` kiểm tra trong luồng nền, hiện “Đang kiểm tra…”, sau đó báo “Đã có phiên bản mới x.y.z (bạn đang dùng a.b.c)” hoặc “Bạn đang dùng bản mới nhất” kèm ô **Có gì mới**; nút **Cập nhật ngay** (chỉ bật khi có bản mới) tải và cài giống chế độ tự động rồi hiện thông báo nhắc đóng/mở lại Word; có liên kết mở trang Releases và ô **Tự động kiểm tra và cập nhật khi mở Word**.
- Changelog hiển thị ở mọi nơi (bộ cài, add-in) được tóm tắt từ `body` của GitHub Release: `util::summarizeReleaseNotes` chỉ giữ các dòng gạch đầu dòng (bỏ heading, bảng, mã, ảnh; bỏ định dạng `**`, `` ` ``, link), tối đa 8 dòng, mỗi dòng tối đa 150 ký tự, tổng tối đa ~900 ký tự, mỗi dòng in hoa thị `•`.
- Ghi chú kiểm thử: có thể đặt khoá registry `HKCU\Software\BeSuaIT\Gotchu\UpdateFeed` (add-in) hoặc biến môi trường `GOTCHU_UPDATE_FEED` (bộ cài) trỏ tới URL JSON cùng định dạng GitHub Releases để thử luồng cập nhật mà không cần phát hành thật.

## 20. Công cụ thủ công 3.3.0 — kiểm tra, bố cục, trang giấy, chữ & dấu

Các công cụ dưới đây **chỉ chạy khi người dùng bấm nút** (không thuộc luồng Gọt tự động), đều gói trong một bước hoàn tác khi Word hỗ trợ và không đổi bất kỳ quy tắc tự động V01–V10/NĐ 30/APA nào ở trên.

### 20.1. Ribbon chia nhóm & chế độ đầy đủ

- Tab **Gọt Chữ** gồm 4 nhóm cơ bản: **Gọt văn bản**, **Kiểm tra**, **Bố cục và trang**, **Tiện ích** (cùng menu **Thông tin**). Các nhóm nâng cao **Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị** và nút **Chèn mã QR** chỉ hiện khi bật **Hiện đủ công cụ** (checkbox nhóm **Kiểm tra**, callback `GetVisible`, lưu registry `FullTools`).
- Bỏ mục chọn ngôn ngữ khỏi hộp thoại **Tùy chọn** (đổi tại **Thông tin → Tiếng Việt / English**). Nhãn menu **Quy tắc & giới hạn** hiển thị đúng ký tự `&` (không bị hiểu là phím tắt).

### 20.2. Kiểm tra thể thức & xóa chú thích

- **Kiểm tra thể thức** chỉ **báo lỗi bằng chú thích** (tiền tố `Gọt Chữ:`), **không tự sửa**: khổ giấy A4 và lề chuẩn NĐ 30 (trên/dưới 1,9–2,6 cm; trái 2,9–3,6 cm; phải 1,4–2,1 cm); có Quốc hiệu “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” và Tiêu ngữ “Độc lập - Tự do - Hạnh phúc”; đoạn thân bài (không trong bảng, không style Heading 1–9, không canh giữa/phải, dài ≥ 28 ký tự) dùng Times New Roman, cỡ 12,5–14,5 pt, giãn dòng 1,5 (hoặc tương đương) và thụt đầu dòng 1 cm (±0,12 cm). Mỗi đoạn có thể nhận một chú thích gộp nhiều lỗi (tối đa 70 chú thích/lần); chạy lại sẽ xóa chú thích cũ của Gọt Chữ trước.
- **Xóa chú thích kiểm tra** chỉ xóa chú thích bắt đầu bằng `Gọt Chữ:`; chú thích của người khác giữ nguyên.
- **Giới hạn:** không kiểm tra chính tả, không kiểm tra đủ mọi thành phần thể thức (số/ký hiệu, trích yếu, nơi nhận, dấu, chữ ký), không có bộ quy định Viettel/Đảng; đây là công cụ rà soát nhanh theo NĐ 30.

### 20.3. Bố cục, trang giấy, số trang, đường kẻ

- **Định dạng trang giấy:** đặt A4 và lề 2/2/3/1,6 cm (đầu/chân trang 1 cm) cho mọi section, giữ chiều ngang/dọc hiện có của từng section.
- **Chuẩn hóa bố cục → Quốc hiệu – Tiêu ngữ – Cơ quan ban hành:** nhận diện theo từ khóa không dấu (Quốc hiệu, “Độc lập/Tự do/Hạnh phúc”, `Số:`, dòng ngày/tháng/năm; cơ quan là tối đa 2 đoạn trước `Số:`), sau đó chuyển khối thành bảng 2 cột không viền (trái: cơ quan + Số; phải: Quốc hiệu, Tiêu ngữ, ngày tháng; Times New Roman 13, canh giữa; chữ cơ quan/Quốc hiệu/Tiêu ngữ in đậm). Chỉ làm khi đủ 4 dòng bắt buộc; khối quá 12 đoạn hoặc > 6000 ký tự sẽ báo không nhận diện. Không chuyển **Kính gửi** (giữ nguyên như văn bản).
- **Chuẩn hóa bố cục → Nơi nhận – Người ký:** nhận diện `Nơi nhận:` cùng các dòng gạch đầu dòng (`-`, `+`, `•`, `*`, en/em dash) và khối chữ ký liền kề trước hoặc sau (có `TM.`/`KT.`/`T/M`/“thay mặt” hoặc dòng chữ hoa; tối đa 8 dòng, không chứa dòng thân bài dài); chuyển thành bảng 2 cột (trái: Nơi nhận; phải: chữ ký canh giữa). Nếu không đủ dấu hiệu chữ ký thì báo không nhận diện, không sửa.
- **Sửa xuống dòng và khoảng trắng:** chỉ bài chính (bỏ qua đoạn trong bảng); tách ký tự xuống dòng thủ công `U+000B` thành đoạn, cắt khoảng trắng/tab/NBSP đầu-cuối đoạn, đặt “Page break before” cho đoạn bắt đầu bằng “Phụ lục” (trừ đoạn đầu tài liệu); hỏi xác nhận trước khi áp.
- **Chèn đường kẻ:** dùng **viền dưới đoạn** (không phải Shape nổi) cho đoạn Tiêu ngữ, đoạn trước `Số:` (cơ quan), đoạn trích yếu (“Về việc…”, “v/v” hoặc đoạn sau dòng loại văn bản chữ hoa) và đoạn “Phụ lục” đầu tiên; idempotent (bấm lại không nhân đôi).
- **Chèn số trang:** xóa trường PAGE cũ trong header/footer 3 loại của mọi section rồi chèn trường PAGE vào **chân trang chính** (canh giữa, Times New Roman 13). Section 1 và section bắt đầu bằng chữ “Phụ lục”/“Phu luc” bật “Different first page” (ẩn trang đầu); section phụ lục đặt lại đánh số từ 1. Không xóa nội dung chân trang khác đang có.
- **Chèn trang ngang/dọc:** đọc hướng + 4 lề hiện tại, chèn 2 ngắt section Next Page, đổi hướng section giữa, trả lại 4 lề gốc cho cả section giữa và sau (Word tự hoán đổi lề khi đổi hướng), đưa con trỏ về đầu section giữa. Nếu con trỏ đã ở hướng cần chèn thì không làm gì và báo.
- **Xóa trang thừa:** chỉ áp dụng khi đoạn cuối rỗng, ngoài bảng, đoạn trước nó thuộc bảng, đoạn cuối ở trang cuối và phần trước ở trang sớm hơn; thử đặt cỡ chữ 1 pt, giãn dòng Exactly 1 pt, khoảng cách trước/sau 0; nếu số trang giảm đúng 1 thì giữ, nếu không thì khôi phục giá trị cũ và báo không xử lý được.

### 20.4. Chữ & dấu, giãn chữ, hiển thị, QR

- **Cỡ chữ 13/14/15:** đặt cỡ chữ cho mọi đoạn có nội dung trừ đoạn style Heading 1–9 (kể cả bảng), cập nhật style Normal; không đổi phông.
- **Bỏ dấu:** dùng `normalizeTonePlacement` của lõi (chỉ đổi vần oa/oe/uy có dấu thanh, giữ nguyên `người`/`quý`… theo quy tắc q-); luôn bỏ qua đoạn chứa Quốc hiệu “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM”. Áp cho bài chính (không bảng), thay theo diff từng ký tự để giữ định dạng các phần khác.
- **i/y:** đổi theo danh sách từ cố định 20 cặp (hi/hy, hí/hý, hỉ/hỷ, kí/ký, kì/kỳ, kỉ/kỷ, kĩ/kỹ, kị/kỵ, lí/lý, lì/lỳ, lỉ/lỷ, lĩ/lỹ, lị/lỵ, li/ly, mĩ/mỹ, tỉ/tỷ, tí/tý, tì/tỳ, tị/tỵ, sĩ/sỹ), không phân biệt hoa/thường, giữ kiểu viết hoa; không đổi các từ ngoài danh sách (ví dụ “quý”, “thủy” thuộc dấu thanh, không thuộc i/y).
- **Dấu phẩy thập phân:** số dạng `1,234` / `1,234,567.89` / `0.5` (1–2 chữ số thập phân) đổi sang `1.234` / `1.234.567,89` / `0,5`; không đổi số có từ 2 dấu chấm trở lên (ngày, phiên bản), không đổi `1.234` (đã là nhóm nghìn kiểu Việt Nam), `1,234` không đủ nhóm 3 chữ số cũng giữ nguyên.
- **Chuyển Unicode:** chỉ xử lý đoạn có tên font chứa `VnTime`, `VnArial`, `VnHelv`, `VnCentury`, `VnTahoma`, `VnVerdana`, `VnCourier`, bắt đầu bằng `.Vn` hoặc `VNI`; bảng TCVN3/VNI-Windows lấy từ VietUnicode/vietnameseConverter (xem `legacy_tables.inc`); font TCVN3 có hậu tố `H` → chữ hoa; sau khi chuyển đặt phông Times New Roman. Không xử lý VPS/VIQR/VISCII; không tự nhận diện nếu font không ghi tên bảng mã cũ.
- **Giãn chữ:** co/giãn theo vùng chọn bắt buộc (báo cần bôi đen nếu chỉ đặt con trỏ), bước mỗi lần bấm lấy từ thiết lập `CharSpacingStepCondense` / `CharSpacingStepExpand` (mặc định 0,1 pt; cho phép 0,05–2,0 pt, xem 20.5), kẹp trong [–1,5; 3] pt; giá trị hỗn hợp `wdUndefined` được coi là 0 pt; kết quả làm tròn 2 chữ số thập phân.
- **Co vừa đoạn:** xét từng đoạn trong vùng chọn có nội dung; nếu dòng cuối chỉ 1–2 từ (dò 80 ký tự cuối theo tọa độ dọc) thì giảm khoảng cách ký tự từng 0,1 pt đến –1,5 pt cho đến khi số dòng giảm; không giảm được thì trả lại giá trị gốc. Đoạn có nhiều mức giãn chữ khác nhau bị bỏ qua.
- **Xóa ký tự thừa (Excel):** chỉ bảng chứa con trỏ/vùng chọn; thay NBSP/tab/xuống dòng mềm bằng dấu cách, bỏ U+200B/U+200C/U+200D/U+FEFF/U+2060/U+00AD, gộp dấu cách liên tiếp và cắt đầu/cuối nội dung ô.
- **Hiển thị:** bật/tắt `ShowTextBoundaries`, `ShowCropMarks`, `ShowAll` của cửa sổ đang hoạt động (cùng thiết lập Word Options), không sửa tài liệu.
- **Chèn mã QR:** dùng `qrcodegen` (Nayuki, MIT) tạo mã QR mức sửa lỗi M từ nội dung UTF-8 (≤ 800 byte), xuất PNG có viền trắng 4 module rồi chèn ảnh nội tuyến 3,5 × 3,5 cm tại con trỏ (thu vùng chọn về cuối trước khi chèn); file PNG tạm bị xóa sau khi chèn. Không hỗ trợ logo/ảnh chèn giữa mã.

### 20.5. Tùy chọn giãn chữ & hộp thoại QR (3.4.0)

- **Tùy chọn giãn chữ…** (nhóm **Giãn chữ**, chế độ đầy đủ): `showSpacingOptionsDialog` (`IDD_SPACING_OPTS` dựng động theo phong cách Fluent như Đọc số tiền) cho nhập riêng **bước co** và **bước giãn**. Giá trị hợp lệ 0,05–2,0 pt (nhập dấu phẩy hoặc chấm thập phân đều được), làm tròn 2 chữ số; sai/ngoài khoảng bị chặn bằng thông báo và giữ hộp thoại. Lưu chuỗi gọn (bỏ số 0 thừa, ví dụ `0.2`, `0.3`) vào `HKCU\Software\BeSuaIT\Gotchu\CharSpacingStepCondense` và `CharSpacingStepExpand`; thiếu khóa hoặc giá trị hỏng → quay về 0,1 pt (`getCharSpacingStep`). Khi bấm ◀/▶, `adjustSelectionSpacing` cộng/trừ đúng bước này rồi kẹp [–1,5; 3] và làm tròn 2 chữ số; **Co vừa đoạn** vẫn dò từng 0,1 pt độc lập với thiết lập.
- **Hộp thoại Chèn mã QR** được làm lại bằng dialog động Fluent (`IDD_QR` rỗng, `ToolsGfx`, header xanh đậm + logo + tiêu đề/phụ đề, footer kem, nút `IDC_QR_BTN_INSERT` 7110 / `IDC_QR_BTN_CANCEL` 7111, ô nhập `IDC_QR_TEXT` 7104), đồng bộ với Đọc số tiền/Thông tin Add-in/Kiểm tra cập nhật; giữ nguyên hành vi điền sẵn vùng chọn (≤ 600 ký tự), giới hạn 800 byte UTF-8 và ảnh QR 3,5 cm.

