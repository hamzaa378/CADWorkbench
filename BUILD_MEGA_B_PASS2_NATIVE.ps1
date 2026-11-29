[CmdletBinding()]
param(
    [string]$VcpkgRoot=$env:VCPKG_ROOT,
    [Parameter(Mandatory=$true)][string]$ExistingDependencyPrefix,
    [string]$Python='python.exe',
    [string]$Generator='Visual Studio 18 2026',
    [ValidateRange(1,16)][int]$Jobs=4
)
$ErrorActionPreference='Stop'
# Reuse the reviewed S65 gate without permitting resume or overwriting any
# earlier executable. Its historical sprint=65 schema is retained by design.
$root=Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaB_Pass2_NativeBuild'
if(Test-Path -LiteralPath $root){throw 'Candidate build already exists. Preserve it; do not overwrite.'}
& (Join-Path $PSScriptRoot 'BUILD_S65_NATIVE.ps1') -VcpkgRoot $VcpkgRoot -ExistingDependencyPrefix $ExistingDependencyPrefix -Python $Python -Generator $Generator -BuildRoot $root -Jobs $Jobs
if(!$?){throw 'Mega B native gate failed.'}
