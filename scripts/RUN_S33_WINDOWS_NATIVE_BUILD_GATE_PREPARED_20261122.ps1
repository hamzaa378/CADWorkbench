<#
CADWorkbench Sprint33 native compilation gate (PREPARED, NOT RUN in Sprint32).
Run in a fresh Visual Studio 2022 Developer PowerShell session after Sprint32
source is installed. Builds only to a NEW isolated folder; never touches the
Sprint16 protected binary or older source folders. Must be run on Windows.
#>
[CmdletBinding()]
param(
    [string]$SourceRoot = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint32_SourceOnly_20261122'),
    [string]$BuildRoot = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S33_NativeBuild_Release'),
    [string]$Python = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_UI_Python313\Scripts\python.exe'),
    [string]$VcpkgRoot = '',
    [string]$QtPrefix = '',
    [string]$OpenCascadePrefix = '',
    [ValidateRange(1,16)][int]$Jobs = 4
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
if ($PSVersionTable.PSEdition -eq 'Core' -and -not $IsWindows) {
    throw 'Native CADWorkbench builds require Windows with MSVC.'
}
foreach ($item in @($SourceRoot,$Python)) {
    if (!(Test-Path -LiteralPath $item)) {throw "Missing prerequisite: $item"}
}
if (!(Get-Command cmake -ErrorAction SilentlyContinue) -or !(Get-Command ctest -ErrorAction SilentlyContinue)) {
    throw 'CMake and CTest must be on PATH (start a Visual Studio Developer PowerShell session).'
}
if (Test-Path -LiteralPath $BuildRoot) { throw "Refusing to reuse or overwrite a build directory: $BuildRoot" }
$src=[IO.Path]::GetFullPath($SourceRoot).TrimEnd([char]'\')
$build=[IO.Path]::GetFullPath($BuildRoot).TrimEnd([char]'\')
if ($build.StartsWith($src+'\',[StringComparison]::OrdinalIgnoreCase) -or $build -eq $src) {
    throw 'BuildRoot must be separate from source.'
}
$env:PYTHONUTF8='1'
Set-Location -LiteralPath $src
& $Python '.\tools\preflight_major_build.py' --root .
if ($LASTEXITCODE -ne 0) {throw 'Static/native source preflight failed.'}
& $Python '.\tools\verify_130_tests.py'
if ($LASTEXITCODE -ne 0) {throw 'Native CTest registration audit failed.'}
# Produce logs outside the protected source/project tree.
New-Item -ItemType Directory -Path $build -ErrorAction Stop | Out-Null
$log=Join-Path $build 'SPRINT33_BUILD_RESULT.txt'
$arguments=@('-S',$src,'-B',$build,'-G','Visual Studio 17 2022','-A','x64')
if ($VcpkgRoot) {
    $toolchain=Join-Path $VcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
    if (!(Test-Path -LiteralPath $toolchain)) {throw "Missing vcpkg toolchain: $toolchain"}
    $arguments+=('-D','CMAKE_TOOLCHAIN_FILE='+$toolchain)
}
if ($QtPrefix) {$arguments+=('-D','Qt6_DIR='+$QtPrefix)}
if ($OpenCascadePrefix) {$arguments+=('-D','OpenCASCADE_DIR='+$OpenCascadePrefix)}
'CONFIGURE CMAKE' | Set-Content -LiteralPath $log
& cmake @arguments *>&1 | Tee-Object -FilePath $log -Append
if ($LASTEXITCODE -ne 0) {throw "CMake configuration failed; inspect $log"}
'BUILD RELEASE' | Add-Content -LiteralPath $log
& cmake --build $build --config Release --parallel $Jobs *>&1 | Tee-Object -FilePath $log -Append
if ($LASTEXITCODE -ne 0) {throw "Native compilation failed; inspect $log"}
'CTEST RELEASE' | Add-Content -LiteralPath $log
& ctest --test-dir $build -C Release --output-on-failure --parallel $Jobs *>&1 | Tee-Object -FilePath $log -Append
if ($LASTEXITCODE -ne 0) {throw "Native CTests failed; inspect $log"}
Write-Host 'SPRINT33 NATIVE BUILD AND CTEST GATE: PASS' -ForegroundColor Green
Write-Host "Evidence: $log"
Write-Host 'GUI acceptance and 60 formal manual engineering cases are STILL REQUIRED.' -ForegroundColor Yellow
