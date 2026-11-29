# Mega A Pass 4 — coordinated engineering and assembly closure candidate

Predecessor: Mega A Pass 3 archive SHA-256 `4dd8a41642d975850427d81e6986ccbd9737a528ffa8d19efde371f642e3f04c`. Its original manifest is archived and pinned. Protected native executable remains S65 HF1 CompileFix1; original boundary-selection UI blocker has not been retested. This is cumulative source, not a verified native release.

## Implemented source scope and limitations

- **Coordinated topology edits:** constrained root edits stage compatible downstream tracked profiles. For a previously current face or edge where unchanged matching fails, explicitly choose from the rebuilt source inventory. Commit only the reviewed staged geometry. Cancellation, invalid references and stale revisions fail closed. Not a universal topological naming engine: legacy index-only modifiers, explicit loft bore mappings, already stale references and incompatible history remain blocked.
- **Saved loops:** add/remove 0–8 inner outlines, including conversion to an ordinary one-loop constrained recipe and adding cutouts back later. Maintain datum and depth. Existing mixed sketch canvas is reused; no new solver.
- **Cylindrical anchors:** two coaxial cylindrical faces on solid local components provide a persistent tree revolute axis/radius witness. Saved analytic witnesses checked before joint drive. Explicit reassociation preserves the same parent and existing pose; changing the axis line requires zero angle. Radius-only repair on the same axis line may retain a nonzero angle. Multiple trimmed segments on the same analytic cylinder are equivalent. General live mates and generated-machine receipts are excluded. Not a fit or load calculation; stale anchors require user action.
- **In-context component editing:** local, untransformed constrained definition source can stage all free ordinary occurrences, or a reviewed linear pattern family, with preserved IDs. Mixed ordinary/pattern families, linked pattern-member dependents, external families, joints and live networks are excluded. Source update and family changes commit together. No generic in-place editing in a driven pose.
- **Linear patterns:** save the source/member geometry revision tokens, ordinal, fixed count (2–32 including source) and world XYZ spacing. Preview and commit exact positive-volume overlap review; refresh after source edits and preserve member IDs. Explicit refresh, not a general automatic pattern solver; count change, circular pattern history, snapshot remapping and partial member deletion are excluded. Independently changed output is rejected on refresh.
- **Gear/shaft/bearing workflow:** cylindrical joint command and nominal external spur gear relationship from integer tooth counts, module, parallel axes and nominal pitch centre distance, common parent, signed ratio and current-angle anchors. Uses saved project ratio graph and existing reviewed linked pose. No tooth generation, contact, backlash, strength, bearing-fit certification or persistent geometry-aware gear relationship; repeat review after joint-axis edits. The new ratio link is generic and does not automatically invalidate on axis change.
- **Drawing:** optional repair of all affected drawing owners in the same staged edit, within existing witnessed-edge and unissued sheet repair limits; unresolved GD&T, issued sheets or ambiguous references may block. No generic annotation relocation.
- **Robot:** full tool-pose IK review supports 9–33 discrete samples (default remains 9); retains 12,000 candidate pair budget and rejects overlap at evaluated samples on commit. No continuous collision certification, dynamics, or swept volume guarantee. Existing generated home restrictions remain.
- **Interference:** optional static exact OCCT fit for 2–32 selected visible solids within the coordinated edit; strict option rejects overlap or insufficient clearance. Does not validate hidden geometry in that UI scope or certify motion. Pattern/component-family audit uses existing all-scene positive-volume checks.

Native application-level tests have been added to the existing articulated assembly executable and a seventh candidate UI scenario for reviewed pattern creation and cancel/undo/reopen. Native compilation, CTests and GUI tests have not been run. Existing scene format v24 gains optional fields; earlier readers can lose them, so do not overwrite original CAD scenes with candidate files. All predecessor native test registrations retained. No claimed percentage change.

## Future native gate, only when consolidated source is ready

Run from a fresh PowerShell. Use your actual verified dependency prefix. Keep original native build intact.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaA_Pass4_S66_69_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaA_Pass4_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_A_PASS4_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
$build = Join-Path $downloads 'CADWorkbench_MegaA_Pass4_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $downloads ('MegaA_Pass4_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega_a_pass4.py --source $src --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Native UI acceptance incomplete; preserve evidence.' }
```

## Continuation

Close native acceptance and general assembly/mate/reference gaps before declaring Mega A complete. Begin Mega B source development on circular/variable-count patterns, free-to-jointed component updates, joint-anchor-aware dependency regeneration, explicit gear geometry and robust mate graphs. Preserve existing workflows and use evidence-based acceptance rather than a feature-count maturity claim.
