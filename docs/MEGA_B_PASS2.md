# Mega B Pass 2 / continued Mega A closure

Predecessor: Mega B Pass 1 SHA-256 `45b440d5391970942454951431783dda47827e4f77859ec9403f432c2c8e5c63`. The previous manifest is pinned under `docs/mega_b_pass1_baseline/`. Scope priorities: 70% assembly engineering and 30% parametric integrity, not measured hours.

## Implemented source changes

- Arbitrary-axis reviewed circular patterns: world axis point, nonzero finite axis direction and signed step. Rotate world shape and complete occurrence orientation (Rz Ry Rx) consistently; normalized orientation for arbitrary-axis mode including gimbal-lock cases. Preserve existing linear and world-Z formats, occurrence count editing, ordinal identities, review, undo and collision checks. New receipt key `circular_axis` stores `[x,y,z,step,dx,dy,dz]`. Old readers may reject it. Pattern scope remains free local components, not live mates or generated machinery.
- Prismatic coaxial guide binding: same analytic cylindrical axis/radius witnesses as revolute joints; existing joint must have same type and parent; travel limits are authored on creation. Reassociation at nonzero coordinate requires unchanged axis line; existing sign is preserved. Saved generic motion links and keyframes block incompatible anchor changes. Witnesses track infinite analytic cylinders, not finite contact, actual bearing fit or collision-free travel. Explicit face reassociation is supported; general live-mate reassociation remains open.
- Jointed local family editing: supported for idle zero-coordinate cylindrical tree anchors, no relevant saved motion tracks or generic motion links, and strict static fit review covering each affected joint endpoint and family member. Compatible source geometry and occurrence definitions are rebuilt on a detached candidate. Changed axis/radius witnesses block the transaction; no guessing, automatic rebind or implicit joint motion. External/generated families and live networks remain restricted. The ordinary reviewed component update also accepts compatible idle cylindrical tree targets and rejects independently edited profile histories, pattern receipts and external targets.
- Mega A integrity: generic component synchronization now validates saved cylindrical anchors before committing; staged edits validate both revolute and prismatic witnesses. The UI reports strict review requirements. Existing full linked geometry/drawing repair workflow retained. Original boundary surface UI blocker is not native-retested.

## Verification and limitations

See `MEGA_B_PASS2_RESULTS.json` for actual portable results. The new native assertions and UI runner are candidate tests only; no Qt/OCCT application build, Windows CTests, or Windows GUI acceptance was run. Independent OCP tests exercise separate geometry fixtures, not the native application. Preserve the native Sprint 65 HF1 CompileFix1 baseline and original project files. No feature-parity percentage increase is claimed. General automatic live mate solving, rigid joint witnesses, changed-radius transaction reassociation, nested subassembly patterns, trajectory certification and general drawing annotation repair remain open.

## Future consolidated native gate (deferred)

From a fresh PowerShell session after the user chooses to run the consolidated build. The existing native gate retains the historical Sprint 65 evidence schema. No resume/overwrite of prior native builds.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaB_Pass2_S70_72_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaB_Pass2_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_B_PASS2_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
$build = Join-Path $downloads 'CADWorkbench_MegaB_Pass2_NativeBuild'
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path $downloads ('MegaB_Pass2_UI_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
python -B .\tools\s65_delta_ui\run_mega_b_pass2.py --source $src --gate $gate --output $out --allow-active-desktop
if ($LASTEXITCODE -ne 0) { throw 'Native UI acceptance incomplete; preserve evidence.' }
```

Next: reviewed cylinder radius replacement against staged geometry; expand rigid and planar guide anchors, live-mate reference rebinding, persistent transmission metadata and motion review; continue Mega A drawing/topology closure.
