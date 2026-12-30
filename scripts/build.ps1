#requires -Version 5.1
<#
.SYNOPSIS
  Dựng Gotchu.AddIn (native C++ cho Word 32-bit & 64-bit) và bộ kiểm thử lõi.
.DESCRIPTION
  Không cần .NET Framework/SDK, không cần Microsoft Office. Chỉ cần Visual Studio Build Tools
  (hoặc Visual Studio 2019/2022) với workload "Desktop development with C++" (MSVC + Windows SDK).
  Đầu ra: dist\Gotchu.AddIn.x86.dll, dist\Gotchu.AddIn.x64.dll, dist\Gotchu.Tests.exe.
  Dùng -CoreOnly để chỉ dựng bộ kiểm thử lõi.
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
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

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
$buildDir = Join-Path ([System.IO.Path]::GetTempPath()) ('GotchuBuild-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$commonFlags = '/nologo /utf-8 /std:c++17 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0601'
$src = Join-Path $root 'src\native'
$coreSources = @('normalizer.cpp', 'diff.cpp', 'detector.cpp', 'format_planner.cpp', 'presets.cpp', 'apa.cpp', 'money_text.cpp') | ForEach-Object { '"' + (Join-Path $src "core\$_") + '"' }
$commonSources = @('util.cpp', 'ui.cpp') | ForEach-Object { '"' + (Join-Path $src "common\$_") + '"' }
$addinSources = @('about.cpp', 'addin.cpp', 'addin_update.cpp', 'apa_assistant.cpp', 'batch.cpp', 'dialogs.cpp', 'dispatch.cpp', 'localization.cpp', 'log.cpp', 'report.cpp', 'tools_ui.cpp', 'word_adapter.cpp', 'word_tools.cpp', 'word_extra.cpp') | ForEach-Object { '"' + (Join-Path $src "addin\$_") + '"' }
$addinSources += '"' + (Join-Path $root 'third_party\qrcodegen\qrcodegen.cpp') + '"'

function Invoke-NativeBatch([string]$arch, [string]$workDir, [string[]]$lines, [string]$title) {
    New-Item -ItemType Directory -Force -Path $workDir | Out-Null
    $bat = Join-Path $buildDir ('step-' + [Guid]::NewGuid().ToString('N') + '.cmd')
    $text = "@echo off`r`ncall `"$vcvars`" $arch >nul`r`nif errorlevel 1 exit /b 1`r`n" + ($lines -join "`r`n") + "`r`n"
    [System.IO.File]::WriteAllText($bat, $text, [System.Text.Encoding]::ASCII)
    & cmd.exe /d /c "`"$bat`""
    if ($LASTEXITCODE -ne 0) { throw "$title thất bại (mã $LASTEXITCODE)." }
}

try {
    Write-Host 'Đang dựng Gotchu.Tests.exe...'
    $testsOut = Join-Path $OutputDir 'Gotchu.Tests.exe'
    $testsDir = Join-Path $buildDir 'obj-tests'
    $testsSources = $coreSources + @('"' + (Join-Path $src 'tests\tests.cpp') + '"')
    $testsLine = 'cl ' + $commonFlags + ' ' + ($testsSources -join ' ') + ' /Fe:"' + $testsOut + '"'
    Invoke-NativeBatch 'x86' $testsDir @("cd /d `"$testsDir`"", $testsLine) 'Dựng Gotchu.Tests.exe'

    if (-not $CoreOnly) {
        $defFile = Join-Path $src 'addin\addin.def'
        foreach ($arch in @(@{ Name = 'x86'; Vc = 'x86' }, @{ Name = 'x64'; Vc = 'amd64' })) {
            Write-Host ("Đang dựng Gotchu.AddIn." + $arch.Name + ".dll...")
            $outDll = Join-Path $OutputDir ('Gotchu.AddIn.' + $arch.Name + '.dll')
            $objDir = Join-Path $buildDir ('obj-addin-' + $arch.Name)
            $res = Join-Path $buildDir ('addin-' + $arch.Name + '.res')
            $rcLine = 'rc /nologo /fo "' + $res + '" "' + (Join-Path $src 'addin\addin.rc') + '"'
            $clLine = 'cl ' + $commonFlags + ' /LD ' + (($addinSources + $commonSources + $coreSources) -join ' ') +
                ' "' + $res + '" /Fe:"' + $outDll + '" /link /DEF:"' + $defFile + '" /MANIFEST:NO /IMPLIB:"' +
                (Join-Path $buildDir ('addin-' + $arch.Name + '.lib')) + '"'
            $lines = @(
                "pushd `"$root`"",
                $rcLine,
                "if errorlevel 1 exit /b 1",
                "popd",
                "cd /d `"$objDir`"",
                $clLine
            )
            Invoke-NativeBatch $arch.Vc $objDir $lines ("Dựng Gotchu.AddIn." + $arch.Name + ".dll")
        }
    }
} finally {
    Remove-Item -LiteralPath $buildDir -Recurse -Force -ErrorAction SilentlyContinue
}

Write-Host ''
Write-Host 'Đã dựng xong:'
if (-not $CoreOnly) {
    Write-Host "  - $(Join-Path $OutputDir 'Gotchu.AddIn.x86.dll')"
    Write-Host "  - $(Join-Path $OutputDir 'Gotchu.AddIn.x64.dll')"
}
Write-Host "  - $(Join-Path $OutputDir 'Gotchu.Tests.exe')"
Write-Host ''
if ($CoreOnly) {
    Write-Host 'Chế độ -CoreOnly: chỉ dựng bộ kiểm thử lõi.'
    Write-Host 'Chạy: powershell -ExecutionPolicy Bypass -File scripts\test.ps1'
} else {
    Write-Host 'Bước tiếp theo:'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\test.ps1        # chạy kiểm thử lõi'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\build-setup.ps1 # tạo bộ cài .exe'
    Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\package.ps1     # đóng gói zip phát hành'
}
