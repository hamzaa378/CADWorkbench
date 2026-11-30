$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$downloads=Join-Path $env:USERPROFILE 'Downloads'
$source=Join-Path $downloads 'CADWorkbench_MegaD_D90_Source_20261130_162027'
$build=Join-Path $downloads 'CADWorkbench_MegaD_D90_NativeBuild_20261130_162027'
$python=Join-Path $downloads 'CADWorkbench_UI_Python313\Scripts\python.exe'
$gate=Join-Path $build 'verification\gate.json'
$exe=Join-Path $build 'Release\CADWorkbench.exe'
$protected=Join-Path $downloads 'CADWorkbench_MegaC_C83_NativeBuild_20261129_222831\Release\CADWorkbench.exe'
$ev=Join-Path $downloads 'CADWorkbench_MegaD90_UI_Evidence'
$base=Join-Path $ev 'MegaD90_20261130_163736_b1d0a7_all.zip'
function Assert-Hash([string]$path,[string]$expected) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) {throw "Missing: $path"}
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) {throw "Hash mismatch: $path"}
}
function Assert-Protected {
    Assert-Hash $exe '0afebb9c17f78f2fdabf76689214d305d60ed82b3505c7a2100134d29eca661c'
    Assert-Hash $protected 'd12ead8ad52eaf1b76a51c8852493134392e5e2cd08161cff7920d387597882b'
}
Assert-Protected
Assert-Hash $base 'af807734107bd6fad29a689af7a928840e8594e1c2fd77643ebf94d5826046c8'
Assert-Hash (Join-Path $source 'SHA256SUMS.txt') '1228d8ba2e2cc50974c52a82cc8d5e751d78cd9e410986a36984134cebfd5b22'
if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) {throw 'Close CADWorkbench before retry.'}
$env:PYTHONUTF8='1';$env:PYTHONDONTWRITEBYTECODE='1'
Set-Location -LiteralPath $source
& $python -B (Join-Path $PSScriptRoot 'test_d90_hf1.py') --source $source --base $base
if ($LASTEXITCODE -ne 0) {throw 'HF1 self-tests failed'}
$tag=(Get-Date -Format 'yyyyMMdd_HHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,6)
$out=Join-Path $ev ('MegaD90_HF1_'+$tag)
$merged=Join-Path $ev ('MegaD90_HF1_Merged_'+$tag+'.json')
try {
    & $python -B (Join-Path $PSScriptRoot 'retry_d90_hf1.py') --source $source --gate $gate --output $out --allow-active-desktop --only D90_rectangular_pocket D90_nominal_datum
    $retryExit=$LASTEXITCODE
    Write-Host "HF1 retry exit: $retryExit"
    if (!(Test-Path -LiteralPath "$out.zip")) {throw 'No retry archive produced; preserve console.'}
    & $python -B (Join-Path $PSScriptRoot 'merge_d90_hf1.py') --source $source --base $base --retry "$out.zip" --output $merged
    $mergeExit=$LASTEXITCODE
    Write-Host "HF1 merge exit: $mergeExit"
    Write-Host "RETRY EVIDENCE: $out.zip"
    Write-Host "MERGED REPORT: $merged"
    if ($retryExit -ne 0 -or $mergeExit -ne 0) {throw 'HF1 incomplete: upload evidence, do not rebuild.'}
} finally {
    Assert-Protected
    Write-Host 'D90 AND PROTECTED C83 EXECUTABLES UNCHANGED' -ForegroundColor Green
}
