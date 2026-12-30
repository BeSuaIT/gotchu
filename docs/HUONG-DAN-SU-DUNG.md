# Hướng dẫn sử dụng Gọt Chữ 3.4.0

Gọt Chữ là **COM Add-in native cho Microsoft Word** (C++ / Win32 COM, không cần .NET hay Visual C++ Runtime), dùng để chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt theo **Quy định chung**, **Nghị định 30/2020/NĐ-CP**, **APA 7** hoặc **thể thức riêng** của cơ quan/trường học. Tài liệu này là bản PDF nhúng sẵn trong add-in (mở từ nút **Hướng dẫn sử dụng** trên tab **Gọt Chữ**), không cần kết nối mạng và không thể sửa trực tiếp như tệp Word.

> Bản GitHub đầy đủ của tài liệu này: `docs/HUONG-DAN-SU-DUNG.md`. Quy tắc chi tiết từng quy tắc V01–V10, Nghị định 30 và APA 7 nằm trong **Quy tắc & giới hạn** (`docs/QUY-TAC.md` và PDF nhúng `quy-tac.pdf`).

## 1. Yêu cầu hệ thống

| Thành phần | Yêu cầu |
| --- | --- |
| Hệ điều hành | Windows 7 SP1 trở lên (32-bit hoặc 64-bit); khuyến nghị Windows 10/11. |
| Microsoft Word | Word desktop 2007, 2010, 2013, 2016, 2019, 2021 hoặc Microsoft 365 — cả 32-bit và 64-bit. Không hỗ trợ Word trên web hay Word cho Mac. |
| Thư viện phụ thuộc | Không cần .NET Framework, không cần Visual C++ Runtime, không cần quyền Administrator. |
| Tệp | Bộ cài `Gotchu-Setup-3.4.0.exe` hoặc gói zip `Gotchu-3.4.0-win.zip`. |

Mọi thao tác ghi của bộ cài và add-in đều nằm trong `HKCU` và `%LOCALAPPDATA%\Gotchu` của người dùng hiện tại.

## 2. Cài đặt và gỡ cài đặt

### 2.1. Cài đặt bằng giao diện

1. Chạy `Gotchu-Setup-3.4.0.exe`. Nếu Windows SmartScreen cảnh báo (bộ cài chưa ký code-signing), chọn **More info → Run anyway** sau khi đã đối chiếu SHA-256 với tệp `.sha256`.
2. Chọn ngôn ngữ giao diện ở góc trên bên phải (**Tiếng Việt** / **English**). Ngôn ngữ này áp dụng cho cả bộ cài và giao diện Gọt Chữ trong Word.
3. Đóng hẳn Microsoft Word nếu đang mở, rồi bấm **Cài đặt**. Bộ cài sao chép cả `Gotchu.AddIn.x64.dll` và `Gotchu.AddIn.x86.dll`, đăng ký COM cho cả hai view registry 32-bit/64-bit.
4. Sau khi cài xong, bấm nút **Mở Word** ngay trên bộ cài để mở Microsoft Word luôn (nút chỉ sáng khi Gọt Chữ đã được cài). Toàn bộ công cụ của Gọt Chữ nằm trên **một tab ribbon duy nhất tên “Gọt Chữ”** (không còn nhóm nút trên tab Home).

![Bộ cài Gọt Chữ: chọn ngôn ngữ ở góc trên bên phải, bấm Cài đặt, sau đó bấm Mở Word](screenshots/setup-vi.png){width=58%}

**Tự cập nhật bộ cài:** khi mở, bộ cài kiểm tra bản mới nhất trên GitHub và so sánh cả phiên bản bộ cài lẫn phiên bản Add-in đang cài trong máy. Nếu có **bộ cài** mới hơn, nút Cài đặt/Gỡ cài đặt bị khóa cho tới khi bạn bấm **Cập nhật bộ cài**: bộ cài mới được tải về cùng thư mục với bản cũ, bản cũ bị xóa và bộ cài mới tự mở lên; khung **Có gì mới** liệt kê thay đổi chính. Khi đã vào được bộ cài mới nhất, bộ cài mới kiểm tra tiếp Add-in đang cài và hiện nút **Cập nhật Add-in** (kèm changelog) nếu bản cài cũ hơn.

![Bộ cài thấy bản mới hơn: hiện changelog, khóa Cài đặt/Gỡ cài đặt và yêu cầu bấm Cập nhật bộ cài trước](screenshots/setup-update.png){width=62%}

### 2.2. Cài đặt im lặng / triển khai hàng loạt (dòng lệnh)

Dùng cho phòng máy hoặc triển khai tự động; **vẫn ghi HKCU, không cần quyền Administrator**, không hiện hộp thoại và không tự kiểm tra cập nhật.

```powershell
# Cài đặt im lặng, giao diện tiếng Việt (hoặc /lang=en)
Start-Process -FilePath .\Gotchu-Setup-3.4.0.exe -ArgumentList '/silent','/lang=vi' -Wait -PassThru

# Gỡ cài đặt im lặng
Start-Process -FilePath .\Gotchu-Setup-3.4.0.exe -ArgumentList '/uninstall','/silent' -Wait -PassThru
```

| Tham số | Ý nghĩa |
| --- | --- |
| `/silent` (hoặc `/s`) | Chạy không giao diện. Mặc định là **cài đặt** (hoặc cài đặt lại). |
| `/lang=vi` hoặc `/lang=en` | Chọn ngôn ngữ ghi vào registry `Language`. Bỏ trống: giữ ngôn ngữ đang cài, nếu chưa có thì theo ngôn ngữ Windows. |
| `/uninstall` (hoặc `/u`) | Gỡ cài đặt. Kết hợp `/uninstall /silent` để gỡ im lặng. |

**Mã thoát:** `0` thành công; `1` lỗi cài/gỡ (ví dụ DLL đang bị khóa); `2` Microsoft Word đang mở (hãy đóng hẳn Word rồi chạy lại); `3` tham số không hợp lệ.

### 2.3. Cài đặt dự phòng bằng PowerShell

Giải nén `Gotchu-3.4.0-win.zip`, mở PowerShell tại thư mục vừa giải nén:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -Language vi
# Gỡ cài đặt:
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

### 2.4. Gỡ cài đặt

Mở lại bộ cài và bấm **Gỡ cài đặt**, hoặc dùng lệnh `/uninstall /silent` ở trên, hoặc chạy `uninstall.ps1`. Gỡ cài đặt xóa DLL trong `%LOCALAPPDATA%\Gotchu`, khóa COM/add-in trong HKCU và khóa thiết lập `HKCU\Software\BeSuaIT\Gotchu` (bao gồm ngôn ngữ, preset, từ điển bảo vệ). Hãy sao lưu thiết lập/preset bằng nút **Xuất…** trong Tùy chọn trước khi gỡ nếu muốn giữ lại.

## 3. Làm quen với tab “Gọt Chữ”

Tab **Gọt Chữ** được chia thành các **nhóm nhỏ theo công việc** (theo phong cách của add-in Chuẩn hóa thể thức): việc chính là nút lớn, các lựa chọn cùng loại xếp dọc bên cạnh; mặc định ở chế độ **Cơ bản** gọn gàng, còn công cụ nâng cao hiện khi tích **Hiện đủ công cụ** (trong nhóm **Kiểm tra**).

| Nhóm (Cơ bản) | Nút | Công dụng |
| --- | --- | --- |
| **Gọt văn bản** | **Gọt nhanh** (nút lớn) | Tự nhận diện chuẩn (hoặc dùng chuẩn đã ghi nhớ của tài liệu), sửa ký tự/dấu câu và áp thể thức phù hợp cho toàn bộ tài liệu hoặc vùng chọn. |
| | **Quy định chung** · **Hành chính NĐ 30** · **APA 7** (nút lớn) | Áp đúng một chuẩn: chỉ ký tự/dấu câu (Quy định chung) hoặc kèm thể thức Nghị định 30 / APA 7. |
| | **Trợ lý APA 7…** | Tạo trang bìa, gợi ý và gán Heading 1–5, kiểm tra danh mục tài liệu tham khảo (chỉ báo cáo). |
| | **Áp dụng preset** | Chọn nhanh thiết lập mặc định hoặc preset đã lưu để Gọt ngay. |
| | **Tùy chọn…** | Mở hộp thoại **Tùy chọn & Xem trước**: chọn chuẩn, phạm vi, quy tắc, thể thức riêng, xem trước, quản lý preset, xuất/nhập thiết lập. |
| | **Gọt hàng loạt…** | Xử lý nhiều tệp `.docx` hoặc cả thư mục. |
| | **Chỉ vùng chọn** · **Theo dõi thay đổi** | Bật/tắt phạm vi vùng bôi đen và ghi thay đổi thành revision (Track Changes) của Word. |
| **Kiểm tra** | **Kiểm tra thể thức** (nút lớn) | Rà soát khổ giấy, lề, Quốc hiệu/Tiêu ngữ, phông, cỡ chữ, giãn dòng, thụt đầu dòng theo NĐ 30 và thêm chú thích kèm cách sửa — **không tự sửa văn bản**. |
| | **Xóa chú thích kiểm tra** | Xóa mọi chú thích do Gọt Chữ tạo; chú thích của người khác giữ nguyên. |
| | **Hiện đủ công cụ** (checkbox) | Hiện thêm các nhóm nâng cao **Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị** và nút **Chèn mã QR**. |
| **Bố cục và trang** | **Định dạng trang giấy** (nút lớn) | Đặt A4 và lề chuẩn NĐ 30 (trên/dưới 2 cm, trái 3 cm, phải 1,6 cm) cho mọi section, giữ chiều ngang/dọc. |
| | **Chuẩn hóa bố cục** (menu) | **Quốc hiệu – Tiêu ngữ – Cơ quan ban hành**; **Nơi nhận – Người ký**; **Cả hai mục trên**; **Sửa xuống dòng và khoảng trắng**. |
| | **Chèn đường kẻ** (menu) | Chèn đường kẻ dưới Tiêu ngữ, Cơ quan ban hành, Trích yếu, Phụ lục hoặc **Chèn tất cả**. |
| | **Chèn số trang** (nút lớn) | Chèn số trang vào chân trang (canh giữa), ẩn trang đầu; mỗi Phụ lục đánh số lại từ 1. |
| | **Chèn trang ngang** · **Chèn trang dọc** · **Xóa trang thừa** | Chèn một trang đổi hướng tại con trỏ; xóa trang trống thừa ở cuối tài liệu. |
| **Tiện ích** | **Đọc số tiền** (nút lớn) | Đọc số tiền thành chữ tiếng Việt và chèn ngay sau số đang chọn (tùy chọn tư/lẻ/ngàn). |
| **Thông tin** | **Thông tin** (menu) | **Quy tắc & giới hạn**, **Hướng dẫn sử dụng** (theo ngôn ngữ đang dùng), đổi ngôn ngữ **Tiếng Việt / English**, **Kiểm tra cập nhật…**, **Báo lỗi / đề xuất…** và **Thông tin Add-in**. |

![Tab Gọt Chữ trên ribbon Word — 4 nhóm gọn theo việc: Gọt văn bản, Kiểm tra, Bố cục và trang, Tiện ích, cùng menu Thông tin](screenshots/ribbon-tab.png){width=100%}

Các nhóm nâng cao (bật **Hiện đủ công cụ** — xem mục 19): **Bảng và ảnh** (căn giữa bảng/ảnh, lặp dòng tiêu đề, căn giữa/căn trên ô, xóa ký tự thừa khi dán từ Excel, giữ cùng đoạn sau, tô vàng chỗ trống), **Chữ và dấu** (cỡ chữ 13/14/15, bỏ dấu oà/uý – òa/úy, i/y, dấu phẩy thập phân, chuyển Unicode), **Giãn chữ** (co/giãn/normal, co vừa đoạn), **Hiển thị** (ranh giới văn bản, dấu góc, ký hiệu soạn thảo).

### 3.1. Menu Thông tin

Nhóm **Thông tin** có một nút menu **Thông tin** gồm:

| Mục | Tác dụng |
| --- | --- |
| **Quy tắc & giới hạn** | Mở PDF nhúng `quy-tac.pdf` (giao diện tiếng Việt) hoặc `quy-tac-en.pdf` (giao diện tiếng Anh). |
| **Hướng dẫn sử dụng** | Mở tài liệu này (`huong-dan-su-dung.pdf` / `huong-dan-su-dung-en.pdf`) theo ngôn ngữ giao diện. |
| **Tiếng Việt / English** (có dấu ✓ ở mục đang dùng) | Đổi ngôn ngữ giao diện (ghi ngay vào `HKCU\Software\BeSuaIT\Gotchu\Language`). Hãy lưu tài liệu, đóng hẳn Word rồi mở lại để áp dụng. |
| **Kiểm tra cập nhật…** | Mở hộp thoại kiểm tra cập nhật: xem **Có gì mới** và bấm **Cập nhật ngay**. |
| **Báo lỗi / đề xuất…** | Mở biểu mẫu báo lỗi/đề xuất rồi chuyển tới GitHub Issues. |
| **Thông tin Add-in** | Xem phiên bản add-in, phiên bản Word, hệ điều hành, ngôn ngữ, đường dẫn và giấy phép; có nút **Sao chép thông tin** và **Trang dự án**. |

![Menu Thông tin trên tab Gọt Chữ — Quy tắc & giới hạn hiển thị đúng dấu &, có dấu ✓ ở ngôn ngữ đang dùng](screenshots/info-menu.png){width=62%}

![Hộp thoại Thông tin Add-in: phiên bản, môi trường Word/Windows, đường dẫn cài đặt và giấy phép](screenshots/about.png){width=52%}

### 3.2. Đổi ngôn ngữ giao diện

Chọn **Thông tin → English** (hoặc **Tiếng Việt**). Gọt Chữ ghi ngôn ngữ vào registry và nhắc bạn lưu tài liệu, đóng hẳn Word rồi mở lại — sau khi mở lại, giao diện, ribbon, tài liệu PDF offline và thông báo đều theo ngôn ngữ mới. (Từ bản 3.3.0, mục chọn ngôn ngữ trong hộp thoại **Tùy chọn** đã được bỏ; mọi thay đổi ngôn ngữ thực hiện tại menu **Thông tin**.)

## 4. Gọt nhanh và ba chuẩn có sẵn

### 4.1. Gọt nhanh

- Nếu tài liệu **đã ghi nhớ chuẩn** (xem mục 7), Gọt nhanh dùng đúng chuẩn đã nhớ. Nếu chưa, add-in tự nhận diện theo dấu hiệu trong văn bản rồi áp dụng.
- Nếu bật **Chỉ vùng chọn**, chỉ các đoạn giao với vùng bôi đen được xử lý (và không áp khổ giấy/lề/số trang).
- Kết quả được tóm tắt trong hộp thoại **Gọt Chữ — Kết quả**; nhấn `Ctrl+Z` để hoàn tác toàn bộ lần Gọt (Word 2010 trở lên).

### 4.2. Quy định chung (V01–V05)

Dùng cho văn bản thông thường: gạch dài → gạch ngắn, nháy thẳng → nháy cong, `&` → `và` trong câu tiếng Việt, bỏ phẩy trước “và”, chuẩn hóa trích lồng. **Không** đổi trang, lề, phông, không áp thể thức.

![Hộp thoại Gọt Chữ — Kết quả sau khi áp dụng Quy định chung](screenshots/result-general.png){width=50%}

### 4.3. Hành chính & hồ sơ dự án (Nghị định 30/2020/NĐ-CP)

Sửa ký tự/dấu câu theo Quy định chung, đồng thời áp thể thức: A4, lề chuẩn, Times New Roman 14, giãn dòng 1,5, các khối Quốc hiệu / Tiêu ngữ / Số, ký hiệu / ngày tháng / tên loại & trích yếu / Kính gửi / Nơi nhận, số trang canh giữa chân trang và ẩn ở trang đầu. Đoạn đã canh giữa được giữ canh giữa; đoạn trong bảng và đoạn bị bỏ qua không bị áp thể thức.

![Hộp thoại Gọt Chữ — Kết quả sau khi áp dụng Hành chính (NĐ 30)](screenshots/result-admin.png){width=50%}

### 4.4. APA 7

Sửa ký tự/dấu câu theo APA (giữ `&` trong trích dẫn/danh mục, en dash cho khoảng số/trang), áp A4, lề 2,54 cm, Times New Roman 12, giãn dòng đôi, thụt treo 1,27 cm cho mục tài liệu tham khảo, số trang góc trên phải. Chi tiết quy tắc xem **Quy tắc & giới hạn**.

## 5. Tùy chọn & Xem trước

Hộp thoại gồm cột thiết lập bên trái, khu xem trước bên phải với 5 tab (**Xem trước**, **Chi tiết thay đổi**, **Từ điển bảo vệ**, **Quy tắc thêm**, **Thể thức riêng**) và thanh preset phía trên.

![Hộp thoại Tùy chọn & Xem trước — cột thiết lập bên trái, khu xem trước bên phải, thanh preset phía trên](screenshots/options.png){width=88%}

### 5.1. Cột thiết lập bên trái

- **Chuẩn áp dụng:** Tự động nhận diện, Quy định chung, Hành chính (NĐ 30), APA 7 hoặc Thể thức riêng.
- **Phạm vi:** Toàn bộ tài liệu hoặc Vùng chọn.
- **Làm gì:** Sửa ký tự & dấu câu; Áp dụng thể thức; Theo dõi thay đổi (Track Changes).
- **Bỏ qua:** Đoạn tô nền vàng; đoạn có bookmark `gotchu_skip`.
- **Sửa chữ trong đầu/chân trang có sẵn:** chỉ sửa ký tự/dấu câu trong header/footer đã có nội dung, không đổi bố cục (mặc định tắt).
- **Chèn thêm số trang (giữ nội dung cũ):** khi đầu/chân trang đã có nội dung, thay vì bỏ qua số trang, Gọt Chữ **chèn thêm** trường số trang vào vùng đích và **giữ nguyên nội dung cũ** (xem mục 8).
- **Xem trước:** bấm **Xem trước** để xem chuẩn sẽ áp dụng, số thay đổi ký tự/dấu câu, các khối thể thức dự kiến và văn bản sau khi Gọt.
- **Áp dụng:** sửa tài liệu thật. **Đóng** chỉ lưu các thiết lập đã đóng hộp thoại (từ điển bảo vệ, preset/mặc định nếu đã lưu) mà chưa sửa tài liệu. (Đổi ngôn ngữ tại **Thông tin → Tiếng Việt / English**.)

### 5.2. Các tab xem trước

- **Xem trước:** văn bản sau Gọt tô màu (đỏ gạch ngang = bỏ, xanh = thêm), kèm tóm tắt dự kiến.
- **Chi tiết thay đổi:** từng thay đổi Trước → Sau theo đoạn và quy tắc; nút **Sao chép báo cáo** chép toàn bộ báo cáo xem trước vào clipboard.
- **Từ điển bảo vệ:** mỗi dòng một từ/cụm luôn giữ nguyên (không phân biệt hoa/thường; dòng bắt đầu bằng `#` là ghi chú). Lưu tự động vào `%LOCALAPPDATA%\Gotchu\protected-terms.txt`.
- **Quy tắc thêm (V06–V10, mặc định tắt):** V06 bỏ khoảng trắng thừa; V07 `...` → `…`; V08 thống nhất gạch đầu dòng về `-`; V09 vị trí dấu thanh kiểu cũ/kiểu mới; V10 đệm `0` ngày/tháng NĐ 30.
- **Thể thức riêng:** tự định nghĩa khổ giấy (A4/A5/Letter/Legal hoặc kích thước cm, kể cả khổ ngang), lề trên/dưới/trái/phải, khoảng cách đầu/chân trang, phông chữ, cỡ chữ, giãn dòng (lần), thụt đầu dòng (cm; âm = thụt treo), canh lề, khoảng cách trước/sau đoạn, vị trí số trang (đầu/chân trang: trái/giữa/phải hoặc không đánh số) và ẩn số trang trang đầu.

![Tab Xem trước — văn bản sau khi Gọt được tô màu: đỏ gạch ngang là phần bỏ, xanh đậm là phần thêm](screenshots/options-preview.png){width=88%}

![Tab Chi tiết thay đổi — từng thay đổi Trước → Sau theo đoạn và quy tắc](screenshots/options-details.png){width=88%}

![Tab Từ điển bảo vệ — mỗi dòng một từ/cụm luôn giữ nguyên](screenshots/options-protected.png){width=88%}

![Tab Quy tắc thêm — V06 đến V10 (mặc định tắt)](screenshots/options-rules.png){width=88%}

![Chi tiết thay đổi khi bật quy tắc tùy chọn — mỗi thay đổi gắn nhãn V06–V10](screenshots/options-details-rules.png){width=88%}

![Tab Thể thức riêng — khổ giấy, lề, phông chữ, giãn dòng, thụt đầu dòng, canh lề, khoảng cách đoạn, vị trí số trang](screenshots/options-custom.png){width=88%}

### 5.3. Preset, thiết lập mặc định và xuất/nhập

Thanh preset phía trên hộp thoại có các nút:

- **Lưu thành preset…:** lưu thiết lập hiện tại thành preset có tên (tối đa 30 preset, tên tối đa 60 ký tự). Trùng tên sẽ hỏi ghi đè.
- **Xóa preset:** xóa preset đã lưu (không xóa Mặc định/Tùy chỉnh).
- **Lưu làm mặc định:** lấy thiết lập hiện tại làm mặc định cho **Gọt nhanh**, menu **Áp dụng preset** và các lần mở Word sau.
- **Khôi phục mặc định:** đưa thiết lập mặc định về ban đầu (các preset đã lưu vẫn giữ).
- **Xuất…:** lưu thiết lập mặc định + toàn bộ preset ra tệp `.gotchu` (hoặc `.txt`) để sao lưu/chia sẻ.
- **Nhập…:** chọn tệp `.gotchu`/`.txt` đã xuất. Sau khi xác nhận, thiết lập mặc định và toàn bộ preset hiện tại được **thay thế** bằng nội dung tệp; nếu tệp chỉ có preset vẫn nhập được. Tệp không có mục `[default]`/`[preset]` hợp lệ sẽ bị từ chối.

Tệp xuất dùng định dạng văn bản UTF-8 giống `presets.txt` (các khối `[default]` / `[preset]` với dòng `key=value`), có thể mở đọc và chỉnh sửa bằng Notepad nếu cần. Tệp này **không** chứa từ điển bảo vệ, ngôn ngữ giao diện hay thiết lập tự động kiểm tra cập nhật.

![Thanh preset phía trên hộp thoại — chọn preset đã lưu rồi bấm Xem trước để xem kết quả dự kiến](screenshots/options-presets.png){width=88%}

## 6. Các vùng mở rộng và quy tắc tùy chọn

- Khi **Sửa ký tự & dấu câu** bật, Gọt Chữ sửa cả ký tự/dấu câu trong **footnote, endnote** và **hộp chữ/hình khối** (kể cả text box trong nhóm) — chỉ sửa ký tự, không áp thể thức.
- Với **header/footer đã có nội dung**, bật **Sửa chữ trong đầu/chân trang có sẵn** để chỉ sửa chữ, giữ nguyên bố cục.
- Đoạn tô nền vàng hoặc đặt bookmark `gotchu_skip` được bỏ qua hoàn toàn (không sửa ký tự lẫn thể thức).
- Thay đổi của Gọt Chữ được gom vào một `UndoRecord` để `Ctrl+Z` hoàn tác một lần (trên Word 2010 trở lên; Word 2007 không có UndoRecord).
- Không xử lý comment hay tracked changes có sẵn. Nếu tài liệu đang có revision chưa duyệt, Gọt Chữ báo lỗi và yêu cầu Accept/Reject trước.

![Đoạn tô nền vàng được bỏ qua hoàn toàn — chỉ các đoạn khác được Gọt](screenshots/word-skip.png){width=82%}

![Hộp thoại Kết quả ghi rõ số đoạn bị bỏ qua](screenshots/result-skip.png){width=42%}

![Bật Theo dõi thay đổi — mọi thay đổi của Gọt Chữ hiện thành revision trong thẻ Review để bạn Accept/Reject](screenshots/word-track.png){width=82%}

![Hộp thoại Kết quả ghi rõ số revision đã tạo](screenshots/result-track.png){width=42%}

## 7. Ghi nhớ chuẩn theo từng tài liệu

Từ phiên bản 3.0.0, sau mỗi lần Gọt thành công, chuẩn đã áp dụng được lưu vào **document variable `GotchuStandard`** của chính tài liệu đó (giá trị `general`, `admin`, `apa` hoặc `custom`):

- Lần **Gọt nhanh** sau trên cùng tài liệu sẽ dùng đúng chuẩn đã nhớ thay vì tự nhận diện lại — tránh trường hợp thêm vài câu trích dẫn làm bộ nhận diện đổi từ Hành chính sang APA hoặc ngược lại.
- Khi mở **Tùy chọn & Xem trước**, ô **Chuẩn áp dụng** tự hiển thị chuẩn đã nhớ của tài liệu (nếu thiết lập đang là Tự động nhận diện).
- Muốn **tự nhận diện lại** cho tài liệu: mở **Tùy chọn & Xem trước**, chọn **Tự động nhận diện (khuyên dùng)** rồi bấm **Áp dụng**. Kết quả nhận diện mới sẽ được ghi lại vào biến tài liệu.
- Chuẩn đã nhớ đi theo tệp `.docx` khi lưu/chia sẻ. Gỡ cài đặt add-in không xóa biến này khỏi tài liệu (có thể xóa thủ công trong Word bằng hộp thoại Variables nếu cần).

## 8. Chèn thêm số trang khi đầu/chân trang đã có nội dung

Mặc định, nếu tài liệu đã có nội dung ở đầu/chân trang, Gọt Chữ không tự thêm số trang để tránh ghi đè/trùng lặp và chỉ ghi chú trong kết quả.

Bật ô **Chèn thêm số trang (giữ nội dung cũ)** (trong Tùy chọn hoặc lưu vào preset/mặc định) để đổi hành vi:

- Nếu vùng đích (đầu trang với APA 7; chân trang với NĐ 30; vị trí đã chọn với Thể thức riêng) còn trống nhưng vùng kia có nội dung: số trang được chèn vào vùng trống, không đụng vùng kia.
- Nếu vùng đích đã có nội dung: Gọt Chữ **chỉ chèn thêm** tab + trường số trang vào cuối nội dung hiện có, **không xóa, không sửa nội dung cũ** và không đổi định dạng đoạn hiện có; phông/cỡ/màu của số trang theo chuẩn đang áp dụng. Kết quả có ghi chú “đã chèn thêm số trang… giữ nguyên nội dung cũ”.
- Tùy chọn chỉ áp dụng cho tài liệu **một section**; tài liệu nhiều section vẫn giữ nguyên header/footer và không tự thêm số trang.
- Tùy chọn này được lưu trong preset/mặc định và tệp xuất/nhập `.gotchu`.

## 9. Gọt hàng loạt

Nút **Gọt hàng loạt…** cho phép chọn nhiều tệp `.docx` hoặc cả thư mục (tùy chọn gồm thư mục con), chọn chuẩn/quy tắc rồi Gọt và lưu:

- **Bản sao** cạnh tệp gốc với hậu tố `-gotchu` (mặc định), hoặc
- **Ghi đè** tệp gốc (có xác nhận).

Tệp không có thay đổi được bỏ qua (không tạo bản sao/không ghi đè). Báo cáo từng tệp nêu thành công / không đổi / lỗi. Chỉ xử lý tệp `.docx`; tệp đang mở trong Word, tệp chỉ đọc (khi ghi đè) hoặc tệp hỏng sẽ báo lỗi riêng. Gọt hàng loạt luôn ghi sạch (không tạo revision), dùng thể thức riêng/tùy chọn chèn thêm số trang của thiết lập hiện tại và cũng ghi nhớ chuẩn vào từng tệp.

![Hộp thoại Gọt hàng loạt — danh sách tệp .docx, chuẩn áp dụng, quy tắc thêm, kiểu lưu và kết quả từng tệp](screenshots/batch.png){width=88%}

![Hộp thoại Batch normalize — giao diện tiếng Anh](screenshots/batch-en.png){width=70%}

## 10. Trợ lý APA 7

Nút **Trợ lý APA 7…** mở hộp thoại 3 tab:

1. **Trang bìa:** tạo trang bìa APA 7 sinh viên từ biểu mẫu (tiêu đề, tác giả, đơn vị, môn học, giảng viên, ngày). Chèn vào đầu tài liệu, Times New Roman 12 canh giữa giãn dòng đôi, tiêu đề in đậm, ngắt trang trước nội dung cũ, đặt A4/lề 2,54 cm và số trang góc trên phải nếu header đang trống.
2. **Gán Heading 1–5:** gợi ý các dòng tiêu đề (in đậm/nghiêng/canh giữa, viết hoa, đánh số `1.`, `1.1`… hoặc từ khóa) để chọn cấp và áp dụng Heading 1–5 theo APA (Times New Roman 12, đen, giãn dòng đôi; Cấp 1 canh giữa đậm; Cấp 2 trái đậm; Cấp 3 trái đậm nghiêng; Cấp 4/5 thụt 1,27 cm, kết thúc bằng dấu chấm).
3. **Danh mục tham khảo:** kiểm tra thứ tự ABC (bỏ dấu tiếng Việt) và đối chiếu trích dẫn trong bài ↔ danh mục (thiếu, sai năm, không được trích dẫn). **Chỉ báo cáo, không sửa nội dung**; có nút **Sao chép báo cáo**.

![Trợ lý APA 7 — tab Trang bìa: nhập thông tin rồi bấm Tạo trang bìa](screenshots/apa-titlepage.png){width=62%}

![Trợ lý APA 7 — tab Gán Heading 1–5: chọn cấp cho từng dòng tiêu đề gợi ý](screenshots/apa-headings.png){width=62%}

![Trợ lý APA 7 — tab Danh mục tham khảo: báo cáo thứ tự ABC và đối chiếu trích dẫn (chỉ báo cáo)](screenshots/apa-references.png){width=62%}

## 11. Tài liệu offline nhúng PDF

- **Thông tin → Quy tắc & giới hạn** mở `quy-tac.pdf` (giao diện tiếng Việt) hoặc `quy-tac-en.pdf` (giao diện tiếng Anh); **Thông tin → Hướng dẫn sử dụng** mở `huong-dan-su-dung.pdf` hoặc `huong-dan-su-dung-en.pdf`.
- Bốn tệp PDF được nhúng thẳng vào DLL dưới dạng tài nguyên (`RCDATA`), ghi ra `%LOCALAPPDATA%\Gotchu\docs` khi mở lần đầu rồi mở bằng trình xem PDF mặc định của Windows. Không cần mạng, không phụ thuộc GitHub và người dùng không sửa trực tiếp như tệp Word.
- Tài liệu mở **theo ngôn ngữ giao diện đang đặt trong add-in** (`Language` trong registry): tiếng Việt mở tài liệu tiếng Việt, English mở tài liệu tiếng Anh (hình ảnh trong tài liệu tiếng Anh cũng dùng giao diện tiếng Anh). Bản Markdown gốc nằm trên GitHub: `docs/QUY-TAC.md`, `docs/QUY-TAC.en.md`, `docs/HUONG-DAN-SU-DUNG.md`, `docs/HUONG-DAN-SU-DUNG.en.md`.

## 12. Kiểm tra cập nhật (trong Word)

**Thông tin → Kiểm tra cập nhật…** mở hộp thoại kiểm tra bản mới nhất trên GitHub, hiện kết quả, danh sách **Có gì mới** (các gạch đầu dòng ngắn từ ghi chú phát hành) và tùy chọn tự động kiểm tra:

- **Tự động (bật mặc định, tối đa 1 lần/24 giờ):** khi mở Word, Gọt Chữ kiểm tra `api.github.com/repos/BeSuaIT/gotchu/releases/latest`. Nếu có bản mới hơn, Gọt Chữ **tự tải và cài bản mới**: tải bộ cài mới, xác minh SHA-256, rút DLL mới từ bộ cài và ghi đè vào `%LOCALAPPDATA%\Gotchu`, rồi hiện thông báo kèm changelog nhắc bạn **lưu tất cả tài liệu đang mở, đóng hẳn Word và mở lại**. Khi mở lại, Gọt Chữ thông báo **cập nhật thành công** lên phiên bản mới kèm changelog. Không gửi tài liệu hay dữ liệu cá nhân; chỉ gửi User-Agent `Gotchu/<phiên bản>`.
- **Thủ công:** bấm **Thông tin → Kiểm tra cập nhật…** → hộp thoại báo **“Đã có phiên bản mới x.y.z”** kèm changelog; bấm **Cập nhật ngay** để tải và cài như chế độ tự động. Nếu đang dùng bản mới nhất, hộp thoại báo “Bạn đang dùng bản mới nhất” và nút **Cập nhật ngay** bị tắt. Có liên kết **Mở trang Releases trên GitHub** để tải thủ công khi cần.
- Hộp thoại cũng có ô **Tự động kiểm tra và cập nhật khi mở Word** (lưu ở `HKCU\Software\BeSuaIT\Gotchu\AutoUpdateCheck`).

![Hộp thoại Kiểm tra cập nhật — đã có bản mới kèm Có gì mới và nút Cập nhật ngay](screenshots/update-check.png){width=68%}

![Thông báo sau khi tự động tải và cài bản mới: nhắc lưu tài liệu, đóng hẳn Word rồi mở lại](screenshots/update-auto.png){width=56%}

![Lần mở Word kế tiếp: thông báo cập nhật thành công lên phiên bản mới](screenshots/update-success.png){width=56%}

## 13. Báo lỗi / đề xuất tới GitHub

Nút **Báo lỗi / đề xuất…** mở biểu mẫu dành cho cả người chưa quen GitHub:

1. **Email liên hệ (không bắt buộc):** nếu nhập, phải đúng định dạng email; email được đưa vào nội dung issue để liên hệ lại.
2. **Tên issue:** tiêu đề ngắn gọn (bắt buộc).
3. **Chi tiết issue:** mô tả lỗi/thao tác/điều mong muốn (bắt buộc).
4. **Hình ảnh đính kèm (không bắt buộc):** bấm **Chọn ảnh…** để chọn tệp `.png`, `.jpg`, `.jpeg`, `.gif` hoặc `.bmp`.
5. Bấm **Gửi tới GitHub**. Gọt Chữ mở trang tạo issue mới trên GitHub với tiêu đề và nội dung được điền sẵn (kèm phiên bản Gọt Chữ, phiên bản Word, ngôn ngữ giao diện). **Chưa có dữ liệu nào được gửi đi cho tới khi bạn bấm “Submit new issue” trên GitHub.**
6. Nếu có ảnh: ảnh được **sao chép vào clipboard**. Trên trang GitHub vừa mở, bấm vào ô nội dung issue, nhấn `Ctrl+V` để dán ảnh, rồi bấm **Submit new issue**. Nếu ảnh quá lớn hoặc không sao chép được, có thể kéo-thả ảnh trực tiếp vào trang GitHub.
7. GitHub yêu cầu đăng nhập tài khoản GitHub để tạo issue. Không đăng thông tin cá nhân hoặc nội dung tài liệu nhạy cảm. Nếu không muốn công khai, hãy gửi email liên hệ kèm mô tả khái quát thay vì chi tiết nhạy cảm.

![Hộp thoại Báo lỗi / đề xuất — email, tên issue, chi tiết và ảnh đính kèm](screenshots/report-form.png){width=68%}

## 14. Quyền riêng tư và dữ liệu

- Mọi xử lý văn bản diễn ra **trên máy bạn**; add-in không gửi nội dung tài liệu ra ngoài.
- Khi bật tự động kiểm tra cập nhật, add-in chỉ gửi yêu cầu HTTPS tới `api.github.com` để đọc thông tin bản phát hành mới nhất (tối đa 1 lần/24 giờ).
- Tài liệu PDF offline được mở từ tài nguyên nhúng, không truy cập mạng.
- Hộp thoại báo lỗi chỉ mở trình duyệt tới trang tạo issue trên GitHub với nội dung do bạn nhập; dữ liệu chỉ được gửi khi bạn bấm **Submit new issue** trên GitHub.
- Thiết lập cục bộ nằm tại `HKCU\Software\BeSuaIT\Gotchu` và `%LOCALAPPDATA%\Gotchu` (DLL, `presets.txt`, `protected-terms.txt`, `docs\*.pdf`, log).

## 15. Xử lý sự cố thường gặp

| Hiện tượng | Cách xử lý |
| --- | --- |
| Không thấy tab **Gọt Chữ** sau khi cài | Đóng hẳn Word (kiểm tra Task Manager không còn `WINWORD.EXE`) rồi mở lại. Kiểm tra **File → Options → Add-ins → Manage: COM Add-ins → Go…** xem “Gọt Chữ” đã tích chưa. |
| Bộ cài báo Word đang mở | Đóng hẳn tất cả cửa sổ Word (kể cả tài liệu ẩn) rồi chạy lại; với `/silent` mã thoát là `2`. |
| Bộ cài khóa **Cài đặt**/**Gỡ cài đặt** và hiện **Cập nhật bộ cài** | Đã có bộ cài mới hơn — bấm **Cập nhật bộ cài** trước (bắt buộc). Bộ cài mới được tải cùng thư mục, bản cũ tự xóa và bộ cài mới tự mở. |
| Bộ cài hiện nút **Cập nhật Add-in** | Bộ cài đang chạy là mới nhất nhưng Add-in đã cài trong Word cũ hơn — bấm **Cập nhật Add-in** (tương đương Cài đặt lại) để cài bản đi kèm. |
| Tự động cập nhật đã tải nhưng Word vẫn dùng bản cũ | Lưu tất cả tài liệu, đóng hẳn Word rồi mở lại — DLL mới được nạp ở lần mở kế tiếp và Gọt Chữ sẽ báo cập nhật thành công. |
| Nút **Quy tắc & giới hạn** / **Hướng dẫn sử dụng** không mở được | Máy chưa có trình xem PDF mặc định. Cài Edge/Adobe Reader hoặc mở trực tiếp tệp trong `%LOCALAPPDATA%\Gotchu\docs`. |
| Không thấy nhóm **Bảng và ảnh**, **Chữ và dấu**, **Giãn chữ**, **Hiển thị** hay nút **Chèn mã QR** | Đang ở chế độ Cơ bản — tích **Hiện đủ công cụ** trong nhóm **Kiểm tra**; thiết lập được ghi nhớ cho lần mở Word sau (`FullTools`). |
| **Chuẩn hóa bố cục** báo “không nhận diện được khối” | Khối Quốc hiệu/Kính gửi/Nơi nhận cần có dòng chữ tương ứng (ví dụ “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM”, “Độc lập - Tự do - Hạnh phúc”, “Số: …”, dòng ngày tháng, “Nơi nhận:” và chữ ký “TM./KT.”). Gọt Chữ không đoán bừa để tránh làm hỏng bố cục. |
| **Kiểm tra thể thức** báo nhiều chú thích | Đó là các gợi ý sửa (giãn dòng 1,5; thụt đầu dòng 1 cm; cỡ 13–14; phông Times New Roman; lề/khổ A4; Quốc hiệu/Tiêu ngữ). Bấm **Xóa chú thích kiểm tra** để dọn, hoặc **Gọt theo chuẩn Hành chính NĐ 30** để sửa tự động rồi kiểm tra lại. |
| Đổi ngôn ngữ nhưng giao diện chưa đổi ngay | Đóng hẳn Word rồi mở lại; ngôn ngữ được áp dụng khi Word khởi động. |
| Tự động kiểm tra cập nhật không báo gì | Có thể đang dùng bản mới nhất, mất mạng, hoặc đã kiểm tra trong 24 giờ qua (hoặc đã tắt tự động). Dùng **Thông tin → Kiểm tra cập nhật…** để kiểm tra thủ công. |
| Gọt nhanh dùng sai chuẩn so với lần trước | Tài liệu đang ghi nhớ chuẩn cũ. Mở **Tùy chọn & Xem trước**, chọn **Tự động nhận diện (khuyên dùng)** rồi **Áp dụng** để nhận diện và ghi nhớ lại. |
| Tài liệu có revision chưa duyệt | Duyệt Accept/Reject trong thẻ **Review** trước khi Gọt. |
| Muốn khôi phục sau khi Gọt | Nhấn `Ctrl+Z` (Word 2010 trở lên) hoặc dùng bản sao đã lưu trước khi Gọt. |
| Báo lỗi không mở được GitHub | Kiểm tra trình duyệt mặc định và kết nối mạng; nội dung đã nhập vẫn còn trong hộp thoại để thử lại. |

## 16. Tệp và thư mục liên quan

| Đường dẫn | Nội dung |
| --- | --- |
| `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.x64.dll`, `Gotchu.AddIn.x86.dll` | Add-in 64-bit / 32-bit. |
| `%LOCALAPPDATA%\Gotchu\presets.txt` | Thiết lập mặc định và preset đã lưu. |
| `%LOCALAPPDATA%\Gotchu\protected-terms.txt` | Từ điển bảo vệ. |
| `%LOCALAPPDATA%\Gotchu\docs\quy-tac.pdf`, `quy-tac-en.pdf`, `huong-dan-su-dung.pdf`, `huong-dan-su-dung-en.pdf` | Bản PDF offline (Việt/Anh) được trích từ tài nguyên nhúng khi mở. |
| `%LOCALAPPDATA%\Gotchu\updates\` | Thư mục tạm chứa bộ cài mới tải về khi Add-in tự cập nhật (tự dọn sau khi dùng). |
| `HKCU\Software\BeSuaIT\Gotchu` | `Language`, `TrackChanges`, `FullTools`, `InstalledVersion`, `AutoUpdateCheck`, `LastUpdateCheck`, `PendingUpdateNotice`, `PendingUpdateNotes`, `SkipYellowHighlight`, `SkipBookmark`. |
| `HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn` | Đăng ký COM Add-in (HKCU, cả hai view registry trên Windows 64-bit). |

## 17. Tiện ích bổ sung 3.1.0

> **Ghi công:** nhóm **Tiện ích** và cách dùng biểu tượng gốc của Word trên ribbon lấy cảm hứng từ add-in **“Chuẩn hóa thể thức”** của **Nguyễn Ngọc Tiến** (@tiennn.ict) — <https://ngoctien.id.vn/> / <https://ngoctien.ng/chuan-hoa-the-thuc> (Apache-2.0). Gọt Chữ triển khai độc lập bằng C++/Win32, không sao chép mã VBA hay tài nguyên của add-in gốc. Dòng ghi công nằm ở chân bộ cài, `NOTICE.md` và tài liệu này; xem thêm `NOTICE.md`.

### 17.1. Đọc số tiền

Nút **Đọc số tiền** trong nhóm **Tiện ích** (tab **Gọt Chữ**):

1. Bôi đen số tiền trong tài liệu (ví dụ `1250000`, `1.250.000`, `1.234,56`, `2.500.000 VNĐ`) rồi bấm **Đọc số tiền** — hộp thoại tự điền sẵn số đang chọn; bạn cũng có thể gõ hoặc dán số khác.
2. Hộp thoại hiển thị ngay **cách đọc** và cho chọn 3 tùy chọn:
   - **Đọc 4 là “tư”** (`24` → *hai mươi tư* thay vì *hai mươi bốn*);
   - **Đọc “lẻ” thay “linh”** (`105` → *một trăm lẻ năm* thay vì *một trăm linh năm*);
   - **Đọc “ngàn” thay “nghìn”** (`2000` → *hai ngàn* thay vì *hai nghìn*).
3. Bấm **Chèn sau số đang chọn**: Gọt Chữ giữ nguyên số gốc và chèn phần đọc trong ngoặc đơn ngay sau đó — ví dụ `1250000 (Một triệu hai trăm năm mươi nghìn đồng)`.
4. Hỗ trợ dấu phân cách nghìn `.`/`,` và tối đa 2 chữ số thập phân (đọc phần lẻ theo từng chữ số, bỏ số 0 thừa ở cuối); bỏ qua ký hiệu tiền tệ `đ`, `₫`, `VNĐ`, `VND`, `$`; số âm đọc bắt đầu bằng “âm”. Phần nguyên tối đa 18 chữ số. Số không hợp lệ sẽ hiện “(Chưa phải số tiền hợp lệ)” và nút chèn bị tắt.
5. Có thể dùng `Ctrl+Z` để hoàn tác lần chèn.

![Hộp thoại Đọc số tiền — số tiền tự điền từ vùng chọn, khung cách đọc và 3 tùy chọn tư/lẻ/ngàn](screenshots/money-reader.png){width=58%}

![Hộp thoại Read amount (giao diện tiếng Anh)](screenshots/money-reader-en.png){width=58%}

### 17.2. Nhóm “Trình bày” (từ 3.3.0 tách thành nhóm **Bảng và ảnh**)

Từ bản 3.1.0, menu **Trình bày** gom các thao tác sau; **từ bản 3.3.0** chúng được tách thành các nút riêng trong nhóm **Bảng và ảnh** (bật **Hiện đủ công cụ** — xem mục 19) và bổ sung **Xóa ký tự thừa (Excel)**:

| Mục | Tác dụng |
| --- | --- |
| **Căn giữa bảng** | Hỏi xác nhận số bảng, căn giữa và AutoFit theo cửa sổ cho mọi bảng trong tài liệu. |
| **Căn giữa ảnh** | Hỏi xác nhận số ảnh nội tuyến, căn giữa đoạn chứa ảnh và thu ảnh rộng hơn chiều ngang vùng nội dung cho vừa trang (giữ tỉ lệ). |
| **Lặp dòng tiêu đề bảng** | Đặt lặp hàng đầu tiên của mọi bảng khi bảng sang trang. |
| **Căn giữa ô** | Đặt con trỏ/bôi đen trong bảng để căn giữa ngang và giữa dọc chữ trong các ô của bảng đó. |
| **Căn trên ô** | Căn chữ lên trên trong các ô của bảng đang chọn/con trỏ. |
| **Giữ cùng đoạn sau** | Đặt “Keep with next” cho đoạn đang chọn hoặc đoạn chứa con trỏ. |
| **Tô vàng chỗ trống (...)** | Hỏi xác nhận số chỗ, tô nền vàng cho các dấu `...` và `…` còn để trống trong bài chính để dễ nhận ra chỗ chưa điền. |

Các thao tác đều dùng một bước hoàn tác của Word (khi Word hỗ trợ) và báo kết quả bằng hộp thoại.

### 17.3. Giao diện mới

- Ribbon dùng **biểu tượng gốc của Microsoft Word** (`imageMso`) cho từng nút, đồng bộ với giao diện Office; bộ cài và các hộp thoại được làm mới theo phong cách Fluent (nền trung tính, thẻ trắng, nhấn xanh lá, tiêu đề Segoe UI, vạch nhấn dưới thanh tiêu đề).
- Bộ cài có thêm nút **Mở Word** ở chân cửa sổ sau khi cài đặt thành công.
- Ghi công tác giả ý tưởng chỉ đặt trong tài liệu (mục này, `NOTICE.md`, README) và ở chân bộ cài — không chiếm chỗ trên ribbon hay trong hộp thoại.

## 18. Cập nhật 3.2.0 — menu Thông tin gọn, tài liệu song ngữ & cơ chế cập nhật mới

- **Menu Thông tin duy nhất:** nhóm **Thông tin** trên tab **Gọt Chữ** gom toàn bộ vào một menu **Thông tin** gồm Quy tắc & giới hạn, Hướng dẫn sử dụng, đổi ngôn ngữ Tiếng Việt/English, Kiểm tra cập nhật…, Báo lỗi / đề xuất… và Thông tin Add-in (mục mới: phiên bản, môi trường Word/Windows, đường dẫn, giấy phép, nút Sao chép thông tin & Trang dự án).
- **Tài liệu offline song ngữ:** cả **Quy tắc & giới hạn** và **Hướng dẫn sử dụng** đều có bản tiếng Việt và tiếng Anh (hình ảnh tiếng Anh dùng giao diện tiếng Anh); tài liệu mở theo ngôn ngữ giao diện đang đặt trong add-in.
- **Cập nhật ở bộ cài:** bộ cài kiểm tra cả phiên bản bộ cài và phiên bản Add-in đang cài; nếu bộ cài cũ hơn bản mới nhất thì khóa Cài đặt/Gỡ cài đặt, bắt buộc bấm **Cập nhật bộ cài** (tải về cùng thư mục, xóa bản cũ, mở bản mới) kèm changelog; khi đã ở bộ cài mới nhất mới kiểm tra tiếp Add-in và gợi ý **Cập nhật Add-in**.
- **Cập nhật trong Word:** tự động (tối đa 1 lần/24 giờ) tự tải và ghi đè DLL mới vào Word rồi nhắc lưu tài liệu, đóng hẳn Word và mở lại; lần mở kế tiếp báo cập nhật thành công. Kiểm tra thủ công hiện phiên bản mới + **Có gì mới**, bấm **Cập nhật ngay** cũng cài như tự động. Mọi thông báo cập nhật đều hiện changelog dạng gạch đầu dòng ngắn gọn.

## 19. Cập nhật 3.3.0 — ribbon chia nhóm theo việc & bổ sung công cụ từ “Chuẩn hóa thể thức”

Bản 3.3.0 làm lại ribbon theo phong cách của add-in **Chuẩn hóa thể thức**: gọn theo nhóm việc, việc chính là nút lớn, lựa chọn cùng loại xếp dọc; công cụ ít dùng nằm trong nhóm nâng cao và bật bằng ô **Hiện đủ công cụ** (ghi nhớ tại `FullTools`).

![Tab Gọt Chữ — chế độ Cơ bản gọn theo 4 nhóm việc](screenshots/ribbon-tab.png){width=100%}

![Bật Hiện đủ công cụ — hiện thêm Bảng và ảnh, Chữ và dấu, Giãn chữ, Hiển thị và Chèn mã QR](screenshots/ribbon-full.png){width=100%}

### 19.1. Nhóm Kiểm tra

- **Kiểm tra thể thức (không tự sửa văn bản):** kiểm tra khổ giấy A4, lề NĐ 30 (trên/dưới 2–2,5 cm, trái 3–3,5 cm, phải 1,5–2 cm), Quốc hiệu “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” và Tiêu ngữ “Độc lập - Tự do - Hạnh phúc” ở đầu văn bản, phông Times New Roman, cỡ chữ 13–14 pt, giãn dòng 1,5 và thụt đầu dòng 1 cm trên các đoạn thân bài (bỏ qua tiêu đề Heading, đoạn canh giữa/phải và đoạn quá ngắn). Mỗi lỗi được đánh dấu bằng **chú thích** bắt đầu bằng `Gọt Chữ:` kèm cách sửa; hộp thoại tóm tắt số đoạn đã kiểm tra và số chú thích theo từng nhóm.
- **Xóa chú thích kiểm tra:** xóa mọi chú thích do Gọt Chữ tạo (chú thích của người khác giữ nguyên).
- **Hiện đủ công cụ:** bật/tắt các nhóm nâng cao.

### 19.2. Nhóm Bố cục và trang

- **Định dạng trang giấy:** đặt A4, lề trên/dưới 2 cm, trái 3 cm, phải 1,6 cm, khoảng cách đầu/chân trang 1 cm cho mọi section; **giữ nguyên chiều ngang/dọc** của từng section.
- **Chuẩn hóa bố cục → Quốc hiệu – Tiêu ngữ – Cơ quan ban hành:** nhận diện khối đầu văn bản (Quốc hiệu, Tiêu ngữ, dòng `Số: …`, dòng ngày tháng; tên cơ quan đứng trước `Số:`) rồi chuyển thành **bảng 2 cột không viền**: cột trái là cơ quan ban hành + `Số: …` (in đậm phần tên cơ quan), cột phải là Quốc hiệu (in đậm), Tiêu ngữ (in đậm), ngày tháng — canh giữa, Times New Roman 13. Nếu thiếu một trong các dòng bắt buộc, Gọt Chữ báo “không nhận diện được” và không sửa gì.
- **Chuẩn hóa bố cục → Nơi nhận – Người ký:** nhận diện khối `Nơi nhận:` cùng các dòng gạch đầu dòng (`-`, `+`, `•`…) và khối chữ ký (`TM.`/`KT.`/dòng chữ hoa…) ở cuối văn bản (chữ ký có thể nằm trước hoặc sau khối Nơi nhận), chuyển thành **bảng 2 cột**: trái là Nơi nhận + danh sách, phải là chữ ký canh giữa (dòng chữ hoa in đậm), Times New Roman 12–13.
- **Chuẩn hóa bố cục → Cả hai mục trên:** làm lần lượt hai khối trên.
- **Chuẩn hóa bố cục → Sửa xuống dòng và khoảng trắng:** tách các dòng xuống dòng thủ công (Shift+Enter) thành đoạn riêng, cắt khoảng trắng thừa ở đầu/cuối đoạn và đặt ngắt trang trước mỗi tiêu đề **Phụ lục** (trừ đoạn đầu tài liệu); hiện số chỗ sẽ sửa và hỏi trước khi áp dụng.
- **Chèn đường kẻ (menu):** dùng viền dưới đoạn dưới **Tiêu ngữ**, **Cơ quan ban hành** (đoạn trước `Số:`), **Trích yếu** (dòng “Về việc…”, “v/v” hoặc đoạn ngay sau tên loại văn bản) và **Phụ lục**; **Chèn tất cả** làm cả bốn. Gọt Chữ báo số thành phần đã chèn hoặc không tìm thấy thành phần phù hợp.
- **Chèn số trang:** chèn trường số trang vào chân trang (canh giữa), ẩn ở trang đầu tiên; section bắt đầu bằng chữ “Phụ lục” được đánh số lại từ 1. Chạy lại nhiều lần không sinh trường trùng.
- **Chèn trang ngang / Chèn trang dọc:** chèn một trang đổi hướng tại vị trí con trỏ bằng hai ngắt section, giữ nguyên lề và chiều giấy của phần văn bản phía sau; nếu con trỏ đang ở trang cùng hướng thì báo và không làm gì.
- **Xóa trang thừa:** xử lý trang trống thừa ở cuối tài liệu (thường do bảng sát mép dưới trang cuối). Nếu thử thu nhỏ định dạng đoạn cuối mà không bớt được trang, Gọt Chữ khôi phục định dạng cũ và báo để bạn kiểm tra thủ công.

### 19.3. Nhóm nâng cao (bật Hiện đủ công cụ)

- **Bảng và ảnh:** **Căn giữa bảng**; **Căn giữa ảnh**; **Lặp dòng tiêu đề bảng**; **Căn giữa ô**; **Căn trên ô**; **Xóa ký tự thừa (Excel)** (xóa khoảng trắng không ngắt dòng, ký tự vô hình và khoảng trắng thừa trong các ô của bảng đang chọn); **Giữ cùng đoạn sau**; **Tô vàng chỗ trống (...)**.
- **Chữ và dấu:**
  - **Cỡ chữ 13 / 14 / 15:** đổi cỡ chữ toàn văn bản (giữ nguyên các đoạn dùng style Heading); cập nhật luôn style Normal.
  - **Bỏ dấu:** thống nhất vị trí dấu thanh cho vần oa/oe/uy toàn văn bản — **Kiểu oà, uý** (dấu trên âm chính: hòa, thúy, khỏe) hoặc **Kiểu òa, úy** (dấu trên nguyên âm đầu: hoà, thuỷ, khoẻ). Dòng Quốc hiệu “CỘNG HÒA XÃ HỘI CHỦ NGHĨA VIỆT NAM” luôn được giữ nguyên.
  - **i / y:** đổi cách viết giữa **Kiểu i** (hi vọng, kỉ niệm, kĩ thuật, lí luận, mĩ thuật, tỉ lệ, sĩ…) và **Kiểu y** (hy vọng, kỷ niệm, kỹ thuật, lý luận, mỹ thuật, tỷ lệ, sỹ…) theo từng từ, giữ nguyên hoa/thường.
  - **Dấu phẩy thập phân:** chuyển cách viết số kiểu Mỹ/anh sang Việt Nam: `1,234,567.89` → `1.234.567,89`; `0.5` → `0,5`; bỏ qua ngày tháng (`05.01.2026`) và số có nhiều dấu chấm (`3.2.0`).
  - **Chuyển Unicode:** chuyển các đoạn đang dùng font bảng mã cũ (.VnTime, .VnArial, VNI-Times, VNI-Helve…) sang Unicode và đặt phông **Times New Roman**; font TCVN3 có hậu tố H (VnTimeH…) được hiểu là chữ hoa.
- **Giãn chữ:** **◀** co chữ vùng đang chọn theo bước đã đặt (mặc định –0,1 pt, tối đa –1,5 pt); **⬤** đưa khoảng cách ký tự về 0 pt (Normal); **▶** giãn theo bước đã đặt (mặc định +0,1 pt, tối đa 3 pt); bấm **Tùy chọn giãn chữ…** để đổi bước co/giãn mỗi lần bấm (0,05–2,0 pt, xem mục 20); **Co vừa đoạn:** với các đoạn đang chọn, nếu dòng cuối còn 1–2 từ lẻ thì co dần khoảng cách ký tự từng 0,1 pt cho đến khi dòng cuối không còn chữ lẻ; không co được trong giới hạn thì giữ nguyên đoạn và báo số đoạn đã co/không co được.
- **Hiển thị:** bật/tắt **Ranh giới văn bản**, **Dấu góc**, **Ký hiệu soạn thảo** (đồng bộ với Word Options → Advanced/Display).
- **Chèn mã QR** (nhóm **Tiện ích**, bật đủ công cụ): bấm **Chèn mã QR**, nhập URL/văn bản (tự điền sẵn nội dung đang chọn nếu có), bấm **Chèn mã QR** — Gọt Chữ tạo ảnh QR 3,5 cm và chèn thành ảnh nội tuyến tại con trỏ (hoặc ngay sau vùng chọn). Nội dung quá dài (khoảng trên 600 ký tự) sẽ báo lỗi. Từ 3.4.0 hộp thoại dùng giao diện Fluent đồng bộ với các hộp thoại khác (xem mục 20).

### 19.4. Thay đổi khác

- Bỏ mục **Ngôn ngữ giao diện** khỏi hộp thoại **Tùy chọn** (đổi tại **Thông tin → Tiếng Việt / English**); ô mô tả bên trái cao hơn cho dễ đọc.
- Menu **Thông tin → Quy tắc & giới hạn** hiển thị đúng dấu `&` (không còn bị gạch chân như ký tự phím tắt).
- Tài liệu **Hướng dẫn sử dụng** và **Quy tắc & giới hạn** (Việt + Anh), README, ảnh giao diện, PDF offline và bộ cài đều được cập nhật theo giao diện mới.
- Mã QR dùng thư viện mã nguồn mở `qrcodegen` của Project Nayuki (MIT); xem `NOTICE.md` và phần đầu các tệp `third_party/qrcodegen/qrcodegen.*`.

## 20. Cập nhật 3.4.0 — Tùy chọn bước giãn chữ & hộp thoại Chèn mã QR đồng bộ

- **Tùy chọn giãn chữ…** (trong nhóm **Giãn chữ**, bật **Hiện đủ công cụ**): mở hộp thoại đặt riêng **bước co chữ** và **bước giãn chữ** cho mỗi lần bấm nút ◀ hoặc ▶.
  - Mặc định **0,1 pt** cho cả hai; nhập được từ **0,05 đến 2,0 pt** (ví dụ `0,2`, `0.3`, `0,5`); gõ sai hoặc ngoài khoảng sẽ báo lỗi và giữ hộp thoại mở.
  - Giá trị được lưu ngay vào registry `HKCU\Software\BeSuaIT\Gotchu\CharSpacingStepCondense` và `CharSpacingStepExpand`, dùng cho các lần mở Word sau; nút **Hủy** không đổi thiết lập.
  - Giới hạn co/giãn vẫn là **–1,5 pt** đến **+3 pt**; **Co vừa đoạn** vẫn tự dò từng 0,1 pt để chính xác.
  - Ô **⬤** luôn đưa khoảng cách ký tự về 0 pt (Normal). Nếu nhiều đoạn có mức giãn chữ khác nhau, lần bấm đầu tiên được tính từ 0 pt.
- **Hộp thoại Chèn mã QR làm lại theo giao diện Fluent:** tiêu đề xanh đậm + logo + phụ đề, nền kem, footer nút **Chèn mã QR** / **Hủy**, ô nhập có viền và tự chọn nội dung — đồng bộ với **Đọc số tiền**, **Thông tin Add-in**, **Kiểm tra cập nhật**… Nội dung đang bôi đen được điền sẵn (tối đa 600 ký tự).
- Ảnh giao diện mới (Việt + Anh), Hướng dẫn sử dụng, Quy tắc & giới hạn, README và 4 PDF offline được cập nhật; mã QR vẫn dùng thư viện `qrcodegen` (MIT).

![Hộp thoại Chèn mã QR theo giao diện Fluent đồng bộ: tiêu đề xanh, logo, ô nội dung, footer nút Chèn mã QR / Hủy](screenshots/qr-dialog.png){width=58%}

![Hộp thoại Tùy chọn giãn chữ: bước co chữ và bước giãn chữ mỗi lần bấm, mặc định 0,1 pt](screenshots/spacing-options.png){width=58%}

## 21. Liên kết

- Dự án & phát hành: <https://github.com/BeSuaIT/gotchu>
- Releases: <https://github.com/BeSuaIT/gotchu/releases>
- Quy tắc & giới hạn: `docs/QUY-TAC.md` (và PDF nhúng **Quy tắc & giới hạn**)
- Hướng dẫn này: `docs/HUONG-DAN-SU-DUNG.md` (và PDF nhúng **Hướng dẫn sử dụng**)
- Cài đặt & xử lý sự cố chi tiết: `docs/CAI-DAT.md`
- Kiến trúc & kiểm thử: `docs/KIEN-TRUC.md`
- Báo lỗi/đề xuất: nút **Thông tin → Báo lỗi / đề xuất…** hoặc <https://github.com/BeSuaIT/gotchu/issues>

Gọt Chữ © 2026 Bé Sữa (BeSuaIT). Phỏng theo viet-style © 2026 Sefxvn16. Cảm hứng nhóm Tiện ích: “Chuẩn hóa thể thức” — Nguyễn Ngọc Tiến (<https://ngoctien.id.vn/>). Phát hành theo giấy phép CC BY-NC 4.0 (phi thương mại).
