<#
Sprint 33 Windows native integration gate.
Run in Windows PowerShell 5.1 / VS Developer PowerShell, AFTER installing the
Sprint 33 source-only archive. It will never edit the source, protected Sprint 16,
or previous build folders. It does not assert success unless CMake, MSVC and CTest
have actually completed on the user's machine.
#>
[CmdletBinding()]
param(
    [string]$SourceRoot = '',
    [string]$BuildRoot = '',
    [string]$Python = '',
    [string]$VcpkgRoot = '',
    [string]$Qt6Dir = '',
    [string]$OpenCASCADEDir = '',
    [ValidateRange(1,16)][int]$Jobs = 4,
    [switch]$SkipQtDeployment
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
if ([string]::IsNullOrWhiteSpace($SourceRoot)) { $SourceRoot=Join-Path $downloads 'CADWorkbench_Sprint33_SourceOnly_20261122' }
if ([string]::IsNullOrWhiteSpace($Python)) { $Python=Join-Path $downloads 'CADWorkbench_UI_Python313\Scripts\python.exe' }
if ([string]::IsNullOrWhiteSpace($BuildRoot)) {
    $BuildRoot=Join-Path $downloads ('CADWorkbench_S33_NativeBuild_'+(Get-Date -Format 'yyyyMMdd_HHmmss'))
}
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) { throw 'Requires Windows x64 and MSVC.' }
foreach($path in @($SourceRoot,$Python)) {
    if(!(Test-Path -LiteralPath $path)){throw "Required file/folder missing: $path"}
}
foreach($name in @('cmake.exe','ctest.exe')) {
    if(!(Get-Command $name -ErrorAction SilentlyContinue)){throw "Missing $name. Install CMake and Visual Studio 2022 C++ tools."}
}
$source=[IO.Path]::GetFullPath($SourceRoot).TrimEnd('\')
$build=[IO.Path]::GetFullPath($BuildRoot).TrimEnd('\')
if(Test-Path -LiteralPath $build){throw "Refusing to overwrite existing build folder: $build"}
if($source -eq $build -or $build.StartsWith($source+'\',[StringComparison]::OrdinalIgnoreCase)){
    throw 'BuildRoot must not be inside the source folder.'
}
if($build -match '(?i)Sprint16|Sprint18.*Verified|Sprint31_SourceOnly|Sprint32_SourceOnly'){
    throw 'BuildRoot resembles a protected older baseline.'
}
$sourceMain=Join-Path $source 'src\ui\MainWindow.cpp'
if(!(Test-Path -LiteralPath $sourceMain) -or
   !(Select-String -LiteralPath $sourceMain -Pattern 'S33UiTestReadinessDialog' -Quiet)){
    throw 'This is not the Sprint 33 source. Install the exact Sprint 33 archive first.'
}
$env:PYTHONUTF8='1'
Set-Location -LiteralPath $source
& $Python '.\tools\preflight_major_build.py' --root .
if($LASTEXITCODE -ne 0){throw 'Preflight failed; no build started.'}
& $Python '.\tools\verify_130_tests.py'
if($LASTEXITCODE -ne 0){throw 'Native CTest registration check failed; no build started.'}
& $Python '.\tools\verify_s33_source_only.py'
if($LASTEXITCODE -ne 0){throw 'Sprint33 source identity check failed; no build started.'}
New-Item -ItemType Directory -Path $build -ErrorAction Stop | Out-Null
$logs=Join-Path $build 'S33_EVIDENCE'
New-Item -ItemType Directory -Path $logs -ErrorAction Stop | Out-Null
$report=Join-Path $logs 'S33_WINDOWS_NATIVE_GATE.json'
$state=[ordered]@{
    schema='cadworkbench-s33-native-gate-v1'
    startedUtc=(Get-Date).ToUniversalTime().ToString('o')
    source=$source
    build=$build
    nativeConfigure='NOT_RUN'
    nativeBuild='NOT_RUN'
    nativeCTest='NOT_RUN'
    ctestCount=0
    executable=''
    qtDeployment='NOT_RUN'
    guiSmoke='NOT_RUN'
    uiManualAcceptance='NOT_RUN'
    formal60Acceptance='NOT_RUN'
    errors=@()
}
function Save-State { ($state|ConvertTo-Json -Depth 5) | Set-Content -LiteralPath $report -Encoding UTF8 }
function Invoke-Gate([string]$stage,[string]$program,[string[]]$parameters) {
    $log=Join-Path $logs ("S33_"+$stage+".log")
    "PROGRAM: $program`r`nARGUMENTS: $($parameters -join ' ')`r`n" | Set-Content -LiteralPath $log -Encoding UTF8
    Write-Host "STAGE $stage" -ForegroundColor Cyan
    $savedPreference=$ErrorActionPreference
    $exitCode=1
    try {
        $ErrorActionPreference='Continue'
        & $program @parameters 2>&1 | ForEach-Object {"$_"} | Tee-Object -FilePath $log -Append
        $exitCode=$LASTEXITCODE
    } finally { $ErrorActionPreference=$savedPreference }
    if($exitCode -ne 0){ throw "$stage failed (exit $exitCode). Inspect $log" }
    Write-Host "PASS: $stage" -ForegroundColor Green
    return $log
}
try {
    $configureArgs=@('-S',$source,'-B',$build,'-G','Visual Studio 17 2022','-A','x64',
        '-DBUILD_TESTING=ON')
    if($VcpkgRoot){
        $toolchain=Join-Path $VcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
        if(!(Test-Path -LiteralPath $toolchain)){throw "vcpkg toolchain missing: $toolchain"}
        $configureArgs+=("-DCMAKE_TOOLCHAIN_FILE="+$toolchain)
    }
    if($Qt6Dir){$configureArgs+=("-DQt6_DIR="+$Qt6Dir)}
    if($OpenCASCADEDir){$configureArgs+=("-DOpenCASCADE_DIR="+$OpenCASCADEDir)}
    Invoke-Gate '01_CONFIGURE' 'cmake.exe' $configureArgs | Out-Null
    $state.nativeConfigure='PASS';Save-State
    Invoke-Gate '02_BUILD' 'cmake.exe' @('--build',$build,'--config','Release','--parallel',[string]$Jobs) | Out-Null
    $state.nativeBuild='PASS';Save-State
    $files=@(Get-ChildItem -LiteralPath $build -File -Filter 'CADWorkbench.exe' -Recurse)
    if($files.Count -ne 1){throw "Expected one built CADWorkbench.exe, found $($files.Count)."}
    $exe=$files[0].FullName
    $state.executable=$exe
    Invoke-Gate '03_TEST_DISCOVERY' 'ctest.exe' @('--test-dir',$build,'-C','Release','-N') | Out-Null
    $ctestList=Get-Content -LiteralPath (Join-Path $logs 'S33_03_TEST_DISCOVERY.log') -Raw
    $match=[regex]::Match($ctestList,'Total Tests:\s*(\d+)')
    if(!$match.Success){throw 'CTest did not report its discovered test count.'}
    $state.ctestCount=[int]$match.Groups[1].Value
    if($state.ctestCount -lt 130){throw "Only $($state.ctestCount) native CTests discovered; expected at least 130."}
    Invoke-Gate '04_CTEST' 'ctest.exe' @('--test-dir',$build,'-C','Release','--output-on-failure','--parallel',[string]$Jobs) | Out-Null
    $state.nativeCTest='PASS';Save-State
    if($SkipQtDeployment){$state.qtDeployment='SKIPPED_BY_USER'} else {
        $deploy=Get-Command 'windeployqt.exe' -ErrorAction SilentlyContinue
        if(!$deploy -and $Qt6Dir){
            $qtBin=Join-Path (Split-Path (Split-Path $Qt6Dir -Parent) -Parent) 'bin\windeployqt.exe'
            if(Test-Path -LiteralPath $qtBin){$deploy=Get-Item -LiteralPath $qtBin}
        }
        if($deploy){
            $deployPath=if($deploy.PSObject.Properties['Source']){$deploy.Source}else{$deploy.FullName}
            Invoke-Gate '05_QT_DEPLOY' $deployPath @('--release','--no-translations',$exe) | Out-Null
            $state.qtDeployment='PASS'
        } else {
            $state.qtDeployment='BLOCKED_NO_WINDEPLOYQT'
            Write-Warning 'windeployqt.exe unavailable. Native build/CTest passed but UI runtime deployment needs checking.'
        }
        Save-State
    }
    Write-Host ''
    Write-Host 'SPRINT 33 NATIVE BUILD AND CTEST: PASS' -ForegroundColor Green
    Write-Host "EXE: $exe"
    Write-Host "LOGS: $logs"
    Write-Host 'UI smoke and engineering acceptance are NOT YET PASSED.' -ForegroundColor Yellow
    Write-Host 'Use the separate S33 UI Test Pack to begin GUI acceptance on this executable.'
} catch {
    $state.errors=@($_.Exception.Message)
    Save-State
    Write-Host "STOPPED: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Evidence: $report"
    throw
}
