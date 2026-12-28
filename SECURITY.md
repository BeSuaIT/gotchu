# Chính sách bảo mật

## Phiên bản được hỗ trợ

| Phiên bản | Hỗ trợ bảo mật |
| --- | --- |
| 2.x | Có |

## Mô hình bảo mật

- Gọt Chữ gồm **COM Add-in native cho Microsoft Word** (C++ / Win32 COM, không dùng .NET) — một DLL cho Word 32-bit (`Gotchu.AddIn.x86.dll`) và một DLL cho Word 64-bit (`Gotchu.AddIn.x64.dll`) — cùng **bộ cài native một tệp** (`Gotchu-Setup-<version>.exe`, nhúng sẵn cả hai DLL). Không có backend, không có API từ xa; add-in không tải mã từ mạng khi chạy.
- Cài đặt theo từng người dùng: DLL được sao chép vào `%LOCALAPPDATA%\Gotchu\`; đăng ký COM và COM Add-in chỉ ghi trong `HKCU` (cả view 64-bit và 32-bit trên Windows 64-bit), không cần quyền Administrator, không sửa `HKLM`.
- Add-in không thu thập, không lưu và không truyền nội dung tài liệu ra ngoài máy. Không có analytics, cookie hay mã theo dõi của bên thứ ba.
- Add-in không tự kết nối mạng. Chỉ khi người dùng bấm các nút **Quy tắc & giới hạn / Hướng dẫn cài đặt / Báo lỗi**, add-in mới mở URL GitHub tương ứng bằng trình duyệt mặc định.
- **Bộ cài** kết nối mạng khi mở (và khi bấm **Kiểm tra cập nhật**) để đọc `https://api.github.com/repos/BeSuaIT/gotchu/releases/latest` (hoặc URL trong biến môi trường `GOTCHU_UPDATE_FEED`). Bộ cài thử bằng WinHTTP (TLS 1.2); nếu Windows cũ không hỗ trợ TLS 1.2 hoặc WinHTTP lỗi, bộ cài tự động thử lại bằng **TLS nội bộ (mbedTLS 2.28.8 nhúng sẵn + bộ chứng chỉ CA gốc Mozilla nhúng sẵn)**, chỉ dùng TLS 1.2 và xác minh chứng chỉ + hostname. Nếu có bản mới, bộ cài tải `Gotchu-Setup-<version>.exe` và tệp `.sha256` đi kèm từ bản phát hành; nếu có `.sha256`, tệp tải về phải khớp SHA-256 (kiểm tra bằng Windows CNG/BCrypt) trước khi được mở. Bộ cài không gửi dữ liệu người dùng hay nội dung tài liệu.
- Khi tự cập nhật, bộ cài sao chép chính nó thành một helper tạm trong `%TEMP%\Gotchu\`, chờ tiến trình cũ thoát, xóa bộ cài cũ, mở bộ cài mới và tự xóa bằng một batch ẩn. Helper chỉ chứa các lệnh tệp cục bộ này, không tải gì thêm từ mạng.
- Log chẩn đoán `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi thời điểm nạp/ngắt add-in và thông báo lỗi kỹ thuật; **không ghi văn bản tài liệu**. Log tự cắt khi vượt 128 KB.
- `%LOCALAPPDATA%\Gotchu\protected-terms.txt` chỉ lưu danh sách từ/cụm do chính người dùng nhập vào **Từ điển bảo vệ** (và ghi chú `#` nếu tự thêm khi sửa tệp); không chứa nội dung tài liệu, không được gửi đi đâu, bị xoá khi gỡ cài đặt.
- `%LOCALAPPDATA%\Gotchu\presets.txt` chỉ lưu thiết lập mặc định và các preset do người dùng đặt tên (chuẩn, phạm vi, bật/tắt quy tắc — không chứa nội dung tài liệu); chỉ nằm trên máy, bị xoá khi gỡ cài đặt.
- Bản xem trước (RichEdit tô màu) và danh sách **Chi tiết thay đổi** chỉ đọc dữ liệu từ tài liệu đang mở ngay trong tiến trình Word, không ghi ra đĩa. Nút **Sao chép báo cáo** chỉ ghi vào clipboard khi người dùng bấm, dưới dạng văn bản thuần (`CF_UNICODETEXT`) do chính người dùng chủ động sao chép; add-in không tự đọc clipboard.
- Không dùng `eval`, không nạp script động, không tải DLL phụ từ mạng. Bộ cài và add-in là binary native liên kết static CRT (`/MT`), không phụ thuộc .NET Framework hay VC++ Runtime.
- Toàn bộ mã nguồn công khai; bạn có thể tự build từ mã nguồn bằng `scripts\build.ps1` / `scripts\build-setup.ps1` thay vì dùng gói có sẵn.

## Rủi ro cần lưu ý

- **Add-in sửa trực tiếp tài liệu đang mở.** Trên Word 2010 trở lên, mỗi lần Gọt được gom vào một bước hoàn tác “Gọt Chữ” (`UndoRecord`), nhưng vẫn nên lưu bản sao trước khi xử lý tài liệu quan trọng. Trên Word 2007 (không có `UndoRecord`), thay đổi không được gom thành một bước hoàn tác duy nhất.
- **Chỉ cài DLL/bộ cài từ nguồn tin cậy.** DLL COM Add-in chạy trong tiến trình Word với đầy đủ quyền của người dùng; một bản build bị sửa có thể đọc/ghi tài liệu và tệp mà người dùng có quyền truy cập. Đối chiếu mã nguồn hoặc tự build nếu không chắc.
- **Bộ cài và DLL không được ký số code-signing** (trừ khi bạn tự ký bằng chứng chỉ của mình): Windows SmartScreen có thể cảnh báo khi chạy `Gotchu-Setup-<version>.exe`. Chỉ bỏ qua cảnh báo nếu bạn tin nguồn phát hành; có thể đối chiếu SHA-256 với tệp `.sha256` trong Releases.
- **Tự cập nhật tin cậy HTTPS tới GitHub** (hoặc feed do bạn đặt trong `GOTCHU_UPDATE_FEED`): nếu biến môi trường `GOTCHU_UPDATE_FEED` bị đặt bởi tiến trình khác, bộ cài sẽ kiểm tra và tải bộ cài từ URL đó. Chỉ đặt biến này khi bạn chủ động thử nghiệm với feed tin cậy. Bản phát hành nên có `.sha256` để bộ cài xác minh tệp tải về.
- **Windows 7/8 cũ:** WinHTTP của Windows 7 có thể thiếu TLS 1.2 (thường có sau Windows Update / KB3140245). Khi WinHTTP lỗi ở tầng TLS/kết nối, bộ cài tự chuyển sang **TLS nội bộ (mbedTLS 2.28.8 + bộ CA gốc Mozilla nhúng sẵn)** nên tự cập nhật vẫn hoạt động; nếu cả hai đều lỗi, bộ cài bỏ qua kiểm tra cập nhật và vẫn cài/gỡ bình thường. Đồng hồ hệ thống trên máy cũ cần đúng để xác minh chứng chỉ.

## Báo cáo lỗ hổng

Nếu bạn phát hiện lỗ hổng bảo mật (ví dụ: khả năng làm lộ dữ liệu, thực thi mã ngoài ý muốn, lỗi gây hỏng tài liệu nghiêm trọng):

1. **Không** đăng công khai chi tiết khai thác hoặc dữ liệu nhạy cảm trong GitHub Issue.
2. Ưu tiên báo cáo riêng qua tab **Security → Report a vulnerability** (GitHub Security Advisories) của repo.
3. Nếu không dùng được kênh riêng, mở issue ngắn gọn chỉ nêu loại vấn đề và đề nghị liên hệ riêng; không kèm bước tái hiện chi tiết.

Vui lòng ghi rõ: phiên bản/commit, môi trường Word và hệ điều hành, mô tả tác động, các bước tái hiện tối thiểu (dùng tài liệu giả lập, đã ẩn thông tin nhạy cảm). Đây là dự án cá nhân mã nguồn mở, phản hồi được thực hiện trong khả năng tốt nhất, không có cam kết SLA.
