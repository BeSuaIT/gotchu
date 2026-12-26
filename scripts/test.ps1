#requires -Version 5.1
<#
.SYNOPSIS
  Chạy bộ kiểm thử lõi native (Gotchu.Tests.exe).
#  Nếu chưa có dist\Gotchu.Tests.exe thì tự gọi build.ps1.
#>
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$testExe = Join-Path $root 'dist\Gotchu.Tests.exe'
if (-not (Test-Path $testExe)) {
    & (Join-Path $PSScriptRoot 'build.ps1')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& $testExe
exit $LASTEXITCODE
