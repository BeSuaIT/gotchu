# Chính sách bảo mật

## Phiên bản được hỗ trợ

| Phiên bản | Hỗ trợ bảo mật |
| --- | --- |
| 1.x | Có |

## Mô hình bảo mật

- Gọt Chữ là **COM Add-in gốc cho Microsoft Word** (C# / .NET Framework 4.8, Windows x64), đóng gói trong một DLL duy nhất (`Gotchu.AddIn.dll`). Không có backend, không có API từ xa, không tải mã từ mạng khi chạy.
- Cài đặt theo từng người dùng: DLL được sao chép vào `%LOCALAPPDATA%\Gotchu\Gotchu.AddIn.dll`; đăng ký COM và COM Add-in chỉ ghi trong `HKCU` (không cần quyền Administrator, không sửa `HKLM`).
- Add-in không thu thập, không lưu và không truyền nội dung tài liệu ra ngoài máy. Không có analytics, cookie hay mã theo dõi của bên thứ ba.
- Không có kết nối mạng tự động. Chỉ khi người dùng bấm các nút **Quy tắc & giới hạn / Hướng dẫn cài đặt / Báo lỗi**, add-in mới mở URL GitHub tương ứng bằng trình duyệt mặc định.
- Log chẩn đoán `%LOCALAPPDATA%\Gotchu\addin.log` chỉ ghi thời điểm nạp/ngắt add-in và thông báo lỗi kỹ thuật; **không ghi văn bản tài liệu**. Log tự cắt khi vượt 128 KB.
- Không dùng `eval`, không nạp script động, không tải DLL phụ từ mạng.
- Toàn bộ mã nguồn công khai; bạn có thể tự build từ mã nguồn bằng `scripts\build.ps1` thay vì dùng gói có sẵn.

## Rủi ro cần lưu ý

- **Add-in sửa trực tiếp tài liệu đang mở.** Mỗi lần Gọt được gom vào một bước hoàn tác “Gọt Chữ” (`UndoRecord`), nhưng vẫn nên lưu bản sao trước khi xử lý tài liệu quan trọng.
- **Chỉ cài DLL từ nguồn tin cậy.** DLL COM Add-in chạy trong tiến trình Word với đầy đủ quyền của người dùng; một bản build bị sửa có thể đọc/ghi tài liệu và tệp mà người dùng có quyền truy cập. Đối chiếu mã nguồn hoặc tự build nếu không chắc.
- **Gói phát hành không được ký số code-signing** (trừ khi bạn tự ký bằng chứng chỉ của mình): Windows SmartScreen có thể cảnh báo khi tải zip/DLL từ Internet. Chỉ bỏ qua cảnh báo nếu bạn tin nguồn phát hành.
- **Office PIAs** chỉ là phụ thuộc lúc build; bản phát hành không phân phối lại DLL của Microsoft.

## Báo cáo lỗ hổng

Nếu bạn phát hiện lỗ hổng bảo mật (ví dụ: khả năng làm lộ dữ liệu, thực thi mã ngoài ý muốn, lỗi gây hỏng tài liệu nghiêm trọng):

1. **Không** đăng công khai chi tiết khai thác hoặc dữ liệu nhạy cảm trong GitHub Issue.
2. Ưu tiên báo cáo riêng qua tab **Security → Report a vulnerability** (GitHub Security Advisories) của repo.
3. Nếu không dùng được kênh riêng, mở issue ngắn gọn chỉ nêu loại vấn đề và đề nghị liên hệ riêng; không kèm bước tái hiện chi tiết.

Vui lòng ghi rõ: phiên bản/commit, môi trường Word và hệ điều hành, mô tả tác động, các bước tái hiện tối thiểu (dùng tài liệu giả lập, đã ẩn thông tin nhạy cảm). Đây là dự án cá nhân mã nguồn mở, phản hồi được thực hiện trong khả năng tốt nhất, không có cam kết SLA.
