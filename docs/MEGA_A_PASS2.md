# Mega A pass 2 — reviewed sketch and reference engineering

Status: source candidate, not native verified. Based on exact Pass 1 ZIP SHA-256 `2e9e9cdadecad632219e245b81764fbc9c0d8ba7f6bfb1dc7e20b5a4e15aff98` and manifest SHA-256 `aecb3e2970a947d4d5bf66a270b8a4f20edb299576a962eca76887bb100ce013`. Preserve Sprint 65 HF1 CompileFix1 and Pass 1 archives separately.

## Implementation

- SceneDocument preserves the persisted sketch datum when callers omit an explicit plane. The existing explicit-plane overload still permits intentional relocation. This repairs a real defect in numeric dimension, relationship and circle editing of offset/rotated sketches. Circle deletion now retains any shared arc midpoint or spline control point.
- Edit > Review selected sketch batch: edit 1–16 current saved sketch roots on the canvas, stage all roots and linked descendants together, review changed bodies and newly stale drawing/annotation/assembly impacts, explicitly acknowledge impacts, commit through the existing hashed `prepareReviewedSketchBatch` / `commitReviewedSketchBatch` protocol. Cancel or failure leaves the model unchanged. Topology-changing edits are rejected by the existing batch policy; not a general topological rebind solver.
- Create > Replace tracked profile references: select a section, path edge or Boolean target row, explicitly choose a current body and a bounded exact traversal entry with geometric measurements, preview the replacement plus all dependent geometry, commit in one undo step. No automatic reuse of stale indices. Loft sections with explicit inner-bore permutations require the expert definition editor to review correspondence together. This permits changing existing references to other available geometry, not coordinated upstream topology-changing edits that have already rolled back.
- Create > Sketch multiple loops on canvas: author an outer profile and 1–8 independent inner outlines using the existing line/arc/Bezier/circular-cutout canvas. Shared datum/depth required. The output is an independent solid, not persisted multi-loop editable history. Inner boundaries must have positive clearance from existing edges; contact and volume-loss ambiguity reject. Exact B-rep subtraction and single-solid validation remain authoritative. Numerical policy rejects unresolvable small cuts; it may conservatively reject valid near-tangent or very small features. No new scene schema.
- Native regression additions cover rotated datum preservation, explicit relocation, no-op and undo, touching and clear cutouts, exact replacement preview/commit and persistence. Windows UI runner includes two earlier Pass 1 scenarios and three Pass 2 scenarios (batch, rebind, multi-loop cancellation). The latter is a cancellation test, not successful multi-loop canvas creation proof.

## Verification

See `MEGA_A_PASS2_RESULTS.json`. Portable C++ and independent OCP checks are not native application builds. Original S65 boundary selection remains unresolved until native acceptance. No measured overall parity percentage is assigned.

## Native gate (when consolidated source is ready, not immediately)

From a fresh PowerShell, extract into a new folder and never overwrite the prior compiled baseline. Adjust dependency paths to your existing installation.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaA_Pass2_S66_69_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaA_Pass2_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_A_PASS2_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
$build = Join-Path $downloads 'CADWorkbench_MegaA_Pass2_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $downloads ('MegaA_Pass2_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega_a_pass2.py --source $src --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Native UI acceptance incomplete; preserve evidence.' }
```

The future native run needs MSVC, Qt6, OCCT, vcpkg and prior UI harness dependencies. The wrapper uses the old S65 metadata schema but a new executable and source manifest. Native CTests remain 130. Pass 1 and 2 tests are not substitutes for the legacy comprehensive UI suite.

## Continuation

Advance to the remaining Mega A tasks and Mega B overlap: persisted mixed multi-loop history, jointly reviewed source geometry and changed topology references, more general curved-path recovery, integrated drawing reattachment, and actual assembly geometry/joint workflows. Current batch review flags engineering impacts but does not repair/approve drawings or solve live mates. Maintain the compiled S65 baseline until a candidate passes the consolidated native gate.
