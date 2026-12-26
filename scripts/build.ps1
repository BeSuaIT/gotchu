#requires -Version 5.1
<#
.SYNOPSIS
  Dựng Gotchu.AddIn.dll (COM add-in cho Word) và Gotchu.Tests.exe.
.DESCRIPTION
  Chỉ cần .NET Framework 4.x có sẵn trên Windows (csc.exe). Không cần Visual Studio,
  không cần Node.js. Build add-in cần bộ PIAs Office (office.dll, Microsoft.Office.Interop.Word.dll,
  Extensibility.dll, stdole.dll) — có sẵn khi máy đã cài Microsoft Office.
  Dùng -CoreOnly để chỉ dựng bộ kiểm thử lõi (không cần Office PIAs).
#>
param(
    [string]$OutputDir = "",
    [switch]$CoreOnly
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $root 'dist'
} elseif (-not [System.IO.Path]::IsPathRooted($OutputDir)) {
    $OutputDir = Join-Path $root $OutputDir
}

$frameworkCandidates = @(
    (Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'),
    (Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319')
)
$frameworkDir = $frameworkCandidates | Where-Object { Test-Path (Join-Path $_ 'csc.exe') } | Select-Object -First 1
if (-not $frameworkDir) {
    throw "Không tìm thấy .NET Framework 4.x (csc.exe). Hãy cài .NET Framework 4.8."
}
$csc = Join-Path $frameworkDir 'csc.exe'
$refs = @('System.dll', 'System.Core.dll', 'System.Drawing.dll', 'System.Windows.Forms.dll', 'Microsoft.CSharp.dll') |
    ForEach-Object { '/r:' + (Join-Path $frameworkDir $_) }

function Find-InteropDll([string]$fileName) {
    $roots = @(
        (Join-Path $env:WINDIR 'assembly\GAC_MSIL'),
        (Join-Path $env:WINDIR 'assembly\GAC'),
        (Join-Path $env:WINDIR 'Microsoft.NET\assembly\GAC_MSIL')
    )
    foreach ($root in $roots) {
        if (-not (Test-Path -LiteralPath $root)) { continue }
        $found = Get-ChildItem -LiteralPath $root -Recurse -Filter $fileName -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { return $found.FullName }
    }
    return $null
}

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
$coreSources = @(Get-ChildItem -Path (Join-Path $root 'src\Gotchu.Core') -Filter '*.cs' | ForEach-Object { $_.FullName })
if ($coreSources.Count -eq 0) { throw 'Thiếu mã nguồn trong src\Gotchu.Core.' }

if (-not $CoreOnly) {
    $piaFiles = @{
        'OFFICE.DLL' = 'Office PIA (office.dll)'
        'Microsoft.Office.Interop.Word.dll' = 'Word PIA'
        'extensibility.dll' = 'Extensibility PIA'
        'stdole.dll' = 'stdole PIA'
    }
    foreach ($file in $piaFiles.Keys) {
        $pia = Find-InteropDll $file
        if (-not $pia) {
            throw "Không tìm thấy $($piaFiles[$file]) ($file). Cài Microsoft Office (PIAs .NET) trên máy build, hoặc dùng -CoreOnly để chỉ chạy kiểm thử lõi / dùng gói zip phát hành."
        }
        $refs += "/r:$pia"
    }

    $addinSources = @(Get-ChildItem -Path (Join-Path $root 'src\Gotchu.AddIn') -Filter '*.cs' | ForEach-Object { $_.FullName })
    if ($addinSources.Count -eq 0) { throw 'Thiếu mã nguồn trong src\Gotchu.AddIn.' }

    $resourcesDir = Join-Path $root 'src\Gotchu.AddIn\Resources'
    $resources = @(
        "/resource:$(Join-Path $resourcesDir 'ribbon.xml'),Gotchu.AddIn.ribbon.xml",
        "/resource:$(Join-Path $resourcesDir 'ribbon.en.xml'),Gotchu.AddIn.ribbon.en.xml",
        "/resource:$(Join-Path $resourcesDir 'icon-16.png'),Gotchu.AddIn.icons.icon-16.png",
        "/resource:$(Join-Path $resourcesDir 'icon-32.png'),Gotchu.AddIn.icons.icon-32.png",
        "/resource:$(Join-Path $resourcesDir 'icon-64.png'),Gotchu.AddIn.icons.icon-64.png",
        "/resource:$(Join-Path $resourcesDir 'icon.ico'),Gotchu.AddIn.icons.icon.ico"
    )
    foreach ($res in $resources) {
        $resPath = ($res -replace '^/resource:', '') -replace ',.*$', ''
        if (-not (Test-Path $resPath)) { throw "Thiếu tài nguyên: $resPath" }
    }

    $addinOut = Join-Path $OutputDir 'Gotchu.AddIn.dll'
    $sharedInfo = Join-Path $root 'src\SharedInfo.cs'
    $addinArgs = @(
        '/nologo', '/target:library', '/platform:anycpu', '/optimize+', '/codepage:65001', '/warn:4',
        "/out:$addinOut"
    ) + $refs + $resources + $coreSources + @($sharedInfo) + $addinSources

    Write-Host 'Đang dựng Gotchu.AddIn.dll...'
    & $csc @addinArgs
    if ($LASTEXITCODE -ne 0) { throw "Biên dịch Gotchu.AddIn.dll thất bại (mã $LASTEXITCODE)." }
}

$testsOut = Join-Path $OutputDir 'Gotchu.Tests.exe'
$testsArgs = @(
    '/nologo', '/target:exe', '/platform:anycpu', '/optimize+', '/codepage:65001', '/warn:4',
    "/out:$testsOut"
) + $refs + $coreSources + @((Join-Path $root 'src\Gotchu.Tests\Program.cs'))

Write-Host 'Đang dựng Gotchu.Tests.exe...'
& $csc @testsArgs
if ($LASTEXITCODE -ne 0) { throw "Biên dịch Gotchu.Tests.exe thất bại (mã $LASTEXITCODE)." }

Write-Host ''
Write-Host 'Đã dựng xong:'
if (-not $CoreOnly) { Write-Host "  - $(Join-Path $OutputDir 'Gotchu.AddIn.dll')" }
Write-Host "  - $testsOut"
Write-Host ''
if ($CoreOnly) {
    Write-Host 'Chế độ -CoreOnly: chỉ dựng bộ kiểm thử lõi (không cần Office PIAs).'
    Write-Host 'Chạy: powershell -ExecutionPolicy Bypass -File scripts\test.ps1'
} else {
    Write-Host 'Bước tiếp theo:'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\test.ps1      # chạy kiểm thử lõi'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\install.ps1   # cài add-in vào Word (không cần admin)'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\package.ps1   # đóng gói zip phát hành'
}
