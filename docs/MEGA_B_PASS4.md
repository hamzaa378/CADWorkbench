# Mega B Pass 4 — critical assembly and parametric source candidate

Predecessor ZIP SHA-256: `fc5ad6bc48bb644d9defa89d60ce9625d0349b5c409bf5c45b8e883f9ee9fb57`.
Development priorities continue 70% Mega B and 30% Mega A (not measured time).

## Implemented source scope

- Coordinated multi-loop geometry edit: propose a unique analytic same-axis replacement cylinder when its former radius disappears. Distinct candidate radii are ambiguous; fall back to explicit selection. Existing valid witnesses are kept. Paired changed-axis replacement is allowed at zero joint pose only, with strict fit including both endpoints, no saved motion links/keyframes, explicit approval and final geometry validation. Rigid plane anchors can be repaired through explicit paired coplanar face selection in the same transaction. All edits are detached until approved. In-context family synchronization still requires idle zero-pose joints; no general live-network topology change, automatic face alignment, independent planar joint DOFs, or nonzero-pose changed-axis reassociation.
- Fixed local subassembly patterns: grow/shrink 2–8 total instances with 2–16 source members, preserve retained member IDs and rigid hierarchy, remove whole ordinals only after dependency checks. Explicit reviewed multi-loop editing can refresh affected fixed subassembly patterns in the same transaction when all source/copy members are included in strict fit review. Copies remain frozen geometry; no independently editable nested assembly documents or circular subassembly patterns. Refresh remains explicit for ordinary edits.
- Adaptive all-solid clearance: reuse deterministic scheduler with 2–51 seed samples, mandatory saved tree-track knots, maximum 256 poses and 26,000 exact solid pair evaluations (lower effective cap when many bodies). Includes hidden fixtures. Reports sampled violations, minimum gap, unrefined intervals and lack of continuous proof. Ordinary track scan rejects live/linked relationships, separate live articulated mechanism review interpolates target drives in linear or smoothstep path fraction and solves full graph at every sample, including external fixtures. Linked transmission motion remains on its existing dedicated path. These are read-only nominal sampled reviews, not continuous collision proof or approval to operate machinery. Static contact can dominate the minimum gap and increase refinement cost.
- Coordinated geometry fit UI now includes hidden solids. Existing drawing-repair and unchanged spline/face recovery retained; no general new topological naming algorithm. Boundary surface UI blocker remains open until native acceptance.

## Test status and acceptance

119 GCC portable C++ executables passed. Focused joint/reassociation plus adaptive scheduler regression passed 10,029 assertions under GCC and Clang. Python final source/contract/kernel-reference regression results are summarized in the shipped verification JSON. These results do not compile the Qt/OCCT integration. 130 native registrations retained. Native test assertions added for radius repair, pattern resizing, save/reopen, undo/redo, read-only ordinary/live adaptive reviews and invalid inputs. New UI commands are not native-tested; no automated UI acceptance result is claimed.

Future acceptance: perform explicit same-axis radius change with unique candidate and verify review/rollback; provide two ambiguous candidates and cancel; select paired coaxial offset faces at zero pose and verify direction/limits after reopen; reject mismatched axes and invalid clearance; repair a changed rigid plane; refresh affected fixed pattern and check all copy IDs; grow and shrink with dependent drawing rejection, undo/redo and reopen. Exercise both adaptive motion menus with a hidden fixture, compare exact sampled violations with known geometry and confirm budget exhaustion is reported. Test live-network target rejection. No 90% maturity claim before native workflow evidence; critical gaps remain general geometry-driven live-network reassociation, true planar degrees of freedom, independent nested assembly editing, nonzero changed-axis edits, general face recovery, and continuous collision validation.

## Future native gate (deferred)

Do not run until consolidated native verification is requested. Preserve original scenes and S65 HF1 CompileFix1 executable.

```powershell
$ErrorActionPreference = 'Stop'
$downloads = Join-Path $env:USERPROFILE 'Downloads'
$zip = Join-Path $downloads 'CADWorkbench_MegaB_Pass4_S70_72_Source_20261128.zip'
$src = Join-Path $downloads 'CADWorkbench_MegaB_Pass4_Source'
if (Test-Path $src) { throw 'Use a fresh source directory.' }
Expand-Archive -LiteralPath $zip -DestinationPath $src
Set-Location -LiteralPath $src
python -B .\VERIFY_SOURCE.py
if ($LASTEXITCODE -ne 0) { throw 'Source integrity failed.' }
$dep = Join-Path $downloads 'CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
if (!(Test-Path $dep)) { throw 'Locate the existing verified dependency prefix.' }
if (!$env:VCPKG_ROOT) { throw 'Set VCPKG_ROOT to your existing vcpkg checkout.' }
& .\BUILD_MEGA_B_PASS4_NATIVE.ps1 -ExistingDependencyPrefix $dep -Jobs 4
if (!$?) { throw 'Native gate failed.' }
```

Build script uses separate output directory and inherited S65 evidence schema. Existing prior UI runners remain available.
