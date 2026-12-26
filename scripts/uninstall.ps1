#requires -Version 5.1
<#
.SYNOPSIS
  Gỡ Gọt Chữ khỏi Word và (tuỳ chọn) xoá tệp đã cài trong %LOCALAPPDATA%\Gotchu.
#>
param(
    [switch]$KeepFiles
)

$ErrorActionPreference = 'Stop'
$clsid = '{0F317010-C158-4190-AF30-F3203BD84317}'
$progId = 'Gotchu.WordAddIn'

$paths = @(
    "HKCU:\Software\Microsoft\Office\Word\Addins\$progId",
    "HKCU:\Software\Classes\$progId",
    "HKCU:\Software\Classes\CLSID\$clsid",
    "HKCU:\Software\BeSuaIT\Gotchu"
)
foreach ($path in $paths) {
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Recurse -Force
        Write-Host "Đã xoá khoá registry: $path"
    }
}

if (-not $KeepFiles) {
    $installDir = Join-Path $env:LOCALAPPDATA 'Gotchu'
    if (Test-Path -LiteralPath $installDir) {
        Remove-Item -LiteralPath $installDir -Recurse -Force
        Write-Host "Đã xoá thư mục: $installDir"
    }
} else {
    Write-Host 'Giữ nguyên tệp trong %LOCALAPPDATA%\Gotchu (do dùng -KeepFiles).'
}

Write-Host ''
Write-Host 'Đã gỡ Gọt Chữ. Hãy đóng hẳn Word và mở lại để thay đổi có hiệu lực.' -ForegroundColor Green
