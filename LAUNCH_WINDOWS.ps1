[CmdletBinding()]
param([string]$BuildRoot=(Join-Path $PSScriptRoot 'build'))
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$build=[IO.Path]::GetFullPath($BuildRoot)
$gate=Get-Content -LiteralPath (Join-Path $build 'verification\gate.json') -Raw | ConvertFrom-Json
if ($gate.schema -ne 'cadworkbench-github-native-build-v1' -or $gate.nativeConfigure -ne 'PASS' -or $gate.nativeBuild -ne 'PASS' -or $gate.nativeCTest -ne 'PASS' -or $gate.ctestCount -ne 130) { throw 'Successful native gate required.' }
$exe=Join-Path $build 'Release\CADWorkbench.exe'
if ($exe -ne $gate.executable -or (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant() -ne $gate.executableSha256) { throw 'Executable does not match local native gate.' }
if (!(Test-Path -LiteralPath $gate.runtimeBin) -or !(Test-Path -LiteralPath (Join-Path $gate.qtPluginPath 'platforms\qwindows.dll'))) { throw 'Recorded dependency runtime not found.' }
$env:PATH="$($gate.runtimeBin);$env:PATH"; $env:QT_PLUGIN_PATH=$gate.qtPluginPath; $env:QT_QPA_PLATFORM_PLUGIN_PATH=Join-Path $gate.qtPluginPath 'platforms'
Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe -Parent)
