#requires -Version 5.1
<#
.SYNOPSIS
  Cài Gọt Chữ (native COM Add-in, không cần .NET) cho Microsoft Word 32-bit và 64-bit.
.DESCRIPTION
  - Sao chép Gotchu.AddIn.x86.dll và Gotchu.AddIn.x64.dll vào %LOCALAPPDATA%\Gotchu\
  - Đăng ký COM cho cả Office 64-bit (registry view 64) và Office 32-bit (registry view 32 / WOW6432Node)
  - Đăng ký add-in trong HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn (cả hai view)
  Không cần quyền Administrator. Đây là cách cài dự phòng; bộ cài Gotchu-Setup-*.exe là cách khuyên dùng.
.PARAMETER DllDir
  Thư mục chứa Gotchu.AddIn.x86.dll và Gotchu.AddIn.x64.dll (mặc định: dist\ rồi tới thư mục script).
.PARAMETER Language
  Ngôn ngữ giao diện add-in: vi hoặc en (bỏ trống để add-in tự theo ngôn ngữ Windows).
#>
param(
    [string]$DllDir = "",
    [ValidateSet("", "vi", "en")]
    [string]$Language = ""
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$versionHeader = Join-Path $root 'src\native\version.h'
$version3 = '2.0.0'
if (Test-Path -LiteralPath $versionHeader) {
    $text = Get-Content -LiteralPath $versionHeader -Raw -Encoding UTF8
    if ($text -match 'GOTCHU_VERSION_STRING\s+"([^"]+)"') { $version3 = $Matches[1] }
}

if ([string]::IsNullOrWhiteSpace($DllDir)) {
    $candidates = @((Join-Path $root 'dist'), $PSScriptRoot)
    $DllDir = $candidates | Where-Object { Test-Path -LiteralPath (Join-Path $_ 'Gotchu.AddIn.x86.dll') } | Select-Object -First 1
    if (-not $DllDir) { $DllDir = $candidates[0] }
} elseif (-not [System.IO.Path]::IsPathRooted($DllDir)) {
    $DllDir = Join-Path $root $DllDir
}
$srcX86 = Join-Path $DllDir 'Gotchu.AddIn.x86.dll'
$srcX64 = Join-Path $DllDir 'Gotchu.AddIn.x64.dll'
if (-not (Test-Path -LiteralPath $srcX86)) { throw "Không tìm thấy $srcX86. Hãy chạy scripts\build.ps1 trước hoặc giải nén đầy đủ gói phát hành." }
if ([Environment]::Is64BitOperatingSystem -and -not (Test-Path -LiteralPath $srcX64)) { throw "Không tìm thấy $srcX64." }

$clsid = '{0F317010-C158-4190-AF30-F3203BD84317}'
$progId = 'Gotchu.WordAddIn'
$installDir = Join-Path $env:LOCALAPPDATA 'Gotchu'
$targetX86 = Join-Path $installDir 'Gotchu.AddIn.x86.dll'
$targetX64 = Join-Path $installDir 'Gotchu.AddIn.x64.dll'
New-Item -ItemType Directory -Force -Path $installDir | Out-Null

$wordRunning = @(Get-Process -Name WINWORD -ErrorAction SilentlyContinue).Count -gt 0
if ($wordRunning) {
    Write-Warning 'Microsoft Word đang mở. Hãy đóng hẳn Word rồi mở lại sau khi cài để nạp add-in.'
}

try {
    Copy-Item -LiteralPath $srcX86 -Destination $targetX86 -Force
    if ([Environment]::Is64BitOperatingSystem) { Copy-Item -LiteralPath $srcX64 -Destination $targetX64 -Force }
} catch {
    throw "Không sao chép được DLL (có thể Word đang mở và giữ tệp cũ). Hãy đóng hẳn Word rồi chạy lại. Chi tiết: $($_.Exception.Message)"
}
try { Unblock-File -LiteralPath $targetX86 -ErrorAction SilentlyContinue } catch { }
try { if (Test-Path -LiteralPath $targetX64) { Unblock-File -LiteralPath $targetX64 -ErrorAction SilentlyContinue } } catch { }

function Set-ViewRegistration {
    param([Microsoft.Win32.RegistryView]$view, [string]$dllPath)
    $base = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::CurrentUser, $view)
    try {
        $inproc = $base.CreateSubKey("Software\Classes\CLSID\$clsid\InprocServer32")
        $inproc.SetValue('', $dllPath)
        $inproc.SetValue('ThreadingModel', 'Both')
        $inproc.Close()

        $prog = $base.CreateSubKey("Software\Classes\$progId")
        $prog.SetValue('', $clsid)
        $prog.Close()
        $progClsid = $base.CreateSubKey("Software\Classes\$progId\CLSID")
        $progClsid.SetValue('', $clsid)
        $progClsid.Close()

        $addin = $base.CreateSubKey("Software\Microsoft\Office\Word\Addins\$progId")
        $addin.SetValue('FriendlyName', 'Gọt Chữ')
        $addin.SetValue('Description', 'Chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt theo Quy định chung, Nghị định 30/2020/NĐ-CP và APA 7.')
        $addin.SetValue('LoadBehavior', 3, [Microsoft.Win32.RegistryValueKind]::DWord)
        $addin.SetValue('CommandLineSafe', 0, [Microsoft.Win32.RegistryValueKind]::DWord)
        $addin.Close()
    } finally {
        $base.Close()
    }
}

if ([Environment]::Is64BitOperatingSystem) {
    Set-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry64) -dllPath $targetX64
    Set-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry32) -dllPath $targetX86
} else {
    Set-ViewRegistration -view ([Microsoft.Win32.RegistryView]::Registry32) -dllPath $targetX86
}

$settingsKey = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey('Software\BeSuaIT\Gotchu')
$settingsKey.SetValue('InstalledVersion', $version3)
if ($Language -ne '') { $settingsKey.SetValue('Language', $Language) }
$settingsKey.Close()

Write-Host ''
Write-Host 'Đã cài Gọt Chữ cho Microsoft Word (hỗ trợ Word 32-bit và 64-bit).' -ForegroundColor Green
Write-Host "  DLL 64-bit: $targetX64"
Write-Host "  DLL 32-bit: $targetX86"
Write-Host "  Add-in:     HKCU\Software\Microsoft\Office\Word\Addins\$progId (LoadBehavior = 3)"
Write-Host ''
Write-Host 'Bước tiếp theo:'
Write-Host '  1. Đóng hẳn Word nếu đang mở, rồi mở lại Word.'
Write-Host '  2. Tab Home sẽ có nhóm “Gọt Chữ” (Gọt nhanh / Chỉ vùng chọn / Tùy chọn…) và tab ribbon “Gọt Chữ”.'
Write-Host '  3. Kiểm tra trong File → Options → Add-ins → Manage: COM Add-ins → Go…: “Gọt Chữ” đã được tích.'
Write-Host ''
Write-Host 'Gỡ cài đặt: powershell -ExecutionPolicy Bypass -File scripts\uninstall.ps1'
