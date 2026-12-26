#requires -Version 5.1
<#
.SYNOPSIS
  Cài Gọt Chữ như COM Add-in cho Microsoft Word (theo từng người dùng, không cần quyền Admin).
.DESCRIPTION
  - Sao chép Gotchu.AddIn.dll vào %LOCALAPPDATA%\Gotchu\
  - Đăng ký COM nhớ (mscoree.dll / .NET Framework 4.x, CodeBase trỏ tới DLL đã sao chép)
  - Đăng ký add-in trong HKCU\Software\Microsoft\Office\Word\Addins\Gotchu.WordAddIn
  Sau khi cài: mở Word → ribbon có tab/nhóm “Gọt Chữ”; Word Options → Add-ins → COM Add-ins sẽ thấy “Gọt Chữ”.
.PARAMETER DllPath
  Đường dẫn tới Gotchu.AddIn.dll (mặc định: dist\Gotchu.AddIn.dll).
#>
param(
    [string]$DllPath = "",
    [ValidateSet("", "vi", "en")]
    [string]$Language = ""
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sharedInfoPath = Join-Path $root 'src\SharedInfo.cs'
$version4 = '1.0.0.0'
$version3 = '1.0.0'
if (Test-Path -LiteralPath $sharedInfoPath) {
    $sharedInfo = Get-Content -LiteralPath $sharedInfoPath -Raw -Encoding UTF8
    if ($sharedInfo -match 'AssemblyVersion\("([^"]+)"\)') { $version4 = $Matches[1] }
    if ($sharedInfo -match 'AssemblyInformationalVersion\("([^"]+)"\)') { $version3 = $Matches[1] }
}
if ([string]::IsNullOrWhiteSpace($DllPath)) {
    $candidates = @(
        (Join-Path $root 'dist\Gotchu.AddIn.dll'),
        (Join-Path $PSScriptRoot 'Gotchu.AddIn.dll')
    )
    $DllPath = $candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $DllPath) { $DllPath = $candidates[0] }
} elseif (-not [System.IO.Path]::IsPathRooted($DllPath)) {
    $DllPath = Join-Path $root $DllPath
}
if (-not (Test-Path -LiteralPath $DllPath)) {
    throw "Không tìm thấy $DllPath. Hãy chạy scripts\build.ps1 trước."
}
$sourceDll = (Resolve-Path -LiteralPath $DllPath).Path
if (-not (Test-Path -LiteralPath $sharedInfoPath)) {
    # Khi chạy từ gói zip phát hành (không có mã nguồn), đọc phiên bản từ chính DLL.
    try {
        $fileVersion = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($sourceDll).FileVersion
        if ($fileVersion -match '^(\d+)\.(\d+)\.(\d+)\.(\d+)$') {
            $version4 = $Matches[0]
            $version3 = "$($Matches[1]).$($Matches[2]).$($Matches[3])"
        }
    } catch { }
}

function Get-OfficePlatform {
    foreach ($key in @(
        'HKLM:\SOFTWARE\Microsoft\Office\ClickToRun\Configuration',
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Office\ClickToRun\Configuration'
    )) {
        try {
            $value = (Get-ItemProperty -Path $key -ErrorAction Stop).Platform
            if ($value) { return [string]$value }
        } catch { }
    }
    $winword64 = Join-Path $env:ProgramFiles 'Microsoft Office\root\Office16\WINWORD.EXE'
    $winword86 = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Office\root\Office16\WINWORD.EXE'
    if (Test-Path -LiteralPath $winword86) { return 'x86' }
    if (Test-Path -LiteralPath $winword64) { return 'x64' }
    return 'unknown'
}

$platform = Get-OfficePlatform
if ($platform -eq 'x86') {
    throw "Máy đang dùng Microsoft Office 32-bit (x86). Bản $version3 hiện hỗ trợ Office 64-bit (x64). Nếu cần bản 32-bit, hãy mở issue trên GitHub."
}
if ($platform -eq 'unknown') {
    Write-Warning "Không xác định được phiên bản Office; tiếp tục đăng ký theo Office 64-bit (x64)."
}

$clsid = '{0F317010-C158-4190-AF30-F3203BD84317}'
$progId = 'Gotchu.WordAddIn'
$installDir = Join-Path $env:LOCALAPPDATA 'Gotchu'
$targetDll = Join-Path $installDir 'Gotchu.AddIn.dll'
New-Item -ItemType Directory -Force -Path $installDir | Out-Null
Copy-Item -LiteralPath $sourceDll -Destination $targetDll -Force
try { Unblock-File -LiteralPath $targetDll -ErrorAction SilentlyContinue } catch { }

$codeBase = 'file:///' + ($targetDll -replace '\\', '/')
$assembly = "Gotchu.AddIn, Version=$version4, Culture=neutral, PublicKeyToken=null"

# --- Đăng ký COM (HKCU, không cần Admin) ------------------------------------
$inproc = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey("Software\Classes\CLSID\$clsid\InprocServer32")
$inproc.SetValue('', 'mscoree.dll')
$inproc.SetValue('ThreadingModel', 'Both')
$inproc.SetValue('Class', 'Gotchu.AddIn.GotchuAddIn')
$inproc.SetValue('Assembly', $assembly)
$inproc.SetValue('RuntimeVersion', 'v4.0.30319')
$inproc.SetValue('CodeBase', $codeBase)
$inproc.Close()

$progKey = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey("Software\Classes\$progId")
$progKey.SetValue('', $clsid)
$progKey.Close()
$progClsid = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey("Software\Classes\$progId\CLSID")
$progClsid.SetValue('', $clsid)
$progClsid.Close()

# --- Đăng ký COM Add-in cho Word --------------------------------------------
$addinKey = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey("Software\Microsoft\Office\Word\Addins\$progId")
$addinKey.SetValue('FriendlyName', 'Gọt Chữ')
$addinKey.SetValue('Description', 'Chuẩn hóa ký tự, dấu câu và thể thức văn bản tiếng Việt theo Quy định chung, Nghị định 30/2020/NĐ-CP và APA 7.')
$addinKey.SetValue('LoadBehavior', 3, [Microsoft.Win32.RegistryValueKind]::DWord)
$addinKey.SetValue('CommandLineSafe', 0, [Microsoft.Win32.RegistryValueKind]::DWord)
$addinKey.Close()

# Ngôn ngữ giao diện add-in (vi/en) + phiên bản đã cài. Bỏ trống $Language để add-in tự theo ngôn ngữ Windows.
$settingsKey = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey('Software\BeSuaIT\Gotchu')
$settingsKey.SetValue('InstalledVersion', $version3)
if ($Language -ne '') { $settingsKey.SetValue('Language', $Language) }
$settingsKey.Close()

Write-Host ''
Write-Host 'Đã cài Gọt Chữ cho Microsoft Word.' -ForegroundColor Green
Write-Host "  DLL:   $targetDll"
Write-Host "  CLSID: $clsid"
Write-Host "  Add-in: HKCU\Software\Microsoft\Office\Word\Addins\$progId (LoadBehavior = 3)"
Write-Host ''
Write-Host 'Bước tiếp theo:'
Write-Host '  1. Đóng hẳn Word nếu đang mở, rồi mở lại Word.'
Write-Host '  2. Tab Home sẽ có nhóm “Gọt Chữ” (Gọt nhanh / Chỉ vùng chọn / Tùy chọn…) và tab ribbon “Gọt Chữ”.'
Write-Host '  3. Kiểm tra trong File → Options → Add-ins → Manage: COM Add-ins → Go…: “Gọt Chữ” đã được tích.'
Write-Host ''
Write-Host 'Gỡ cài đặt: powershell -ExecutionPolicy Bypass -File scripts\uninstall.ps1'
