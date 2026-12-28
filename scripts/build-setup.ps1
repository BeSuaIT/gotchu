#requires -Version 5.1
<#
.SYNOPSIS
  Tạo bộ cài một tệp: dist\Gotchu-Setup-<version>.exe (+ .sha256).
.DESCRIPTION
  Bộ cài là ứng dụng Win32 native (C++ / static CRT), không cần .NET Framework hay Visual C++
  Runtime. Bộ cài chạy trên Windows 7 trở lên (32-bit & 64-bit), nhúng sẵn cả add-in 32-bit và
  64-bit cho Word 2007–365.
  Yêu cầu build: Visual Studio Build Tools (MSVC + Windows SDK). Không cần Microsoft Office.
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
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

$versionHeader = Join-Path $root 'src\native\version.h'
$headerText = Get-Content -LiteralPath $versionHeader -Raw -Encoding UTF8
if ([string]::IsNullOrWhiteSpace($Version)) {
    if ($headerText -match 'GOTCHU_VERSION_STRING\s+"([^"]+)"') { $Version = $Matches[1] }
    else { throw 'Không đọc được phiên bản từ src\native\version.h.' }
}

function Find-VcVars {
    $candidates = @()
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $paths = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
        foreach ($p in @($paths)) {
            if ($p) { $candidates += (Join-Path $p 'VC\Auxiliary\Build\vcvarsall.bat') }
        }
    }
    $candidates += @(
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'),
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat')
    )
    foreach ($c in $candidates) {
        if ($c -and (Test-Path -LiteralPath $c)) { return $c }
    }
    throw 'Không tìm thấy Visual Studio Build Tools (vcvarsall.bat). Hãy cài "Visual Studio Build Tools" với workload "Desktop development with C++" (MSVC + Windows SDK).'
}

$vcvars = Find-VcVars

if (-not $SkipAddInBuild) {
    & (Join-Path $PSScriptRoot 'build.ps1') -OutputDir $OutputDir
}

# setup.rc tham chiếu payload theo đường dẫn tương đối từ thư mục gốc repo.
$rootDist = Join-Path $root 'dist'
if (-not (Test-Path -LiteralPath $rootDist)) { New-Item -ItemType Directory -Force -Path $rootDist | Out-Null }
foreach ($name in @('Gotchu.AddIn.x86.dll', 'Gotchu.AddIn.x64.dll')) {
    $built = Join-Path $OutputDir $name
    if (-not (Test-Path -LiteralPath $built)) { throw "Không tìm thấy $built. Hãy chạy scripts\build.ps1 trước." }
    $payloadInRoot = Join-Path $rootDist $name
    if ((Resolve-Path -LiteralPath $built).Path -ne (Resolve-Path -LiteralPath $payloadInRoot -ErrorAction SilentlyContinue).Path) {
        Copy-Item -LiteralPath $built -Destination $payloadInRoot -Force
    }
}

$icon = Join-Path $root 'assets\icon.ico'
if (-not (Test-Path -LiteralPath $icon)) { throw "Thiếu icon: $icon" }

$setupOut = Join-Path $OutputDir "Gotchu-Setup-$Version.exe"
$buildDir = Join-Path ([System.IO.Path]::GetTempPath()) ('GotchuSetupBuild-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
$objDir = Join-Path $buildDir 'obj'
New-Item -ItemType Directory -Force -Path $objDir | Out-Null

$src = Join-Path $root 'src\native'
$flags = '/nologo /utf-8 /std:c++17 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0601'
$setupSources = @('setup_ui.cpp', 'installer.cpp', 'update.cpp', 'setup_strings.cpp', 'tls_client.cpp') | ForEach-Object { '"' + (Join-Path $src "setup\$_") + '"' }
$commonSources = @('util.cpp', 'ui.cpp') | ForEach-Object { '"' + (Join-Path $src "common\$_") + '"' }

# mbedTLS 2.28.8 (third_party/mbedtls) — HTTPS client dự phòng, không phụ thuộc TLS của Windows.
$mbedDir = Join-Path $root 'third_party\mbedtls'
$mbedObjDir = Join-Path $buildDir 'obj-mbed'
New-Item -ItemType Directory -Force -Path $mbedObjDir | Out-Null
$mbedRsp = Join-Path $buildDir 'mbed-sources.rsp'
$mbedFiles = Get-ChildItem -LiteralPath (Join-Path $mbedDir 'library') -Filter '*.c' | ForEach-Object { '"' + $_.FullName + '"' }
[System.IO.File]::WriteAllText($mbedRsp, ($mbedFiles -join "`r`n"), [System.Text.Encoding]::ASCII)
$mbedLib = Join-Path $buildDir 'mbedtls.lib'
$mbedInclude = Join-Path $mbedDir 'include'
$mbedLines = @(
    "set `"INCLUDE=%INCLUDE%;$mbedInclude`"",
    "cd /d `"$mbedObjDir`"",
    ('cl /nologo /c /TC /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS /D_WINSOCK_DEPRECATED_NO_WARNINGS @' + $mbedRsp),
    'if errorlevel 1 exit /b 1',
    ('lib /nologo /OUT:"' + $mbedLib + '" *.obj'),
    'if errorlevel 1 exit /b 1'
)

$res = Join-Path $buildDir 'setup.res'
$rcLine = 'rc /nologo /fo "' + $res + '" "' + (Join-Path $src 'setup\setup.rc') + '"'
$clLine = 'cl ' + $flags + ' ' + (($setupSources + $commonSources) -join ' ') + ' "' + $res + '" /Fe:"' + $setupOut + '" /link /MANIFEST:NO /SUBSYSTEM:WINDOWS "' + $mbedLib + '"'

$bat = Join-Path $buildDir 'build-setup.cmd'
$text = "@echo off`r`ncall `"$vcvars`" x86 >nul`r`nif errorlevel 1 exit /b 1`r`n" + ($mbedLines -join "`r`n") + "`r`npushd `"$root`"`r`n$rcLine`r`nif errorlevel 1 exit /b 1`r`npopd`r`ncd /d `"$objDir`"`r`n$clLine`r`n"
[System.IO.File]::WriteAllText($bat, $text, [System.Text.Encoding]::ASCII)

Write-Host "Đang dựng Gotchu-Setup-$Version.exe (kèm TLS nội bộ)..."
try {
    & cmd.exe /d /c "`"$bat`""
    if ($LASTEXITCODE -ne 0) { throw "Biên dịch bộ cài thất bại (mã $LASTEXITCODE)." }
} finally {
    Remove-Item -LiteralPath $buildDir -Recurse -Force -ErrorAction SilentlyContinue
}

if (-not (Test-Path -LiteralPath $setupOut)) { throw "Không tạo được $setupOut" }
$hash = (Get-FileHash -LiteralPath $setupOut -Algorithm SHA256).Hash.ToLowerInvariant()
$shaPath = "$setupOut.sha256"
[System.IO.File]::WriteAllText($shaPath, "$hash  $(Split-Path $setupOut -Leaf)`n", (New-Object System.Text.UTF8Encoding($false)))

Write-Host ''
Write-Host 'Đã dựng bộ cài:'
Write-Host "  - $setupOut"
Write-Host "  - $shaPath"
