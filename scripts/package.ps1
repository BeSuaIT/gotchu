#requires -Version 5.1
<#
.SYNOPSIS
  Đóng gói bản phát hành Gọt Chữ cho Windows x64: dist\Gotchu-<version>-win-x64.zip
.DESCRIPTION
  Zip gồm: Gotchu.AddIn.dll, install.ps1, uninstall.ps1, HUONG-DAN.txt, LICENSE, NOTICE.md.
  Người dùng giải nén và chạy install.ps1 (không cần quyền Admin).
#>
param(
    [string]$Version = "1.0.0"
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

& (Join-Path $PSScriptRoot 'build.ps1')
if ($LASTEXITCODE -ne 0) { throw 'Build thất bại.' }

$dist = Join-Path $root 'dist'
$stage = Join-Path $dist 'package'
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

Copy-Item -LiteralPath (Join-Path $dist 'Gotchu.AddIn.dll') -Destination (Join-Path $stage 'Gotchu.AddIn.dll') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install.ps1') -Destination (Join-Path $stage 'install.ps1') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'uninstall.ps1') -Destination (Join-Path $stage 'uninstall.ps1') -Force
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination (Join-Path $stage 'LICENSE') -Force
Copy-Item -LiteralPath (Join-Path $root 'NOTICE.md') -Destination (Join-Path $stage 'NOTICE.md') -Force

$guide = @"
GỌT CHỮ $Version — COM ADD-IN CHO MICROSOFT WORD (WINDOWS X64)
============================================================

Yêu cầu: Microsoft Word desktop 64-bit (Microsoft 365 / Word 2019/2021) trên Windows,
và .NET Framework 4.8 (có sẵn trên Windows 10/11).

CÀI ĐẶT (không cần quyền Admin)
1. Giải nén toàn bộ tệp vào một thư mục, ví dụ C:\Gotchu.
2. Mở PowerShell tại thư mục đó và chạy:

   powershell -ExecutionPolicy Bypass -File .\install.ps1

3. Đóng hẳn Word nếu đang mở, rồi mở lại Word.
4. Trên tab Home sẽ có nhóm "Gọt Chữ" (Gọt nhanh / Chỉ vùng chọn / Tùy chọn…),
   và một tab ribbon "Gọt Chữ" với các nút: Gọt nhanh, Quy định chung,
   Hành chính (NĐ 30), APA 7, Tùy chọn & Xem trước, Quy tắc, Hướng dẫn, Báo lỗi.
5. Kiểm tra: File > Options > Add-ins > Manage: COM Add-ins > Go…
   sẽ thấy "Gọt Chữ" đã được tích.

GỠ CÀI ĐẶT
   powershell -ExecutionPolicy Bypass -File .\uninstall.ps1

LƯU Ý AN TOÀN
- Gọt Chữ sửa trực tiếp tài liệu đang mở. Hãy lưu bản sao (Ctrl+S) trước khi Gọt.
- Mỗi lần Gọt được gom vào một bước hoàn tác: nhấn Ctrl+Z để hoàn tác toàn bộ.
- Không xử lý footnote, endnote, hộp văn bản, shape, comment, tracked changes, header/footer.
- Không thu thập hay gửi dữ liệu tài liệu ra ngoài máy.

TÀI LIỆU & GIẤY PHÉP
- Quy tắc & giới hạn: https://github.com/BeSuaIT/gotchu/blob/main/docs/QUY-TAC.md
- Hướng dẫn đầy đủ: https://github.com/BeSuaIT/gotchu/blob/main/docs/CAI-DAT.md
- Gọt Chữ © 2026 Bé Sữa (BeSuaIT). Phỏng theo viet-style © 2026 Sefxvn16 (CC BY-NC 4.0).
  Toàn bộ phát hành theo CC BY-NC 4.0 (phi thương mại). Xem LICENSE và NOTICE.md.
"@
$utf8Bom = New-Object System.Text.UTF8Encoding($true)
[System.IO.File]::WriteAllText((Join-Path $stage 'HUONG-DAN.txt'), $guide, $utf8Bom)

$zipPath = Join-Path $dist "Gotchu-$Version-win-x64.zip"
if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zipPath -Force
Remove-Item -LiteralPath $stage -Recurse -Force

Write-Host ''
Write-Host "Đã đóng gói: $zipPath" -ForegroundColor Green
