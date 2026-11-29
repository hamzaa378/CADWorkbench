# Mega B Pass 1 / Mega A continued closure

Predecessor: Mega A Pass 4, ZIP SHA-256 `47de272dd28c004066ea7671e0b93ccb00a977204afb5df93c7f34854ce227b9`. Its manifest is pinned in `VERIFY_SOURCE.py`. Scope preference: 70% assembly/mechanism development (Mega B), 30% remaining parametric/references (Mega A); approximate priority, not measured engineering hours.

## Implemented source changes

* Reviewed linear or world-Z circular component patterns: 2–32 occurrences including source, signed angular step, world-axis point, stable retained ordinal IDs, growth/shrink with staged review and single undo checkpoint. Reject repeated angular positions, out-of-range poses, incompatible history, independent copy edits, generated-machine receipts and positive-volume overlap. Existing linear receipt JSON remains compatible; circular uses `circular_z` [X,Y,Z,step]. Older readers may reject circular receipts. Source-family edit refresh uses the existing receipt dispatch; count changes occur in the separate pattern editor. No arbitrary-axis circular history, live-mate patterns, snapshot remapping or general auto-refresh.
* Reduced count: validate linked dependents and ordinary deletion constraints; refuse disappearance of drawing owners, sources, edge dimensions, GD&T and balloons, and refuse when a saved motion definition exists. Retained occurrence IDs remain unchanged. Unchanged pattern refresh now rechecks interference against the current scene without rewriting revisions.
* Nominal rack and pinion: revolute and prismatic siblings, explicit user-authored point on pitch line, perpendicular axes, pitch radius/offset tolerance, signed millimetres per degree, absolute current-coordinate anchors and persisted generic motion ratio. No tooth generation or geometric tooth contact, backlash, loading, or persistent pitch-point definition. Review again after axis/geometry changes. This is a reviewed kinematic link, not an always-active mate.
* Mega A: coordinated multi-loop edits check affected cylindrical anchors before commit; invalid witness rejects the staged edit. Drawing dependency detection includes balloons. Explicit cylindrical reassociation now refuses changed axis/radii while a saved generic motion definition exists. Does not automatically rebind live networks or solve all topology changes. Original boundary surface GUI blocker not retested.

## Verification

GCC: 116 portable executables passed; focused new test 6,463 assertions under GCC and Clang. Python regression run: 1,293 discovered, 1,290 passed, 3 skipped. Static source audit and 130 native CTest registrations retained. Native Windows compilation, Qt/OCCT application tests and all GUI cases are pending. New native tests cover pattern growth, shrink, undo/redo, circle persistence and rack ratio. New UI scenario covers circular preview cancellation, growth, shrink and reopen; the prior linear command and UI scenario remain. No claimed feature-parity percentage increase.

## Future native gate (deferred)

Use a fresh source and build location. Preserve Sprint 65 HF1 CompileFix1 and original scene files. The inherited gate retains its historical sprint-65 evidence schema, not a claim that the candidate is native verified.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaB_Pass1_S70_72_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaB_Pass1_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_B_PASS1_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
$build = Join-Path $downloads 'CADWorkbench_MegaB_Pass1_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $downloads ('MegaB_Pass1_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega_b_pass1.py --source $src --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Native UI acceptance incomplete; preserve evidence.' }
```

Next: geometry-aware live mate reassociation, jointed in-context edits, arbitrary-axis patterns, richer mechanical transmission receipts, and robot trajectory validation. Continue Mega A dependency and drawing repair improvements in parallel.
