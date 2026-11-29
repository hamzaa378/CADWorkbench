[CmdletBinding()]
param(
    [string]$VcpkgRoot = $env:VCPKG_ROOT,
    [string]$Python = "python.exe",
    [string]$ExistingDependencyPrefix = '',
    [string]$BuildRoot = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_HF1_NativeBuild'),
    [string]$Generator = 'Visual Studio 18 2026',
    [ValidateRange(1,16)][int]$Jobs = 1,
    [switch]$ResumeFailedBuild
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$source = [IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')
$build = [IO.Path]::GetFullPath($BuildRoot).TrimEnd('\')
if ([string]::IsNullOrWhiteSpace($VcpkgRoot)) { throw 'Set VCPKG_ROOT to a bootstrapped vcpkg checkout.' }
$vcpkg = [IO.Path]::GetFullPath($VcpkgRoot).TrimEnd('\')
$toolchain = Join-Path $vcpkg 'scripts\buildsystems\vcpkg.cmake'
if (!(Test-Path -LiteralPath $toolchain) -or !(Test-Path -LiteralPath (Join-Path $vcpkg 'vcpkg.exe'))) { throw 'Missing vcpkg executable/toolchain.' }
# Permit the dedicated repository-root build folder; otherwise require an external build tree.
$defaultBuild = Join-Path $source 'build'
if ($build -eq $source -or $source.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase) -or ($build.StartsWith($source+'\',[StringComparison]::OrdinalIgnoreCase) -and $build -ne $defaultBuild)) { throw 'BuildRoot must be the dedicated build folder or outside the repository.' }
$protected = @((Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_Source'),$vcpkg,$source,(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S41_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint41_Major_Source'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_NativeBuild'),(Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S51_Source'))
if (!$ExistingDependencyPrefix) { throw 'Sprint65 requires the existing verified dependency prefix; do not modify dependencies.' }
if ($ExistingDependencyPrefix) {
    $dep = [IO.Path]::GetFullPath($ExistingDependencyPrefix).TrimEnd('\')
    $protected += $dep
} else { $dep = Join-Path $build 'vcpkg_installed\x64-windows' }
foreach ($p in $protected) {
    if ($build -eq $p -or $build.StartsWith($p+'\',[StringComparison]::OrdinalIgnoreCase) -or $p.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase)) { throw "Build directory overlaps protected directory: $p" }
}
if ($ResumeFailedBuild) {
    $expectedSource = Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_HF1_Source'
    $expectedBuild = Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S65_HF1_NativeBuild'
    if ($source -ne $expectedSource -or $build -ne $expectedBuild) { throw 'Resume restricted to the failed HF1 directories.' }
    $oldGate = Join-Path $build 'verification\gate.json'
    $previous = Get-Content -LiteralPath $oldGate -Raw | ConvertFrom-Json
    if ($previous.schema -ne 'cadworkbench-github-native-build-v1' -or $previous.sprint -ne 65 -or $previous.sourceManifestSha256 -ne '6ff5bfc642cbc78fe6a0f3a18c266d9f56334f63a00ffbd091f6f47ec7932203' -or $previous.nativeConfigure -ne 'PASS' -or $previous.nativeBuild -ne 'NOT_RUN' -or $previous.nativeCTest -ne 'NOT_RUN' -or $previous.error -notmatch '^02_BUILD failed \(1\)' -or $previous.generator -ne $Generator) { throw 'Not the reviewed failed HF1 gate.' }
    $cache = Get-Content -LiteralPath (Join-Path $build 'CMakeCache.txt') -Raw
    $cachedSource = [regex]::Match($cache,'(?m)^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)\r?$').Groups[1].Value.Trim()
    if (!$cachedSource -or [IO.Path]::GetFullPath($cachedSource) -ne $source) { throw 'Existing CMake cache belongs to a different source.' }
    $failedLog = Get-Content -LiteralPath (Join-Path $build 'verification\02_BUILD.log') -Raw
    if ($failedLog -notmatch 'surface_modeling_tests\.cpp.*error C2374.*preserved' -or $failedLog -notmatch 'surface_modeling_tests\.cpp.*error C2086.*preserved') { throw 'Reviewed duplicate declaration errors not found.' }
} elseif (Test-Path -LiteralPath $build) { throw "Refusing to overwrite existing build: $build. Choose a new -BuildRoot." }
foreach ($cmd in @('cmake.exe','ctest.exe',$Python)) { if (!(Get-Command $cmd -ErrorAction SilentlyContinue)) { throw "Missing $cmd on PATH." } }
$manifest = Join-Path $source 'SHA256SUMS.txt'
$hash = (Get-FileHash -LiteralPath $manifest -Algorithm SHA256).Hash.ToLowerInvariant()
& $Python -B (Join-Path $source 'VERIFY_SOURCE.py')
if ($LASTEXITCODE -ne 0) { throw 'Flat-layout source verification failed.' }
$env:PYTHONUTF8 = '1'; $env:PYTHONDONTWRITEBYTECODE = '1'
if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { throw 'Close all CADWorkbench windows before native build.' }
& $Python -B (Join-Path $source 'tools\preflight_major_build.py') --root $source
if ($LASTEXITCODE -ne 0) { throw 'Source preflight failed.' }
& $Python -B (Join-Path $source 'tools\verify_130_tests.py')
if ($LASTEXITCODE -ne 0) { throw 'CTest inventory preflight failed.' }
$configure = @('-S',$source,'-B',$build,'-G',$Generator,'-A','x64',"-DCMAKE_TOOLCHAIN_FILE=$toolchain",'-DVCPKG_TARGET_TRIPLET=x64-windows','-DBUILD_TESTING=ON')
if ($ExistingDependencyPrefix) {
    foreach ($p in @('share\Qt6','share\opencascade','bin','include\ft2build.h','lib\freetype.lib','Qt6\plugins\platforms\qwindows.dll')) {
        if (!(Test-Path -LiteralPath (Join-Path $dep $p))) { throw "Missing dependency item: $p" }
    }
    $configure += @('-DVCPKG_MANIFEST_MODE=OFF','-DVCPKG_MANIFEST_INSTALL=OFF',"-DVCPKG_INSTALLED_DIR=$(Split-Path $dep -Parent)","-DCMAKE_PREFIX_PATH=$dep", "-DQt6_DIR=$(Join-Path $dep 'share\Qt6')", "-DOpenCASCADE_DIR=$(Join-Path $dep 'share\opencascade')", "-DFREETYPE_INCLUDE_DIR_ft2build=$(Join-Path $dep 'include')", "-DFREETYPE_INCLUDE_DIR_freetype2=$(Join-Path $dep 'include')", "-DFREETYPE_LIBRARY_RELEASE=$(Join-Path $dep 'lib\freetype.lib')")
}
$evidence = Join-Path $build 'verification'
if ($ResumeFailedBuild) {
    $archive = Join-Path $build ('verification_failed_HF1_'+(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6))
    Move-Item -LiteralPath $evidence -Destination $archive
    Write-Host "Original failed evidence preserved: $archive"
}
New-Item -ItemType Directory -Path $evidence -Force | Out-Null
$state = [ordered]@{schema='cadworkbench-github-native-build-v1';sprint=65;sourceManifestSha256=$hash;historicalHf1ManifestSha256='f5a858233b6ad79388165f7d39de4a2670f51aa7ee8523836526464806e13b8d';generator=$Generator;nativeConfigure='NOT_RUN';nativeBuild='NOT_RUN';nativeCTest='NOT_RUN';ctestCount=0;fixtureIndexSha256='';executable='';executableSha256='';runtimeBin='';qtPluginPath='';guiAcceptance='NOT_RUN';error=''}
function Save-State { $state | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $evidence 'gate.json') -Encoding UTF8 }
function Run-Step([string]$name,[string]$program,[string[]]$parameters) {
    Write-Host "RUN $name" -ForegroundColor Cyan
    $oldPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $program @parameters 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath (Join-Path $evidence ($name+'.log'))
        $code = $LASTEXITCODE
    } finally { $ErrorActionPreference = $oldPreference }
    if ($code -ne 0) { throw "$name failed ($code). Review the log in $evidence" }
}
Save-State
try {
    Run-Step '01_CONFIGURE' 'cmake.exe' $configure
    $state.nativeConfigure='PASS'; Save-State
    $bin=Join-Path $dep 'bin'; $plugins=Join-Path $dep 'Qt6\plugins'
    if (!(Test-Path -LiteralPath (Join-Path $plugins 'platforms\qwindows.dll'))) {
        $plugins = Join-Path $dep 'plugins'
    }
    if (!(Test-Path -LiteralPath (Join-Path $plugins 'platforms\qwindows.dll')) -or !(Test-Path -LiteralPath $bin)) { throw 'Qt runtime or platform plugin not found in dependency prefix.' }
    $env:PATH = "$bin;$env:PATH"; $env:QT_PLUGIN_PATH=$plugins; $env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $plugins 'platforms'
    $state.runtimeBin=$bin; $state.qtPluginPath=$plugins; Save-State
    Run-Step '02_BUILD' 'cmake.exe' @('--build',$build,'--config','Release','--parallel',[string]$Jobs)
    $state.nativeBuild='PASS'
    $exe=Join-Path $build 'Release\CADWorkbench.exe'
    if (!(Test-Path -LiteralPath $exe)) { throw 'Missing built application.' }
    $state.executable=$exe; $state.executableSha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant(); Save-State
    Run-Step '03_DISCOVERY' 'ctest.exe' @('--test-dir',$build,'-C','Release','-N')
    $match=[regex]::Match((Get-Content -LiteralPath (Join-Path $evidence '03_DISCOVERY.log') -Raw),'Total Tests:\s*(\d+)')
    if (!$match.Success -or [int]$match.Groups[1].Value -ne 130) { throw 'Expected exactly 130 native CTests.' }
    $state.ctestCount=130; Save-State
    $fixtureDir=Join-Path $evidence 'ui_fixtures'
    New-Item -ItemType Directory -Path $fixtureDir | Out-Null
    $previousFixture=$env:CADWORKBENCH_S65_FIXTURE_DIR
    try {
        $env:CADWORKBENCH_S65_FIXTURE_DIR=$fixtureDir
    Run-Step '04_CTEST' 'ctest.exe' @('--test-dir',$build,'-C','Release','--output-on-failure','--no-tests=error','--parallel',[string]$Jobs,'--output-junit',(Join-Path $evidence 'ctest.xml'))
    } finally { $env:CADWORKBENCH_S65_FIXTURE_DIR=$previousFixture }
    $fixtureIndex=Join-Path $evidence 'fixture_index.json'
    & $Python -B (Join-Path $source 'tools\s65_delta_ui\fixtures65.py') $fixtureDir $fixtureIndex
    if ($LASTEXITCODE -ne 0) { throw 'Native fixture generation did not complete.' }
    $state.fixtureIndexSha256=(Get-FileHash -LiteralPath $fixtureIndex -Algorithm SHA256).Hash.ToLowerInvariant(); Save-State

    if ((Get-Content -LiteralPath (Join-Path $evidence '04_CTEST.log') -Raw) -notmatch '100% tests passed(?:,\s*0 tests failed)? out of 130\b') { throw 'CTest summary did not establish 130 passes.' }
    & $Python -B (Join-Path $source 'tools\s65_delta_ui\verify_native65.py') (Join-Path $evidence '03_DISCOVERY.log') (Join-Path $evidence 'ctest.xml')
    if ($LASTEXITCODE -ne 0) { throw 'JUnit report did not establish 130 completed passing CTests.' }
    & $Python -B (Join-Path $source 'VERIFY_SOURCE.py')
    if ($LASTEXITCODE -ne 0 -or (Get-FileHash -LiteralPath $manifest -Algorithm SHA256).Hash.ToLowerInvariant() -ne $hash -or (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant() -ne $state.executableSha256) { throw 'Source or executable changed during native testing.' }
    $state.nativeCTest='PASS'; Save-State
    Write-Host 'PASS: fresh native build and 130 CTests. GUI acceptance remains separate.' -ForegroundColor Green
    Write-Host "Executable: $exe"
} catch { $state.error=$_.Exception.Message; Save-State; throw }
