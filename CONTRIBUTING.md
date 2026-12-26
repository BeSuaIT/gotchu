# Đóng góp cho Gọt Chữ

Cảm ơn bạn quan tâm! Mọi đóng góp — báo lỗi, đề xuất quy tắc, sửa chính tả, cải thiện giao diện, thêm kiểm thử — đều được hoan nghênh.

## Trước khi bắt đầu

- Đọc [`docs/QUY-TAC.md`](docs/QUY-TAC.md) để nắm Gọt Chữ **tự động** làm gì và **cố ý không** làm gì.
- Kiểm tra [Issues](https://github.com/BeSuaIT/gotchu/issues) xem vấn đề đã được báo chưa.
- Không đăng thông tin cá nhân, bí mật công vụ hoặc văn bản nhạy cảm trong issue/PR. Dùng ví dụ giả lập.

## Báo lỗi

Dùng mẫu **Bug report** khi tạo issue. Ghi rõ:

- Hệ điều hành và phiên bản Word (ví dụ Word desktop Microsoft 365 trên Windows 11, Word trên web).
- Chuẩn đang chọn (Tự động / Quy định chung / Hành chính NĐ 30 / APA 7), phạm vi (toàn bộ / vùng chọn), các tùy chọn bật/tắt.
- Văn bản đầu vào **đã ẩn thông tin nhạy cảm** (đoạn ngắn), kết quả mong đợi và kết quả thực tế.
- Thông báo lỗi/toast (nếu có) và ảnh chụp màn hình đã che thông tin.

## Đề xuất quy tắc hoặc tính năng

Dùng mẫu **Feature request**. Với quy tắc mới hoặc sửa quy tắc, ghi rõ:

- Quy tắc thuộc chuẩn nào (Quy định chung Vxx, Nghị định 30 Hxx, APA 7).
- Nguồn: điều/khoản/phụ lục của Nghị định 30/2020/NĐ-CP, hướng dẫn chính thức của APA Style, hoặc quy định của trường/tạp chí (kèm liên kết).
- Ví dụ **trước → sau** (ít nhất 2–3 câu, gồm cả trường hợp tiếng Anh/trích dẫn nếu liên quan).
- Quy tắc có nên tự động hóa trong add-in không, hay chỉ nên hướng dẫn trong skill văn bản? Nguyên tắc: chỉ tự động hóa khi xác định được chắc chắn từ ký tự/dấu câu; việc cần ngữ cảnh (viết hoa tên riêng, bố cục bảng, nội dung trích dẫn) để cho skill/người dùng.

## Quy trình phát triển

```bash
npm install
npm test
npm run typecheck
npm run build
npm run demo       # xem thử ngoài Word tại http://127.0.0.1:4173/
```

- **Không thêm dependency runtime** nếu có thể viết bằng JavaScript thuần; dự án ưu tiên tĩnh, nhẹ, dễ kiểm toán.
- **Khi sửa quy tắc ký tự/dấu câu:** cập nhật đồng thời:
  1. `src/core/normalize.js`
  2. `tests/normalize.test.mjs` (thêm ca đúng, ca biên, ca idempotent)
  3. Bảng quy tắc trong `skill/SKILL.md`, `docs/QUY-TAC.md` và (nếu là APA) `skill/references/apa-7.md`.
- **Khi sửa thể thức:** cập nhật `src/core/format-plan.js`, `tests/format-plan.test.mjs`, `docs/QUY-TAC.md`, và tài liệu tương ứng trong `skill/references/`.
- **Khi sửa adapter Word:** giữ nguyên nguyên tắc an toàn (đọc trước – ghi sau, fail-closed, không đụng header/footer có nội dung, không tự thêm số trang nếu nhiều section) và ghi rõ hành vi Word API đã kiểm chứng.
- **Khi sửa giao diện:** kiểm tra ở chiều rộng 320–760 px, cả chế độ Word và chế độ demo; giữ chữ tiếng Việt rõ ràng, tương phản đủ, có `aria-live` cho kết quả/lỗi.
- **Commit message:** mô tả ngắn gọn ở thể mệnh lệnh hoặc Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`…), không bắt buộc.
- **Không** commit `node_modules/`, `dist/`, tệp cá nhân hoặc dữ liệu người dùng thật.

## Giấy phép đóng góp

Khi gửi pull request, bạn đồng ý đóng góp của mình được phát hành theo **CC BY-NC 4.0** như toàn bộ dự án. Nếu đóng góp chứa nội dung phỏng theo nguồn khác, hãy ghi rõ nguồn và giấy phép tương thích.

## Ghi công

Người đóng góp sẽ được ghi nhận trong lịch sử commit/PR và (nếu đóng góp đáng kể) trong `NOTICE.md` hoặc phần ghi công của bản phát hành.
