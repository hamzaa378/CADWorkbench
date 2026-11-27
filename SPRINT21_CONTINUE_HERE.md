# CADWorkbench Sprint 21 — production workflow source checkpoint

Date: 2026-11-21. **SOURCE ONLY. DO NOT BUILD THE APPLICATION YET.**

## Verified base and installation

The user verified a clean Sprint 20 source folder at:
`C:\Users\hamza\Downloads\CADWorkbench_Sprint20_FullSource_20261121`

Sprint 21 is a NEW self-contained source tree, not an in-place overlay. Extract the complete
`CADWorkbench_v170_Sprint21_ProductionWorkflow_GitHub_Source_20261121.zip` through the
accompanying source-only installer to:
`C:\Users\hamza\Downloads\CADWorkbench_Sprint21_FullSource_20261121`

Preserve Sprint 20, the older Sprint 16 compiled `CADWorkbench.exe`, all build folders,
and the Sprint 18 evidence. There is no compiled EXE/DLL/OBJ in the Sprint 21 source ZIP.

## Three high-impact engineering workflows

1. **Production engineering-change impact:** `ProductionChangeImpact.h` and
   `ProductionChangeSceneAdapter.cpp`. Compare TWO saved `SceneDocument` revisions and
   produce a CSV change register with added, removed, modified, indirectly dependent
   parts, affected assembly paths, saved drawings, and source/annotation issues.
   Dependencies are extracted from actual associative sketches, linked Booleans,
   linked flat developments, interleaved sketch sources, and assembly joint parents.
   Metadata includes BOM/procurement, part and material data, and inspection notes.
   Drawing content fingerprint detects annotation-only changes. The review blocks
   undisclosed geometry changes made without a part-revision increment.
   Entry point: `cad::buildProductionChangeRegister(previous, current, csv, error)`.

2. **Continuous multi-body translation risk:** `AssemblyTrajectoryRisk.h` and
   `AssemblyTrajectorySceneAdapter.cpp`. Uses real saved `TopoDS_Shape` AABBs from
   OpenCascade for both saved scenes. The user MUST assert pure translation between
   endpoints. Cross-body swept AABB broad-phase records earliest possible contact,
   earliest clearance breach, and closest distance under positional uncertainty.
   Up to 24 bodies / 256 core poses. Entry point:
   `cad::buildSceneStraightLineMotionRiskCsv(start, end, ids, deviations, seconds,
   clearance, pureTranslationConfirmed, csv, error)`.
   This is not exact swept-solid collision detection or rotational motion validation.

3. **Cross-discipline production job gate:** `ProductionWorkOrderGate.h`. Connects
   revision-bound hole measurements, feasible bend process planning, uniform
   temperature assembly tolerance stacks, and drawing review acknowledgements.
   The gate insists that each required operation have independently supplied,
   revision-correct evidence and rejects stale or duplicate evidence. Changed
   bodies require attributable review receipts; unreviewed annotation deletion and
   unreviewed affected drawings block readiness. It returns an *unissued preflight*
   only; it cannot digitally approve an engineering release.
   Entry point: `cad::production::assessWorkOrderReadiness(job, report, error)`.

### Important engineering boundaries

- No new Qt menu or UI workflow was added. These are callable source APIs and
  SceneDocument-based read-only adapters, NOT executable application features yet.
- The saved-document adapters have not been compiled against Windows MSVC/Qt/OCC
  (by request). Their CMake registrations are present and are pending native testing.
- Cross-document scene comparison requires both documents to be saved and clean;
  stale, missing or cyclic dependencies are never silently approved.
- Change impact uses saved IDs and tokens, not universal topological naming.
- Motion CCD is mathematically continuous for linearly translating AABBs, but an
  AABB overlap is only a possible solid collision. Complex rotational paths,
  self-deformation, exact OCCT surface contact and hidden intermediate motions
  are NOT certified.
- Bend planning is abstract tool scheduling, not a full 3D press-brake collision
  simulation. Hole inspection uses independently supplied metrology, not a CMM.
- Thermal fit uses explicitly supplied linear coefficients and tolerance terms.
- Release gate is a REVIEW PRECONDITION only; there is no official engineering
  approval, production signoff, digital signature, or certified GD&T interpretation.

## Verification status

- **52/52 portable C++ executable suites passed** (49 inherited + 3 added).
  The 320 randomized motion fixtures also compare analytical minima against
  25,920 independent sampled points, detecting any missed transient minimum.
- **1,197/1,197 Python/source/reference tests passed** (1,192 inherited + 5 added).
- **130 CTest registrations preserved**, NOT run for Sprint 21.
- Source manifest and SHA-256 checks pass on the final full source snapshot.
- The protected Windows native baseline previously passed 130/130; those
  successes are not claimed for Sprint 19/20/21.
- Sprint 18 recorded 160/160 UI scenario passes across a reconciled mixed
  suite revision; these are not tests of Sprint 21.
- Sixty separate manual engineering acceptance cases are still outstanding.

## Source-only verification on Windows (NO EXE BUILD)

From a fresh PowerShell terminal, change to the Sprint 21 folder and run:

```powershell
$root = 'C:\Users\hamza\Downloads\CADWorkbench_Sprint21_FullSource_20261121'
$py = "$env:USERPROFILE\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe"
Set-Location -LiteralPath $root
$env:PYTHONUTF8 = '1'
& $py '.\tools\verify_s21_source_only.py' --root .
& $py '.\tools\preflight_major_build.py' --root .
& $py '.\tools\verify_130_tests.py'
```

This ONLY verifies source data and test registration; it does not run CMake or CTest.
Portable tests are for the local developer environment; do not execute any C++
regression compiler if the user wants absolutely no EXE creation on Windows.

## Next big rounds before the native build

1. Native OCCT execution of cached dependency-wave rebuilding into a fully detached
   transaction, including B-rep witness preservation and atomic geometry commit.
2. Workcell motion with actual articulated joint trajectories, safe bounds for
   rotational motion, and exact contact checks for suspected AABB collisions.
3. Connect the manufacturing review gate to the existing handoff exporter with
   explicit, revision-bound signoffs and machine-readable findings (but no fake issue).
4. Add native Windows regression fixtures and end-to-end GUI workflows for these
   adapters when the user chooses the consolidated Windows build checkpoint.
5. Reconcile material catalogs, shop-tool catalogs, and actual bend/CAM geometry.

**Release gate:** do not promote an EXE until successful MSVC/Qt/OCCT compile,
all 130+ native CTests, complete source/portable suite, and applicable engineering
acceptance evidence. No estimates of full application readiness are certified.
