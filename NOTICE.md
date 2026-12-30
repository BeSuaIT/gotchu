# Ghi công, giấy phép và miễn trừ

## Tác giả dự án

**Gọt Chữ** (tiếng Anh: *Gotchu*) — COM Add-in native cho Microsoft Word (ribbon) và skill văn bản chuẩn hóa tiếng Việt.

- **Tác giả:** Bé Sữa (**BeSuaIT**) — https://github.com/BeSuaIT
- **Mã nguồn:** https://github.com/BeSuaIT/gotchu
- **Năm:** 2026

Gọt Chữ gồm:

1. **COM Add-in native cho Microsoft Word** (C++ / Win32 COM cho Word 32-bit và 64-bit, giao diện Win32), **bộ cài native tự cập nhật** (`Gotchu-Setup`), biểu tượng và tài liệu trong `src/native/`, `scripts/`, `assets/` và `docs/`: do Bé Sữa (BeSuaIT) viết.
2. **Skill văn bản độc lập** trong `skill/` (chỉ gồm Markdown, không có script): phỏng theo và chỉnh sửa từ `viet-style` (xem dưới).

## Nội dung phỏng theo viet-style

- **Tác phẩm gốc:** `viet-style` — https://github.com/sefxvn16/viet-style
- **Tác giả gốc:** Sefxvn16, Copyright © 2026 Sefxvn16
- **Giấy phép gốc:** Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0) — https://creativecommons.org/licenses/by-nc/4.0/
- **Phần sử dụng trong Gọt Chữ:**
  - `skill/SKILL.md` — phỏng theo `viet-style/SKILL.md`.
  - `skill/references/nghi-dinh-30.md` — phỏng theo `viet-style/references/nghi-dinh-30.md`.
- **Thay đổi so với bản gốc:**
  - Đổi tên skill thành `gotchu`, thêm ghi công tác giả và giấy phép.
  - Thêm ghi chú về Word add-in Gọt Chữ và quan hệ giữa skill văn bản với add-in.
  - Tách và mở rộng phần APA 7 thành tài liệu riêng `skill/references/apa-7.md`; thêm hướng dẫn chi tiết hơn về trích dẫn, danh mục tài liệu tham khảo, định dạng trang, bảng/hình và ghi chú cho tác giả Việt Nam.
  - Biên tập lại một số câu chữ cho rõ ràng, nhất quán với Gọt Chữ; giữ nguyên bản chất các quy tắc V01–V05 và H01–H13.
- **Không có bảo trợ:** Gọt Chữ không được Sefxvn16, American Psychological Association (APA), Chính phủ Việt Nam hay Microsoft bảo trợ, xác nhận hay liên kết chính thức. `viet-style` là tên của tác phẩm gốc; mọi lỗi trong bản phỏng theo thuộc về Gọt Chữ.

## Ghi công cảm hứng tính năng — Chuẩn hóa thể thức

- **Tác phẩm tham khảo:** add-in **“Chuẩn hóa thể thức”** — https://ngoctien.ng/chuan-hoa-the-thuc
- **Tác giả:** **Nguyễn Ngọc Tiến** (@tiennn.ict) — https://ngoctien.id.vn/
- **Giấy phép gốc:** Apache License 2.0 (Copyright 2026 Nguyễn Ngọc Tiến). Gọt Chữ chỉ tham khảo ý tưởng/chức năng và cách bố trí ribbon, **không sao chép mã VBA, tệp `.dotm`, hình ảnh hay tài nguyên** của add-in gốc; toàn bộ mã C++/Win32 và biểu tượng trong Gọt Chữ là phần triển khai độc lập.
- **Các điểm Gọt Chữ 3.1.0 học hỏi từ ý tưởng của tác phẩm trên:**
  - **Đọc số tiền thành chữ** (tùy chọn đọc 4 là “tư”, “lẻ” thay “linh”, “ngàn” thay “nghìn”) — mô-đun `src/native/core/money_text.*`, hộp thoại `IDD_MONEY`.
  - **Nhóm tiện ích trình bày:** căn giữa bảng & AutoFit, căn giữa ảnh nội tuyến & thu vừa chiều ngang trang, lặp dòng tiêu đề bảng, căn giữa/căn trên ô, giữ cùng đoạn sau, tô vàng chỗ còn để dấu ba chấm (`...`/`…`) — `src/native/addin/word_tools.*`, `tools_ui.*`.
  - **Dùng biểu tượng gốc của Word (`imageMso`)** trên ribbon để giao diện hòa hợp với Word thay vì lặp lại một icon duy nhất.
- **Không bảo trợ:** Việc ghi công không hàm ý Nguyễn Ngọc Tiến hay “Chuẩn hóa thể thức” bảo trợ, xác nhận hoặc liên kết chính thức với Gọt Chữ. Mọi lỗi trong phần triển khai của Gọt Chữ thuộc về Gọt Chữ.
- **Ghi công hiển thị trong sản phẩm:** dòng ghi công ở **chân bộ cài**, trong tài liệu (`NOTICE.md`, README, `docs/HUONG-DAN-SU-DUNG.md`, `docs/QUY-TAC.md`, nội dung PDF offline). Ribbon, menu Trình bày và các hộp thoại **không** hiển thị dòng ghi công để giao diện gọn gàng.

## Nguồn chuẩn và ghi chú pháp lý

- **Nghị định 30/2020/NĐ-CP** ngày 30/12/2020 của Chính phủ Việt Nam về công tác văn thư (bao gồm thể thức, kỹ thuật trình bày văn bản hành chính tại Phụ lục I, viết hoa tại Phụ lục II, chữ viết tắt và mẫu trình bày tại Phụ lục III) là văn bản pháp quy của Nhà nước Cộng hòa xã hội chủ nghĩa Việt Nam. Gọt Chữ chỉ tóm tắt, hệ thống hóa và hướng dẫn áp dụng, không thay thế văn bản gốc. Khi cần tra cứu pháp lý, dùng toàn văn Nghị định và các văn bản sửa đổi, bổ sung, thay thế (nếu có).
- **APA 7** là chuẩn của American Psychological Association. Tài liệu trong `skill/references/apa-7.md` là phần tóm tắt do Gọt Chữ biên soạn từ hướng dẫn công khai trên https://apastyle.apa.org, không sao chép cẩm nang *Publication Manual of the American Psychological Association* (7th ed.). APA và các nhãn hiệu liên quan là tài sản của American Psychological Association.
- **Microsoft Word** và Office là nhãn hiệu của Microsoft Corporation. Gọt Chữ là tiện ích độc lập, không phải sản phẩm chính thức của Microsoft. Bản phát hành không phân phối lại DLL của Microsoft; bộ Primary Interop Assemblies (PIAs) Office chỉ được dùng làm tham chiếu lúc build từ bản Office đã cài trên máy.

## Thành phần bên thứ ba trong bộ cài

- **Mbed TLS 2.28.8** — https://github.com/Mbed-TLS/mbedtls (mã nguồn trong `third_party/mbedtls/`): dùng làm TLS client dự phòng cho bộ cài (khi WinHTTP của Windows cũ không hỗ trợ TLS 1.2). Mbed TLS phát hành theo giấy phép kép **Apache License 2.0** hoặc **GPL-2.0-or-later**; Gọt Chữ sử dụng theo **Apache License 2.0**. Toàn văn trong `third_party/mbedtls/LICENSE`.
- **CA Root Certificate Bundle** (nguồn https://curl.se/docs/caextract.html, trích xuất từ bộ chứng chỉ gốc của Mozilla; tệp `src/native/setup/resources/cacert.pem`): dùng để xác minh chứng chỉ máy chủ khi tải bản cập nhật bằng TLS nội bộ. Tệp này chịu giấy phép **Mozilla Public License 2.0** (https://mozilla.org/MPL/2.0/).
- Các thành phần trên chỉ nằm trong bộ cài (`Gotchu-Setup-*.exe`), không nằm trong add-in (`Gotchu.AddIn.*.dll`).

## Giấy phép

Toàn bộ dự án Gọt Chữ (mã nguồn, giao diện, kiểm thử, tài liệu, biểu tượng và nội dung skill) được phát hành theo **Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)**:

- Toàn văn: [`LICENSE`](LICENSE)
- Bản tóm tắt: https://creativecommons.org/licenses/by-nc/4.0/
- Mã pháp lý đầy đủ: https://creativecommons.org/licenses/by-nc/4.0/legalcode

Bạn được phép sao chép, chia sẻ và chỉnh sửa cho mục đích **phi thương mại**, với điều kiện ghi công tác giả, dẫn liên kết tới giấy phép và nêu rõ nếu đã sửa đổi. Giấy phép không cho phép sử dụng thương mại. Vì Gọt Chữ phỏng theo `viet-style` (CC BY-NC 4.0), toàn bộ dự án dùng chung giấy phép này để bảo đảm tuân thủ điều kiện của tác phẩm gốc. Nếu muốn dùng thương mại, cần liên hệ trước với tác giả `viet-style` (Sefxvn16) cho phần nội dung phỏng theo và với tác giả Gọt Chữ (Bé Sữa) cho phần còn lại.

## Ghi công bắt buộc khi chia sẻ lại

Khi chia sẻ hoặc chỉnh sửa Gọt Chữ, vui lòng giữ các dòng ghi công sau (có thể đặt ở README, trang giới thiệu hoặc tệp giấy phép):

> Gọt Chữ © 2026 Bé Sữa (BeSuaIT) — https://github.com/BeSuaIT/gotchu. Phỏng theo viet-style © 2026 Sefxvn16 — https://github.com/sefxvn16/viet-style. Phát hành theo CC BY-NC 4.0; đã sửa đổi.

## Thư viện trong add-in (3.3.0)

- **qrcodegen** — https://github.com/nayuki/QR-Code-generator (mã nguồn trong `third_party/qrcodegen/`): dùng để tạo mã QR cho nút **Chèn mã QR**. Phát hành theo **MIT License** (Copyright © Project Nayuki); toàn văn giấy phép có trong phần đầu các tệp `qrcodegen.hpp`/`qrcodegen.cpp`.
- **Bảng chuyển mã TCVN3 / VNI-Windows** trong `src/native/addin/legacy_tables.inc` được sinh từ bộ bảng mã tham chiếu của dự án VietUnicode / vietnameseConverter (dữ liệu bảng mã, không chứa mã nguồn).
