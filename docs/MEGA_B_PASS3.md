# Mega B Pass 3 / Mega A closure — source candidate

Predecessor ZIP SHA-256: `cc2c0c4d41c15cf6b13929c8a570a16658028deb3fb3083fd937f00a845b6795`.
The previous source manifest is pinned in `docs/mega_b_pass2_baseline/`.
Development priorities retain the 70:30 B:A allocation; not a measurement of hours.

## Eight engineering workstreams

1. Rigid planar witness: bind current coplanar faces to a fixed tree joint, save/reopen and validate analytic plane witnesses on motion and reviewed edits. No implicit positioning, finite contact or free planar DOF. Snapshot placement preserves rigid/cylindrical anchors.
2. Reviewed live endpoint reassociation: change 1–32 existing joint endpoint pairs in a single articulated graph solve, retaining indices, coordinate values, limits and joint frames; preview and commit gated by revision and exact whole-scene static fit (2–32 solids). No automated topology-based rebinding, network member addition/removal or continuous-motion certification.
3. Changed cylindrical radius: the coordinated persistent multi-loop edit can explicitly select replacement cylinder faces against the staged geometry for idle zero-coordinate tree joints. Same axis line only; explicit approval and strict fit covering affected endpoints; no saved motion links/keyframes. Atomic failure or cancellation. General displaced axes/live-drive reassociation remains open.
4. Nested fixed component hierarchies: reuse existing rigid tree snapshot composition; preserve analytic witnesses on import and refresh. Not a new general-purpose nested editable live assembly document system.
5. Nominal transmission definitions: persist tooth counts, module, tolerance and authored rack pitch point alongside gear/rack motion ratios; validate current geometry of joint axes in linked pose/schedule reviews. Does not validate actual tooth surfaces, backlash, contact, load, or bearing fits. Rack pitch point is authored in world space. Existing generic motion receipts remain readable; older application versions may reject new receipt fields.
6. Reviewed rigid subassembly pattern: 2–8 total instances of a fixed local 2–16 solid member tree, world linear spacing, static interference review, persisted source/copy IDs and revision witnesses. Explicit refresh maintains copy IDs and fixed topology, with same member and occurrence count. No automatic live refresh, circular tree pattern, live joint pattern, or variable tree count. Detach before incompatible edits. Copies freeze source geometry, not independent editable feature histories.
7. Robot waypoint sequence: 1–6 timed TCP XYZ/RPY targets on isolated generated-home robot. Seed sequential IK from preceding solution; check each segment with 9–17 sampled poses; save six coordinated tracks in one transaction only if every segment passes. Current pose remains at home; recipe becomes stale after track update. Joint-space interpolation, no certified Cartesian/control program, time-rated dynamics or continuous collision proof.
8. All-solid sampled motion clearance: evaluate ordinary saved joint tracks at uniform samples plus keyframe knots, 2–32 solid bodies including hidden fixtures, max 26,000 pair evaluations; report minimum gap and violating samples. Saved linked relationships and live networks require their dedicated existing review paths. Not a swept-volume or continuous collision check.

Mega A: exact unchanged nonperiodic B-spline sweep-edge recovery using poles/weights, knots and directed trim domain; ambiguity remains rejected. Existing drawing repair and review path retained. No general changed-spline or general face/annotation reassociation. Original boundary surface UI blocker still awaits native acceptance.

## Acceptance and verification

Portable C++ suite and Python source contracts executed; new math tests verify analytic plane, spline and waypoint constraints. Native fixed hierarchy, persistence, pattern rollback/refresh and transmission assertions are candidate tests in `tests/articulated_assembly_scene_v170_tests.cpp`. No new Windows executable, native CTests or GUI scenarios run. No 90% certification or feature-parity percentage is claimed. Keep Sprint 65 HF1 CompileFix1 executable and original scene files protected.

Future native acceptance: create touching blocks, bind their planar faces, compose three nested members, preview/commit a pattern, reopen and refresh with unchanged IDs, reject a colliding pattern, detach and undo. Repeat saved joint rebind with multiple endpoints and blocked clearance; edit a bore radius using staged explicit cylinder selection, reject wrong-axis and motion-linked changes. Reopen nominal gear/rack definitions and validate linked motion; plan two reachable TCP waypoints and reject unreachable or interfering sequence without changing tracks. Sample a multi-component track with a hidden fixture and verify reported clearance. Run existing regression suites and the outstanding boundary surface workflow. These are manual candidate checks, not executed results.

## Future native gate (deferred)

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaB_Pass3_S70_72_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaB_Pass3_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed.' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_B_PASS3_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
```
The inherited S65 build gate retains its historical evidence schema. Build into a new directory, never resume or overwrite the protected baseline. Existing earlier UI runners remain available; no new automated Pass 3 UI runner is claimed.
