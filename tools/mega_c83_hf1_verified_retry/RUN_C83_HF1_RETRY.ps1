[CmdletBinding()]
param(
    [string]$Downloads=(Join-Path $env:USERPROFILE 'Downloads')
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$source=Join-Path $Downloads 'CADWorkbench_MegaC_C83_Source_20261129_222831'
$build=Join-Path $Downloads 'CADWorkbench_MegaC_C83_NativeBuild_20261129_222831'
$python=Join-Path $Downloads 'CADWorkbench_UI_Python313\Scripts\python.exe'
$gate=Join-Path $build 'verification\gate.json'
$exe=Join-Path $build 'Release\CADWorkbench.exe'
$protected=Join-Path $Downloads 'CADWorkbench_MegaAB_Final_NativeBuild_20261129_140656\Release\CADWorkbench.exe'
$evidence=Join-Path $Downloads 'CADWorkbench_MegaC83_UI_Evidence'
$baseline=Join-Path $evidence 'MegaC83_20261129_223654_697c82_all.zip'
$manifest=Join-Path $source 'SHA256SUMS.txt'
function Assert-Hash([string]$Path,[string]$Expected) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing file: $Path" }
    $actual=(Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $Expected) { throw "SHA256 mismatch: $Path" }
}
$nativeExpected='d12ead8ad52eaf1b76a51c8852493134392e5e2cd08161cff7920d387597882b'
$protectedExpected='1e67340ba52bda834281f5ab62100b3efc46a9aafb0f6aaf55db6b9021535bf8'
Assert-Hash $exe $nativeExpected
Assert-Hash $protected $protectedExpected
Assert-Hash $manifest '498d59117269360a8b4fb7333724d01f7ec67ca8686174996f92af0a4ebd875a'
Assert-Hash $baseline '7902c60f0743551f6ef6a7bbd22cf4e41330024a8f33ea8e8b2c96e8d402399d'
foreach ($file in @($gate,$python)) { if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing file: $file" } }
if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { throw 'Close CADWorkbench before running the focused gate.' }
$env:PYTHONUTF8='1'; $env:PYTHONDONTWRITEBYTECODE='1'
& $python -B (Join-Path $PSScriptRoot 'test_c83_hf1.py') --source $source --baseline $baseline
if ($LASTEXITCODE -ne 0) { throw 'HF1 offline self-tests failed.' }
$stamp=(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)
$out=Join-Path $evidence "MegaC83_HF1_$stamp"
$merged=Join-Path $evidence "MegaC83_HF1_Merged_$stamp.json"
try {
    & $python -B (Join-Path $PSScriptRoot 'retry_c83_hf1.py') --source $source --gate $gate --output $out --allow-active-desktop --only D53_package_roundtrip C83_linked_slots C83_variable_fillet_edit
    $retryExit=$LASTEXITCODE
    Write-Host "HF1 retry exit: $retryExit"
    if ($retryExit -notin @(0,3)) { throw 'Retry runner did not finish; upload console output and any diagnostics.' }
    $retry="$out.zip"
    if (!(Test-Path -LiteralPath $retry -PathType Leaf)) { throw 'Retry evidence ZIP missing.' }
    & $python -B (Join-Path $PSScriptRoot 'merge_c83_hf1.py') --source $source --baseline $baseline --retry $retry --output $merged
    $mergeExit=$LASTEXITCODE
    Write-Host "HF1 merge exit: $mergeExit"
    Write-Host "RETRY EVIDENCE: $retry" -ForegroundColor Cyan
    Write-Host "MERGED REPORT: $merged" -ForegroundColor Cyan
    if ($mergeExit -notin @(0,3)) { throw 'Evidence merge failed.' }
    if ($mergeExit -eq 3) { Write-Warning 'Some focused tests remain incomplete. Upload both files before further changes.' }
} finally {
    Assert-Hash $exe $nativeExpected
    Assert-Hash $protected $protectedExpected
    Assert-Hash $manifest '498d59117269360a8b4fb7333724d01f7ec67ca8686174996f92af0a4ebd875a'
    Write-Host 'C83 AND PROTECTED A+B EXECUTABLES UNCHANGED' -ForegroundColor Green
}
