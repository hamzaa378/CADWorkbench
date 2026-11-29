# Mega Release A — pass 1 (S66–69)

**Status: development checkpoint, native candidate.** Not a completed 90–95% professional CAD release. No native Qt/MSVC/OCCT application build or Windows UI execution was performed for this checkpoint. Preserve the Sprint 65 HF1 CompileFix1 executable and original source separately.

## Verified predecessor

The exact S65 HF1 Boundary Loop source plus five-file CompileFix1 overlay was reconstructed. The resulting source manifest is `4f8e4e99418ab75b0309c72870b1db1c70447cc4c0a79be8407a33758fd33c89`; all 1,071 listed files matched. The user's uploaded successful native gate reports executable SHA-256 `99fadae12631627f2d7feb511eb1bfe4416fb2fc70868d6a1dd2ae2af4376630`, configure/build PASS and 130 CTests PASS. The focused retry report explicitly records `D64_boundary_patch` BLOCKED. Native gate metadata is evidence from the user's machine, not an independently executed build here. The new source is a different manifest and is not covered by that gate.

## Actual implementation

- **S66:** New `Create > Fill selected face boundary...` command uses the selected face's exact current topology, not screen-space edge picking. Valid single-loop planar faces are independently copied with geometry, including circular one-edge boundaries; nonplanar single-loop faces invoke the existing bounded G0 fill for 3–16 edges. Inner holes, invalid faces, non-closed outer wires and unsupported nonplanar loops reject. Preview shows area, cancel leaves scene untouched, serial guard prevents stale commits and repeated patch creation chooses an unused name. Original explicit edge command stays strict and now reports unmatched or multiply matched endpoints, nearest gap, selection order, body and edge index. The original viewport failure is NOT claimed fixed: independently decoding the uploaded isolated surface B-rep showed a valid rectangle at Z=10 with four corners (0,40), (60,40), (60,80), (0,80); original report did not log resolved selected edge identities. The new face route avoids that unresolved selection path.
- **S67:** New `Create > Edit tracked profile parameters...` dialog: exact numeric extrusion vector and revolve axis/origin/signed angle, ordered loft sections (bore-order rows move with their section), ordered sweep path, direction/closed-path flags, and existing Boolean target result-mode changes. The original expert JSON definition editor remains. Existing identity, revision guard, geometry preview and linked-body rebuild transaction remain authoritative. No new scene schema. Preview shows downstream dependency count; no unconditional automatic repair or arbitrary source remapping.
- **S68:** Exact conservative directed straight sweep-edge recovery when an upstream geometry revision changes: deduplicate identical OCCT topology occurrences, inspect at most 256 physical edges (4096 traversals), require unique forward endpoint match within 1e-7 mm, preserve edge orientation and reject changed/curved/reversed/ambiguous edges. Existing complete geometry rebuild and transaction reject invalid paths. No general persistent topological naming claim.
- **S69:** Accepting an unchanged tracked recipe validates current state and geometric overlap but does not create a new checkpoint, geometry token or false downstream stale-drawing event. Existing changed-recipe transaction is retained. Exception failures reject. 

## Acceptance gates

Portable test suites cover boundary issue diagnostics and exact directed straight-edge matches, including random order, gaps, ambiguity, invalid data and atomic output. Native test additions are in existing surface-modeling and articulated assembly test executables; the 130 CTest registration inventory is unchanged. Independent Python OCP tests exercise planar copy validity and exact circular area (not the C++ application implementation). New actual Windows UI scenarios exercise face-boundary preview/cancel/apply, undo/reopen and structured tracked numeric input, invalid input, cancellation, no-op revision and changed recipe undo/reopen. They are registered but not executed here.

Full-suite counts are in `MEGA_A_PASS1_RESULTS.json`. Tests do not establish 90% feature parity. The source audit checks static integrity only.

## When the next native gate is due

Extract the candidate into a new directory; never overlay the previous verified build. From a fresh PowerShell:

```powershell
$ErrorActionPreference = 'Stop'
Set-Location "$env:USERPROFILE\Downloads\CADWorkbench_MegaA_Pass1_Source"
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source verification failed' }
$dep = Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the verified dependency prefix before building' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing bootstrapped vcpkg checkout' }
& .\BUILD_MEGA_A_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native build gate failed' }
$build = Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_MegaA_Pass1_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $env:USERPROFILE ('Downloads\MegaA_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega66_69.py --source (Get-Location).Path --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Candidate UI gate did not fully pass; preserve the output' }
```

The native wrapper retains the reviewed S65 gate schema for compatibility, but binds the current source manifest and new executable in a separate build directory. Full legacy UI suite remains separate. Requirements: existing verified dependency prefix, MSVC/Qt6/OCCT/vcpkg, Python and Windows UI dependencies from prior gate. Do not build now merely to check this pass; accumulate substantial further changes first unless troubleshooting is requested.

## Next checkpoint

Continue Mega A pass 2 from this candidate: generalized sketch-constraint editing and mixed profiles, explicit reviewed reference replacement, propagation/transaction coverage across tracked profiles and other history types, associative drawing stale-reference repair, and full industrial project workflows. Curved sweep recovery, changed-face rebinding, higher-order surface continuity, assembly solver coverage, feature-history migration and native UI remain unverified or incomplete. Preserve the last compiled baseline until the consolidated new gate passes. The four sprint labels indicate workstreams, not completion of their full original scope.
