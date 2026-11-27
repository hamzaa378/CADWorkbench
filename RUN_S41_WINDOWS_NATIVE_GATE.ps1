<# Build in a fresh directory using known-good Sprint 33 / Sprint 16 dependencies.
No package installation, no modification of older build or source. UI tests are separate. #>
[CmdletBinding()]
param(
 [string]$PreviousBuild = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S33_OldDeps_20261122_231806'),
 [string]$DependencyPrefix = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'),
 [string]$VcpkgRoot = 'C:\vcpkg',
 [string]$Python = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_UI_Python313\Scripts\python.exe'),
 [string]$BuildRoot = (Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_S41_NativeBuild'),
 [ValidateRange(1,16)][int]$Jobs = 4
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$source=[IO.Path]::GetFullPath($PSScriptRoot).TrimEnd('\')
$build=[IO.Path]::GetFullPath($BuildRoot).TrimEnd('\')
$old=[IO.Path]::GetFullPath($PreviousBuild).TrimEnd('\')
$dep=[IO.Path]::GetFullPath($DependencyPrefix).TrimEnd('\')
if(Test-Path -LiteralPath $build){throw "Refusing to reuse existing build folder: $build"}
foreach($protected in @($source,$old,$dep,[IO.Path]::GetFullPath($VcpkgRoot).TrimEnd('\'))){
 if($build -eq $protected -or $build.StartsWith($protected+'\',[StringComparison]::OrdinalIgnoreCase) -or $protected.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Build path overlaps a protected source/dependency/build path.'}
}
$cache=Join-Path $old 'CMakeCache.txt'
$toolchain=Join-Path $VcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
$qt=Join-Path $dep 'share\Qt6'
$occt=Join-Path $dep 'share\opencascade'
$bin=Join-Path $dep 'bin'
$plugins=Join-Path $dep 'Qt6\plugins'
foreach($p in @($cache,$toolchain,$qt,$occt,$bin,$Python,(Join-Path $dep 'include\ft2build.h'),(Join-Path $dep 'lib\freetype.lib'),(Join-Path $plugins 'platforms\qwindows.dll'))){if(!(Test-Path -LiteralPath $p)){throw "Missing known dependency: $p"}}
foreach($tool in @('cmake.exe','ctest.exe')){if(!(Get-Command $tool -ErrorAction SilentlyContinue)){throw "Missing $tool on PATH."}}
$generatorLine=Get-Content -LiteralPath $cache | Where-Object {$_ -match '^CMAKE_GENERATOR:INTERNAL='} | Select-Object -First 1
if(!$generatorLine){throw 'Cannot recover generator from previous known-good cache.'}
$generator=($generatorLine -split '=',2)[1]
if($generator -notmatch '^Visual Studio (17|18) '){throw "Unexpected generator: $generator"}
$env:PYTHONUTF8='1';$env:PYTHONDONTWRITEBYTECODE='1'
$env:PATH="$bin;$env:PATH";$env:QT_PLUGIN_PATH=$plugins
$env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $plugins 'platforms'
Set-Location -LiteralPath $source
& $Python -B '.\tools\verify_s41_source_only.py'
if($LASTEXITCODE -ne 0){throw 'Source verification failed.'}
& $Python -B '.\tools\preflight_major_build.py' --root .
if($LASTEXITCODE -ne 0){throw 'Native build preflight failed.'}
New-Item -ItemType Directory -Path $build -ErrorAction Stop | Out-Null
$evidence=Join-Path $build 'S41_EVIDENCE';New-Item -ItemType Directory -Path $evidence | Out-Null
$report=Join-Path $evidence 'S41_NATIVE_GATE.json'
$state=[ordered]@{schema='cadworkbench-s41-native-v1';source=$source;build=$build;sourceManifestSha256=(Get-FileHash -LiteralPath (Join-Path $source 'SHA256SUMS.txt') -Algorithm SHA256).Hash.ToLowerInvariant();previousBuild=$old;dependencyPrefix=$dep;runtimeBin=$bin;qtPluginPath=$plugins;generator=$generator;nativeConfigure='NOT_RUN';nativeBuild='NOT_RUN';nativeCTest='NOT_RUN';ctestCount=0;executable='';executableSha256='';guiAcceptance='NOT_RUN';errors=@()}
function Save-State { $state|ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $report -Encoding UTF8 }
function Invoke-Step([string]$name,[string]$program,[string[]]$parameters){
 $log=Join-Path $evidence ($name+'.log');Write-Host "RUN $name" -ForegroundColor Cyan
 $saved=$ErrorActionPreference
 try{$ErrorActionPreference='Continue';& $program @parameters 2>&1 | ForEach-Object {"$_"} | Tee-Object -FilePath $log; $code=$LASTEXITCODE}finally{$ErrorActionPreference=$saved}
 if($code -ne 0){throw "$name failed ($code), inspect $log"}
}
Save-State
try{
 $argsConfigure=@('-S',$source,'-B',$build,'-G',$generator,'-A','x64',"-DCMAKE_TOOLCHAIN_FILE=$toolchain",'-DVCPKG_MANIFEST_MODE=OFF','-DVCPKG_MANIFEST_INSTALL=OFF',"-DVCPKG_INSTALLED_DIR=$(Split-Path $dep -Parent)",'-DVCPKG_TARGET_TRIPLET=x64-windows',"-DCMAKE_PREFIX_PATH=$dep", "-DQt6_DIR=$qt","-DOpenCASCADE_DIR=$occt", "-DFREETYPE_INCLUDE_DIR_ft2build=$(Join-Path $dep 'include')", "-DFREETYPE_INCLUDE_DIR_freetype2=$(Join-Path $dep 'include')", "-DFREETYPE_LIBRARY_RELEASE=$(Join-Path $dep 'lib\freetype.lib')",'-DBUILD_TESTING=ON')
 Invoke-Step '01_CONFIGURE' 'cmake.exe' $argsConfigure;$state.nativeConfigure='PASS';Save-State
 Invoke-Step '02_BUILD' 'cmake.exe' @('--build',$build,'--config','Release','--parallel',[string]$Jobs);$state.nativeBuild='PASS';Save-State
 $exe=Join-Path $build 'Release\CADWorkbench.exe';if(!(Test-Path -LiteralPath $exe)){throw "Missing built executable $exe"}
 $state.executable=$exe;$state.executableSha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant();Save-State
 Invoke-Step '03_DISCOVERY' 'ctest.exe' @('--test-dir',$build,'-C','Release','-N')
 $discovery=Get-Content -LiteralPath (Join-Path $evidence '03_DISCOVERY.log') -Raw
 $count=[regex]::Match($discovery,'Total Tests:\s*(\d+)');if(!$count.Success){throw 'CTest did not report test count.'};$state.ctestCount=[int]$count.Groups[1].Value
 if($state.ctestCount -ne 130){throw "Expected 130 native registrations, got $($state.ctestCount)"}
 Invoke-Step '04_CTEST' 'ctest.exe' @('--test-dir',$build,'-C','Release','--output-on-failure','--no-tests=error','--parallel',[string]$Jobs,'--output-junit',(Join-Path $evidence 'ctest.xml'))
 $ctestText=Get-Content -LiteralPath (Join-Path $evidence '04_CTEST.log') -Raw
 if($ctestText -notmatch '100% tests passed,\s*0 tests failed out of 130'){throw 'CTest did not report all 130 tests passed.'}
 $state.nativeCTest='PASS';Save-State
 Write-Host 'SPRINT 41 NATIVE BUILD AND 130 CTESTS: PASS' -ForegroundColor Green
 Write-Host "Evidence: $report";Write-Host 'Next: use the separate Sprint 41 UI pack on the active desktop.' -ForegroundColor Yellow
}catch{$state.errors=@($_.Exception.Message);Save-State;throw}
