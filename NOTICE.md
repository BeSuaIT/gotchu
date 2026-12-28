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
