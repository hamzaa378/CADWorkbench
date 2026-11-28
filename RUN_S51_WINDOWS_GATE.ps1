<# Sprint 51: new external Release build; all native CTests; delta UI only.
Does not use or modify the protected HF1 executable. Run from fresh PowerShell. #>
[CmdletBinding()]
param(
    [string]$BuildRoot=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_NativeBuild'),
    [string]$DependencyPrefix=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'),
    [string]$VcpkgRoot='C:\vcpkg',
    [string]$Python=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_UI_Python313\Scripts\python.exe'),
    [ValidateRange(1,16)][int]$Jobs=4,
    [switch]$AllowActiveDesktop,
    [switch]$NativeOnly,
    [switch]$UiOnly,
    [switch]$ResumeFailedBuild,
    [string[]]$Only=@()
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if ((Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'SHA256SUMS.txt') -Algorithm SHA256).Hash.ToLowerInvariant() -ne 'ff767134d41780a11f6f00df7f3241037b0278b43a6abffd878afb4ad41cada0') { throw 'Historical S51 runner: use the original verified HF2 source only. This later candidate requires a fresh separate gate.' }
if ($NativeOnly -and $UiOnly) { throw 'Choose NativeOnly or UiOnly, not both.' }
if ($ResumeFailedBuild -and $UiOnly) { throw 'ResumeFailedBuild cannot be combined with UiOnly.' }
if ($Only.Count -gt 0 -and !$UiOnly) { throw '-Only requires -UiOnly.' }
if (!$NativeOnly -and !$AllowActiveDesktop) { throw 'Use -AllowActiveDesktop for UI testing, or -NativeOnly.' }
if (!(Test-Path -LiteralPath $Python -PathType Leaf)) { throw "Python not found: $Python" }
$build=[IO.Path]::GetFullPath($BuildRoot).TrimEnd('\')
$source=[IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')
$protected=@((Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S41_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint41_Major_Source'),$source,$DependencyPrefix,$VcpkgRoot)
foreach ($p in $protected) {
    $p=[IO.Path]::GetFullPath($p).TrimEnd('\')
    if ($build -eq $p -or $build.StartsWith($p+'\',[StringComparison]::OrdinalIgnoreCase) -or $p.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase)) { throw "Build overlaps protected path: $p" }
}
$env:PYTHONUTF8='1';$env:PYTHONDONTWRITEBYTECODE='1'
Set-Location -LiteralPath $source
& $Python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity check failed' }
& $Python -B .\tests\test_s51_delta_window.py
if ($LASTEXITCODE -ne 0) { throw 'Window selector self-tests failed' }
& $Python -B .\tests\test_s51_delta_contract.py
if ($LASTEXITCODE -ne 0) { throw 'Delta contract tests failed' }
if (!$NativeOnly) {
    & $Python -c 'import pywinauto; import PIL'
    if ($LASTEXITCODE -ne 0) { throw 'UI Python dependencies missing (pywinauto, Pillow)' }
    if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { throw 'Close all CADWorkbench windows before starting.' }
}
$gate=Join-Path $build 'verification\gate.json'
if (!$UiOnly) {
    if ((Test-Path -LiteralPath $build) -and !$ResumeFailedBuild) { throw "Existing build is protected: $build. Use -UiOnly for existing PASS gate or choose a fresh BuildRoot." }
    try {
        & .\BUILD_WINDOWS.ps1 -Python $Python -BuildRoot $build -ExistingDependencyPrefix $DependencyPrefix -VcpkgRoot $VcpkgRoot -Jobs $Jobs -ResumeFailedBuild:$ResumeFailedBuild
    } finally {
        $logs=Join-Path $build 'verification'
        if (Test-Path -LiteralPath $logs) {
            $bundle=Join-Path (Split-Path $build -Parent) ('S51_Native_Evidence_'+(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)+'.zip')
            Compress-Archive -LiteralPath $logs -DestinationPath $bundle -ErrorAction Stop
            Write-Host "Native evidence: $bundle" -ForegroundColor Cyan
        }
    }
}
if ($NativeOnly) { return }
if (!(Test-Path -LiteralPath $gate)) { throw 'Native PASS gate missing.' }
$evidence=Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_Delta_Evidence'
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
function Run-Delta([string]$phase,[string[]]$selection) {
    $out=Join-Path $evidence ('S51_'+(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)+'_'+$phase)
    & $Python -B .\tools\s51_delta_ui\run_delta.py --gate $gate --output $out --allow-active-desktop @selection
    $result=$LASTEXITCODE
    Write-Host "Delta $phase exit: $result; evidence: $out.zip"
    if ($result -ne 0) { throw "Delta $phase incomplete. Upload evidence; no further phase started." }
}
if ($Only.Count -gt 0) { Run-Delta 'focused' (@('--only')+$Only); return }
Run-Delta 'smoke' @('--smoke')
Run-Delta 'remaining' @('--remaining')
Write-Host 'PASS: all executable delta candidates passed in this invocation. Formal gate remains separate.' -ForegroundColor Green
