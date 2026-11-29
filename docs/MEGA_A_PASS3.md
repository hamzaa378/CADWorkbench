# Mega A pass 3 — persistent multi-loop engineering

Status: cumulative source candidate, not native verified. Exact predecessor Pass 2 archive SHA-256 `783b5b9b5b70e88dad65f306db446d425012ef8defb47ed343133daacac6d357`; predecessor manifest `215131c01f54783bc3b59a0f85a34cb32b269c85a43a7f40d0376d2d5e612534`. Preserve the S65 HF1 CompileFix1 compiled baseline separately.

## Implementation

- Persist an outer constrained sketch and 1–8 inner constrained outlines, shared datum and extrusion depth, in `constrained-multi-loop-extrusion-v1` (schema v24). Create editable multi-loop from coordinates or the existing multiple-loop canvas command. Edit saved profiles through sequential canvases. The historical detached numeric command remains available. The current edit UI keeps the number of loops fixed.
- Stage edits, enforce clearance and complete subtraction, rebuild compatible feature stacks and linked sketch descendants, preview effects, and commit one undo transaction. Legacy index-only feature modifiers without witnessed anchors and registered component occurrences are conservatively blocked. Old single-profile and batch edit routes cannot silently drop inner outlines. Unchanged edits preserve revisions. General topology-changing reference replacement is not implemented.
- Save/reopen validates the persisted recipe and checks exact common-solid volume against stored geometry when the recipe token is current; altered equal-volume hole arrangements are rejected. Old readers may reject the new recipe type. Keep original files and use separate copies for candidate testing.
- Circular sweep-edge matching compares analytic circle center, axis, radius, span and directed sample points. Only uniquely matching unchanged analytic arcs are eligible. Ambiguous or changed arcs and arbitrary curves remain unsupported. The portable matcher was tested; native sweep recovery remains unexecuted.
- Optional coordinated drawing repair stages witnessed-edge repair and unissued sheet refresh for up to 12 affected drawing owners before committing the sketch edit. Unrelated owners, unresolved witnesses or stale GD&T references reject the combined operation. This is not drawing approval or a manufacturing release. Live assembly mate solving remains outside this transaction.
- New native regression assertions cover persistence, linked extrusion, no-op, rejection, preview, rollback, undo/redo, drawing repair and tampered equal-volume hole geometry. Six candidate UI scenarios, including the inherited five, are provided. Native application compilation and these tests have not been executed.

## Verification

See `MEGA_A_PASS3_RESULTS.json`. All inherited native CTest registrations retained (130). Portable tests and independent Python OCP geometry checks do not establish application-level native acceptance. Original S65 boundary selection blocker remains open. No measured overall parity percentage is assigned.

## Native gate (when consolidated source is ready, not immediately)

From a fresh PowerShell, extract into a new folder and never overwrite the prior compiled baseline. Adjust dependency paths to your existing installation.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaA_Pass3_S66_69_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaA_Pass3_Source'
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
$build = Join-Path $downloads 'CADWorkbench_MegaA_Pass3_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $downloads ('MegaA_Pass3_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega_a_pass3.py --source $src --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Native UI acceptance incomplete; preserve evidence.' }
```

The future native run needs MSVC, Qt6, OCCT, vcpkg and prior UI harness dependencies. The wrapper uses the old S65 metadata schema but a new executable and source manifest. Native CTests remain 130. Pass 1–3 tests are not substitutes for the legacy comprehensive UI suite.

## Continuation

Next: coordinated upstream topology and downstream reference replacement, richer persistent-loop editing, general drawing and assembly reassociation, industrial joint and geometry workflows. Begin Mega B overlap where safe; do not overwrite or rebuild the protected baseline yet.
