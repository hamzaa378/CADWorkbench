<# Consolidated A+B+C native build and scoped live UI gate. Never overwrites a previous build. #>
[CmdletBinding()]
param(
    [string]$BuildRoot=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaD_D90_NativeBuild'),
    [string]$DependencyPrefix=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'),
    [string]$VcpkgRoot='C:\vcpkg',
    [string]$Generator='Visual Studio 18 2026',
    [string]$Python=(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_UI_Python313\Scripts\python.exe'),
    [ValidateRange(1,16)][int]$Jobs=4,
    [switch]$AllowActiveDesktop,
    [switch]$NativeOnly,
    [switch]$UiOnly,
    [ValidateSet('All','Smoke','Remaining')][string]$Phase='All',
    [string[]]$Only=@()
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if ($NativeOnly -and $UiOnly) { throw 'Choose NativeOnly or UiOnly, not both.' }
if ($Only.Count -gt 0 -and (!$UiOnly -or $Phase -ne 'All')) { throw '-Only requires -UiOnly and no phase selection.' }
if (!$NativeOnly -and !$AllowActiveDesktop) { throw 'Use -AllowActiveDesktop for UI testing, or -NativeOnly.' }
if (!(Test-Path -LiteralPath $Python -PathType Leaf)) { throw "Python not found: $Python" }
$build=[IO.Path]::GetFullPath($BuildRoot).TrimEnd('\')
$source=[IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')
$protected=@((Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_HF1_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_HF1_Source'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_Source'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S41_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint41_Major_Source'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_Source'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaAB_Final_NativeBuild_20261129_140656'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaAB_Final_Source_20261129_140656'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaC_C83_NativeBuild_20261129_222831'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaC_C83_Source_20261129_222831'),$source,$DependencyPrefix,$VcpkgRoot)
foreach ($p in $protected) {
    $p=[IO.Path]::GetFullPath($p).TrimEnd('\')
    if ($build -eq $p -or $build.StartsWith($p+'\',[StringComparison]::OrdinalIgnoreCase) -or $p.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase)) { throw "Build overlaps protected path: $p" }
}
$env:PYTHONUTF8='1';$env:PYTHONDONTWRITEBYTECODE='1'
Set-Location -LiteralPath $source
& $Python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity check failed' }
& $Python -B .\tests\test_mega_c83_integration.py
if ($LASTEXITCODE -ne 0) { throw 'C83 offline gate tests failed' }
& $Python -B .\tests\test_ab_hf2_compile_repair.py
if ($LASTEXITCODE -ne 0) { throw 'HF2 compile-repair self-tests failed' }
& $Python -B .\tests\test_ab_final77.py
if ($LASTEXITCODE -ne 0) { throw 'AB offline test gate failed' }
& $Python -B .\tests\test_s65_delta.py
if ($LASTEXITCODE -ne 0) { throw 'S65 offline test gate failed' }
& $Python -B .\tests\test_s65_hf1_ui.py
if ($LASTEXITCODE -ne 0) { throw 'HF1 UI automation self-tests failed' }
& $Python -B .\tests\test_s51_delta_window.py
if ($LASTEXITCODE -ne 0) { throw 'Window selector self-tests failed' }
& $Python -B .\tests\test_d90_gate.py
if ($LASTEXITCODE -ne 0) { throw 'D90 offline gate tests failed' }
if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { throw 'Close all CADWorkbench windows before starting.' }
if (!$NativeOnly) {
    & $Python -c 'import pywinauto; import PIL'
    if ($LASTEXITCODE -ne 0) { throw 'UI Python dependencies missing (pywinauto, Pillow)' }
}
$gate=Join-Path $build 'verification\gate.json'
if (!$UiOnly) {
    if ((Test-Path -LiteralPath $build)) { throw "Existing build protected: $build. Use -UiOnly for PASS gate or choose new BuildRoot." }
    try {
        & .\BUILD_MEGA_D90_NATIVE.ps1 -Python $Python -BuildRoot $build -ExistingDependencyPrefix $DependencyPrefix -VcpkgRoot $VcpkgRoot -Generator $Generator -Jobs $Jobs
    } finally {
        $logs=Join-Path $build 'verification'
        if (Test-Path -LiteralPath $logs) {
            $bundle=Join-Path "$env:USERPROFILE\Downloads" ('MegaD90_Native_Evidence_'+(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)+'.zip')
            Compress-Archive -LiteralPath $logs -DestinationPath $bundle -ErrorAction Stop
            Write-Host "Native evidence: $bundle" -ForegroundColor Cyan
        }
    }
}
if ($NativeOnly) { return }
if (!(Test-Path -LiteralPath $gate)) { throw 'Native PASS gate missing.' }
$evidence=Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaD90_UI_Evidence'
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
function Run-Delta([string]$phase,[string[]]$selection) {
    $out=Join-Path $evidence ('MegaD90_'+(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)+'_'+$phase)
    [string[]]$runnerArgs = @('-B','.\tools\s65_delta_ui\run_mega_d90.py','--gate',$gate,'--output',$out,'--allow-active-desktop') + @($selection)
    & $Python @runnerArgs
    $result=$LASTEXITCODE
    Write-Host "Delta $phase exit: $result; evidence: $out.zip"
    if ($result -ne 0) { throw "Delta $phase incomplete. Upload evidence; use -UiOnly for focused retries." }
}
if ($Only.Count -gt 0) { Run-Delta 'focused' (@('--only')+$Only); return }
if ($Phase -eq 'All') { Run-Delta 'all' @() }
if ($Phase -eq 'Smoke') { Run-Delta 'smoke' @('--smoke') }
if ($Phase -eq 'Remaining') { Run-Delta 'remaining' @('--remaining') }
Write-Host 'PASS: selected Mega A+B+C+D UI candidates completed in this invocation. Unimplemented specification cases and formal acceptance remain separate.' -ForegroundColor Green
