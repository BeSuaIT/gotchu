# Chính sách bảo mật

## Phiên bản được hỗ trợ

| Phiên bản | Hỗ trợ bảo mật |
| --- | --- |
| 1.x | Có |

## Mô hình bảo mật

- Gọt Chữ là **trang tĩnh** (HTML/CSS/JS thuần) chạy trong task pane của Microsoft Word, được phục vụ bởi GitHub Pages. Không có máy chủ ứng dụng, cơ sở dữ liệu hay API backend của dự án.
- Add-in không thu thập, không lưu và không truyền nội dung tài liệu ra ngoài máy người dùng. Không có analytics, cookie hay mã theo dõi của bên thứ ba.
- Mã nguồn tải Office.js từ CDN chính thức của Microsoft (`appsforoffice.microsoft.com`). Không tải script từ nguồn khác.
- Manifest chỉ yêu cầu quyền `ReadWriteDocument` để đọc/ghi tài liệu đang mở.
- Gọt Chữ không dùng `eval`, không chèn dữ liệu tài liệu vào DOM bằng `innerHTML`; văn bản xem trước được gán bằng `textContent`.
- Toàn bộ quy tắc nằm trong mã nguồn công khai; bạn có thể tự build và host bản riêng.

## Rủi ro cần lưu ý

- **Thay đổi tài liệu là trực tiếp.** Hãy lưu bản sao trước khi áp dụng. `Ctrl+Z` không phải lúc nào cũng hoàn tác hết thay đổi thể thức (xem `docs/QUY-TAC.md` và `docs/CAI-DAT.md`).
- **GitHub Pages và CDN Microsoft** là dịch vụ bên thứ ba; nhật ký truy cập máy chủ của họ (địa chỉ IP, thời điểm tải trang) do họ quản lý theo chính sách của họ. Nội dung tài liệu Word không nằm trong các yêu cầu mạng đó.
- **Add-in tải từ manifest:** chỉ cài `manifest.xml` từ nguồn bạn tin cậy. Manifest trỏ tới tên miền nào thì Word tải mã từ tên miền đó.

## Báo cáo lỗ hổng

Nếu bạn phát hiện lỗ hổng bảo mật (ví dụ: khả năng làm lộ dữ liệu, thực thi mã ngoài ý muốn, lỗi gây hỏng tài liệu nghiêm trọng):

1. **Không** đăng công khai chi tiết khai thác hoặc dữ liệu nhạy cảm trong GitHub Issue.
2. Ưu tiên báo cáo riêng qua tab **Security → Report a vulnerability** (GitHub Security Advisories) của repo.
3. Nếu không dùng được kênh riêng, mở issue ngắn gọn chỉ nêu loại vấn đề và đề nghị liên hệ riêng; không kèm bước tái hiện chi tiết.

Vui lòng ghi rõ: phiên bản/commit, môi trường Word và hệ điều hành, mô tả tác động, các bước tái hiện tối thiểu (dùng tài liệu giả lập, đã ẩn thông tin nhạy cảm). Đây là dự án cá nhân mã nguồn mở, phản hồi được thực hiện trong khả năng tốt nhất, không có cam kết SLA.
