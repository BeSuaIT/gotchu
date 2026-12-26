#requires -Version 5.1
<#
.SYNOPSIS
  Tạo bộ cài một tệp: dist\Gotchu-Setup-<version>.exe (+ .sha256).
.DESCRIPTION
  Bộ cài là ứng dụng WinForms .NET Framework 4.8, nhúng sẵn Gotchu.AddIn.dll.
  Người dùng chỉ cần chạy Gotchu-Setup-<version>.exe để cài/gỡ add-in, chọn ngôn ngữ
  và tự động kiểm tra cập nhật từ GitHub Releases.
  Yêu cầu build: Windows + .NET Framework 4.x + Microsoft Office (PIAs) để build add-in.
#>
param(
    [string]$OutputDir = "",
    [string]$Version = "",
    [switch]$SkipAddInBuild
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $root 'dist'
} elseif (-not [System.IO.Path]::IsPathRooted($OutputDir)) {
    $OutputDir = Join-Path $root $OutputDir
}

$sharedInfoPath = Join-Path $root 'src\SharedInfo.cs'
$sharedInfo = Get-Content -LiteralPath $sharedInfoPath -Raw -Encoding UTF8
if ([string]::IsNullOrWhiteSpace($Version)) {
    if ($sharedInfo -match 'AssemblyInformationalVersion\("([^"]+)"\)') { $Version = $Matches[1] }
    else { throw 'Không đọc được phiên bản từ src\SharedInfo.cs.' }
}

$frameworkCandidates = @(
    (Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'),
    (Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319')
)
$frameworkDir = $frameworkCandidates | Where-Object { Test-Path (Join-Path $_ 'csc.exe') } | Select-Object -First 1
if (-not $frameworkDir) { throw 'Không tìm thấy .NET Framework 4.x (csc.exe).' }
$csc = Join-Path $frameworkDir 'csc.exe'

if (-not $SkipAddInBuild) {
    & (Join-Path $PSScriptRoot 'build.ps1') -OutputDir $OutputDir
    if ($LASTEXITCODE -ne 0) { throw 'Build Gotchu.AddIn.dll thất bại.' }
}

$payload = Join-Path $OutputDir 'Gotchu.AddIn.dll'
if (-not (Test-Path -LiteralPath $payload)) { throw "Không tìm thấy $payload. Hãy chạy scripts\build.ps1 trước." }
$icon = Join-Path $root 'assets\icon.ico'
if (-not (Test-Path -LiteralPath $icon)) { throw "Thiếu icon: $icon" }

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
$setupOut = Join-Path $OutputDir "Gotchu-Setup-$Version.exe"

$refs = @('System.dll', 'System.Core.dll', 'System.Drawing.dll', 'System.Windows.Forms.dll', 'System.Web.Extensions.dll', 'System.Net.Http.dll') |
    ForEach-Object { '/r:' + (Join-Path $frameworkDir $_) }
$sources = @(Get-ChildItem -Path (Join-Path $root 'src\Gotchu.Setup') -Filter '*.cs' | ForEach-Object { $_.FullName }) + @($sharedInfoPath)

$cscArgs = @(
    '/nologo', '/target:winexe', '/platform:anycpu', '/optimize+', '/codepage:65001', '/warn:4',
    "/out:$setupOut",
    "/win32icon:$icon",
    "/resource:$payload,Gotchu.Setup.payload.Gotchu.AddIn.dll"
) + $refs + $sources

Write-Host "Đang dựng Gotchu-Setup-$Version.exe..."
& $csc @cscArgs
if ($LASTEXITCODE -ne 0) { throw "Biên dịch bộ cài thất bại (mã $LASTEXITCODE)." }

$hash = (Get-FileHash -LiteralPath $setupOut -Algorithm SHA256).Hash.ToLowerInvariant()
$shaPath = "$setupOut.sha256"
[System.IO.File]::WriteAllText($shaPath, "$hash  $(Split-Path $setupOut -Leaf)`n", (New-Object System.Text.UTF8Encoding($false)))

Write-Host ''
Write-Host 'Đã dựng bộ cài:'
Write-Host "  - $setupOut"
Write-Host "  - $shaPath"
