#requires -Version 5.1
<#
.SYNOPSIS
  Đóng gói bản phát hành Gọt Chữ cho Windows (Word 32-bit & 64-bit).
.DESCRIPTION
  Tạo:
    dist\Gotchu-Setup-<version>.exe          (bộ cài native một tệp, tự kiểm tra cập nhật)
    dist\Gotchu-Setup-<version>.exe.sha256   (mã kiểm tra SHA-256 để bộ cài tự xác minh khi cập nhật)
    dist\Gotchu-<version>-win.zip            (bộ cài + DLL 32/64-bit + installer dự phòng + giấy phép + hướng dẫn)
  Đính cả 3 tệp lên GitHub Release (tag v<version>).
#>
param(
    [string]$Version = ""
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$headerText = Get-Content -LiteralPath (Join-Path $root 'src\native\version.h') -Raw -Encoding UTF8
if ([string]::IsNullOrWhiteSpace($Version)) {
    if ($headerText -match 'GOTCHU_VERSION_STRING\s+"([^"]+)"') { $Version = $Matches[1] }
    else { throw 'Không đọc được phiên bản từ src\native\version.h.' }
}

$dist = Join-Path $root 'dist'
& (Join-Path $PSScriptRoot 'build-setup.ps1') -Version $Version

$setupExe = Join-Path $dist "Gotchu-Setup-$Version.exe"
$setupSha = "$setupExe.sha256"
foreach ($required in @($setupExe, $setupSha, (Join-Path $dist 'Gotchu.AddIn.x86.dll'), (Join-Path $dist 'Gotchu.AddIn.x64.dll'))) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Không tìm thấy $required" }
}

$stage = Join-Path $dist 'package'
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

foreach ($file in @($setupExe, $setupSha, (Join-Path $dist 'Gotchu.AddIn.x86.dll'), (Join-Path $dist 'Gotchu.AddIn.x64.dll'),
                    (Join-Path $PSScriptRoot 'install.ps1'), (Join-Path $PSScriptRoot 'uninstall.ps1'),
                    (Join-Path $root 'LICENSE'), (Join-Path $root 'NOTICE.md'))) {
    Copy-Item -LiteralPath $file -Destination (Join-Path $stage (Split-Path $file -Leaf)) -Force
}

$guide = @"
GỌT CHỮ $Version — BỘ CÀI CHO MICROSOFT WORD (WINDOWS X86/X64)
================================================================

CÁCH CÀI (KHUYÊN DÙNG)
1. Chạy:  Gotchu-Setup-$Version.exe
2. Chọn ngôn ngữ giao diện (Tiếng Việt / English) ở góc trên bên phải.
3. Bấm "Cài đặt". Không cần quyền Administrator.
4. Mở Microsoft Word: nhóm "Gọt Chữ" nằm trên tab Home và có thêm tab ribbon "Gọt Chữ".

BỘ CÀI TỰ KIỂM TRA CẬP NHẬT
- Khi mở, bộ cài kiểm tra bản phát hành mới nhất trên GitHub.
- Nếu có bản mới: thông báo, tải ngầm bộ cài mới vào cùng thư mục, tự đóng,
  tự xóa bản cũ và tự mở bộ cài mới lên. Có thể bấm "Kiểm tra cập nhật" để kiểm tra thủ công.

YÊU CẦU
- Windows 7 SP1 trở lên (32-bit hoặc 64-bit); Windows 10/11 được khuyến nghị.
- Microsoft Word desktop 2007, 2010, 2013, 2016, 2019, 2021 hoặc Microsoft 365 (32-bit hoặc 64-bit).
- KHÔNG cần .NET Framework, KHÔNG cần Visual C++ Runtime. Bộ cài và add-in là ứng dụng native.
- Không hỗ trợ Word trên web hay Word cho Mac.
- Trên Windows 7/8 cũ, bộ cài tự chuyển sang TLS nội bộ khi WinHTTP thiếu TLS 1.2 (không cần cài KB3140245).

GỠ CÀI ĐẶT
- Mở lại bộ cài và bấm "Gỡ cài đặt" (hoặc chạy uninstall.ps1).

CÀI BẰNG SCRIPT (DỰ PHÒNG — cần Windows PowerShell 5.1)
- Giải nén tệp zip, mở PowerShell tại thư mục vừa giải nén và chạy:
  powershell -ExecutionPolicy Bypass -File .\install.ps1
- Gỡ bằng script: powershell -ExecutionPolicy Bypass -File .\uninstall.ps1

LƯU Ý AN TOÀN
- Gọt Chữ sửa trực tiếp tài liệu đang mở. Hãy lưu bản sao (Ctrl+S) trước khi Gọt.
- Mỗi lần Gọt được gom vào một bước hoàn tác: Ctrl+Z trả lại toàn bộ (trên Word 2010 trở lên;
  Word 2007 không có UndoRecord nên cần kiểm tra kỹ trước khi Gọt).
- Bật nút "Theo dõi thay đổi" trên tab Gọt Chữ để ghi thay đổi thành revision của Word;
  duyệt Accept/Reject trong thẻ Review trước khi Gọt tiếp.
- Thêm từ/cụm cần giữ nguyên vào "Từ điển bảo vệ" trong Tùy chọn & Xem trước; tô nền vàng
  hoặc đặt bookmark gotchu_skip cho đoạn muốn bỏ qua hoàn toàn (không sửa ký tự lẫn thể thức).
- Trong Tùy chọn & Xem trước: dùng thanh PRESET để nạp preset mẫu (Văn bản cơ quan, Tiểu luận APA),
  "Lưu thành preset…" / "Lưu làm mặc định" / "Khôi phục mặc định"; menu "Áp dụng preset" trên tab
  Gọt Chữ giúp Gọt ngay theo mặc định hoặc preset đã lưu.
- Bấm "Xem trước" để xem chỗ sửa ngay trong văn bản (đỏ gạch ngang = bỏ, xanh = thêm), mở tab
  "Chi tiết thay đổi" để xem từng thay đổi Trước → Sau theo đoạn và quy tắc, và bấm "Sao chép báo cáo"
  để chép báo cáo xem trước vào clipboard. Từ điển bảo vệ nằm ở tab cùng tên.
- Tab "Quy tắc thêm" có 5 quy tắc tùy chọn (mặc định TẮT): V06 bỏ khoảng trắng thừa, V07 dấu ba chấm
  (...) → …, V08 thống nhất gạch đầu dòng •, ▪, + thành -, V09 vị trí dấu thanh kiểu cũ (hoà, thuỷ, khoẻ)
  / kiểu mới (hòa, thủy, khỏe), V10 ngày tháng NĐ 30 (ngày 5 tháng 1 năm 2026 → ngày 05 tháng 01 năm 2026).
  Chỉ bật khi bạn thực sự muốn; quy tắc đang bật được lưu cùng preset/mặc định.
- Vùng mở rộng: khi "Sửa ký tự & dấu câu" bật, Gọt Chữ sửa cả ký tự/dấu câu trong footnote, endnote và
  hộp chữ/hình khối (kể cả text box trong nhóm) — chỉ sửa ký tự, không áp thể thức. Với header/footer đã có
  nội dung, bật ô "Sửa chữ trong đầu/chân trang có sẵn" (mặc định tắt) để chỉ sửa chữ, giữ nguyên bố cục.
  Khi chọn "Chỉ vùng chọn" thì chỉ xử lý đoạn được chọn trong bài chính.
- Gọt hàng loạt: nút "Gọt hàng loạt…" trên tab Gọt Chữ cho phép chọn nhiều tệp .docx hoặc cả thư mục
  (tùy chọn gồm thư mục con), chọn chuẩn/quy tắc rồi Gọt và lưu bản sao cạnh tệp gốc (hậu tố -gotchu) hoặc
  ghi đè có xác nhận; có báo cáo từng tệp. Tệp không có thay đổi được bỏ qua (không tạo bản sao/không ghi đè).
  Chỉ xử lý tệp .docx; tệp đang mở trong Word, tệp chỉ đọc (khi ghi đè) hoặc tệp hỏng sẽ báo lỗi riêng.
- Thể thức riêng: tab "Thể thức riêng" trong Tùy chọn & Xem trước cho phép tự định nghĩa khổ giấy (A4/A5/Letter/Legal
  hoặc kích thước cm, kể cả khổ ngang), lề trên/dưới/trái/phải, khoảng cách đầu/chân trang, phông chữ, cỡ chữ,
  giãn dòng (lần), thụt đầu dòng (cm; âm = thụt treo), canh lề, khoảng cách trước/sau đoạn, vị trí số trang
  (đầu/chân trang: trái/giữa/phải hoặc không đánh số) và ẩn số trang ở trang đầu. Chọn "Thể thức riêng (tùy chỉnh)"
  ở mục chuẩn hoặc sửa bất kỳ ô nào trong tab; dùng chung quy tắc ký tự của Quy định chung (V01-V05) và quy tắc thêm.
  Chỉnh xong bấm "Lưu thành preset..." để tạo nhiều preset riêng (vd. "Đại học X", "Cơ quan Y") hoặc "Lưu làm mặc định";
  chọn lại preset ở thanh PRESET / menu "Áp dụng preset" để Gọt ngay (kể cả Gọt nhanh và Gọt hàng loạt với thể thức hiện tại).
  Đoạn đã canh giữa được giữ canh giữa, không thụt đầu dòng; đoạn trong bảng/đoạn bỏ qua không bị áp thể thức.
- Trợ lý APA 7 (nút "Trợ lý APA 7…" trên tab Gọt Chữ): (1) tạo trang bìa APA 7 sinh viên từ biểu mẫu (tiêu đề, tác giả,
  đơn vị, môn học, giảng viên, ngày) — chèn vào đầu tài liệu, Times New Roman 12 canh giữa giãn dòng đôi, tiêu đề in đậm,
  ngắt trang trước nội dung cũ, đặt A4/lề 2,54 cm và số trang góc trên phải; (2) gợi ý các dòng tiêu đề (in đậm/nghiêng/canh
  giữa, in hoa, đánh số 1., 1.1... hoặc từ khóa) để chọn cấp và gán Heading 1–5 theo APA (Times New Roman 12, đen, giãn
  dòng đôi; Cấp 1 canh giữa đậm; Cấp 2 trái đậm; Cấp 3 trái đậm nghiêng; Cấp 4/5 thụt 1,27 cm, kết thúc bằng dấu chấm);
  (3) kiểm tra danh mục tham khảo: thứ tự ABC (bỏ dấu tiếng Việt) và đối chiếu trích dẫn trong bài ↔ danh mục (thiếu, sai
  năm, không được trích dẫn) — CHỈ BÁO CÁO, KHÔNG sửa nội dung, có nút Sao chép báo cáo. Ctrl+Z hoàn tác trang bìa/Heading.
- Không thu thập hay gửi dữ liệu tài liệu ra ngoài máy.
- Bộ cài không ký số code-signing: Windows SmartScreen có thể hỏi; chỉ chạy tệp từ nguồn bạn tin cậy.

TÀI LIỆU & GIẤY PHÉP
- Quy tắc & giới hạn: https://github.com/BeSuaIT/gotchu/blob/main/docs/QUY-TAC.md
- Hướng dẫn đầy đủ:  https://github.com/BeSuaIT/gotchu/blob/main/docs/CAI-DAT.md
- Gọt Chữ © 2026 Bé Sữa (BeSuaIT). Phỏng theo viet-style © 2026 Sefxvn16 (CC BY-NC 4.0).
  Toàn bộ phát hành theo CC BY-NC 4.0 (phi thương mại). Xem LICENSE và NOTICE.md.
"@
$utf8Bom = New-Object System.Text.UTF8Encoding($true)
[System.IO.File]::WriteAllText((Join-Path $stage 'HUONG-DAN.txt'), $guide, $utf8Bom)

$zipPath = Join-Path $dist "Gotchu-$Version-win.zip"
if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zipPath -Force
Remove-Item -LiteralPath $stage -Recurse -Force

Write-Host ''
Write-Host 'Đã đóng gói bản phát hành:' -ForegroundColor Green
Write-Host "  - $setupExe"
Write-Host "  - $setupSha"
Write-Host "  - $zipPath"
Write-Host ''
Write-Host ("Bước tiếp theo: tạo GitHub Release tag v{0}, đính kèm Gotchu-Setup-{0}.exe, tệp .sha256 và tệp zip." -f $Version)
