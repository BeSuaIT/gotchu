#requires -Version 5.1
<#
.SYNOPSIS
  Gỡ Gọt Chữ khỏi Word (cả Office 32-bit và 64-bit) và (tuỳ chọn) xoá tệp đã cài trong %LOCALAPPDATA%\Gotchu.
#>
param(
    [switch]$KeepFiles
)

$ErrorActionPreference = 'Stop'
$clsid = '{0F317010-C158-4190-AF30-F3203BD84317}'
$progId = 'Gotchu.WordAddIn'

function Remove-ViewRegistration {
    param([Microsoft.Win32.RegistryView]$view)
    $base = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::CurrentUser, $view)
    try {
        foreach ($sub in @("Software\Microsoft\Office\Word\Addins\$progId", "Software\Classes\$progId", "Software\Classes\CLSID\$clsid")) {
            try { $base.DeleteSubKeyTree($sub, $false) } catch { }
        }
    } finally {
        $base.Close()
    }
}

if ([Environment]::Is64BitOperatingSystem) {
    Remove-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry64)
    Remove-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry32)
} else {
    Remove-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry32)
}
try {
    [Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree('Software\BeSuaIT\Gotchu', $false)
} catch { }
Write-Host 'Đã xoá đăng ký COM + COM Add-in (32-bit và 64-bit) khỏi HKCU.'

if (-not $KeepFiles) {
    $installDir = Join-Path $env:LOCALAPPDATA 'Gotchu'
    if (Test-Path -LiteralPath $installDir) {
        try {
            Remove-Item -LiteralPath $installDir -Recurse -Force
            Write-Host "Đã xoá thư mục: $installDir"
        } catch {
            Write-Warning "Không xoá được toàn bộ $installDir (có thể Word đang mở). Hãy đóng hẳn Word rồi xoá lại."
        }
    }
} else {
    Write-Host 'Giữ nguyên tệp trong %LOCALAPPDATA%\Gotchu (do dùng -KeepFiles).'
}

Write-Host ''
Write-Host 'Đã gỡ Gọt Chữ. Hãy đóng hẳn Word và mở lại để thay đổi có hiệu lực.' -ForegroundColor Green
