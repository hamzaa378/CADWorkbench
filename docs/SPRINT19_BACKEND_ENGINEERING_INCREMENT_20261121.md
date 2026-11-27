# CADWorkbench Sprint 19 — Backend Engineering Increment (2026-11-21)

This is an **engineering-source candidate**, not a built Windows release or a certified manufacturing workflow. Start with `docs/SPRINT19_BACKEND_ENGINEERING_INCREMENT_20261121.md`.

## Verified input baseline

- Sprint 18 user-supplied Windows UI reports: **160 unique PASS across 8 shards**, with mixed-suite-revision qualification: shards 1–4 original hash `96dd6a3895a7b3b7fb9020447c7e54a4586c708de60785f8bb4aee3f653f2a34`, shards 5–8 corrected hash `c59cb0d0e3a0bc9d3882975d3470b423f5ba38b3c78c5470f6cd6f7f71a584b5`. The sole changed assertions concern three linear occurrence scenarios; the user ran those three separately and all passed. This does **not** mean all 160 ran under one identical suite SHA.
- Windows native application baseline previously 130/130 CTests; this **Sprint 19 source update has NOT been built or tested with native Windows Qt/OpenCascade**.
- The separate sixty manual production acceptance scenarios remain outstanding. Do not assume the new APIs are available as visible Qt commands.

## New C++ engineering services (code, not just documentation)

1. **Incremental feature rebuild waves** (`src/core/FeatureDependencyPlan.h/.cpp`). New `planReuseAndScheduleWithSources(...)` combines validated base/external revision-aware cache reuse with a deterministic dependency-barrier schedule. Source changes recompute only affected branches; independent recomputed nodes can be batched together, joins wait for upstream outputs. The schedule **does not execute** OpenCascade rebuilds and does not replace the atomic model-commit gate.
2. **Face-local manufacturing hole/plate screening** (`src/core/ManufacturingHolePatterns.h`). New `inspectPatternOnPlate(...)` screens generated grid/bolt-circle holes against a validated possibly concave polygonal plate boundary, hole-to-hole web, and keep-out circles. Reports signed minimum ligaments and violation counts; shop rules are caller-supplied. It does **not** automatically prevent an arbitrary solid's cut or validate drillability.
3. **Uncertainty-aware motion clearance review** (`src/core/MotionSweptClearance.h`). New `reviewAssemblyMotionEnvelope(...)` checks all body pairs over monotonic timed translational AABB poses with independently specified per-body world-axis positional uncertainty, first contact time, and distinct clear/under-clearance/possible-contact/nominal-contact dispositions. This is broad-phase only, not rotating B-rep continuous collision detection.

## Engineering constraints

- No changes to `src/ui`, `SceneDocument`, OpenCascade geometric kernel operations, generated `.cadscene` files or Sprint 18 evidence.
- No CTest registrations removed or skipped. Full **130** pre-existing registrations preserved; existing CTest and portable regression sources are expanded.
- Source manifests `SHA256SUMS.txt` and `SOURCE_MANIFEST_SHA256.txt` are synchronized with identical self-excluding content, correcting a conflict present in the Sprint 18 GitHub snapshot. The files intentionally do not hash either manifest itself (avoids impossible recursive hashes).
- Regenerate model geometry or change CMake/UI only in a later integration sprint after this backend kernel increment is independently Windows-build-verified.

## Local verification completed by the assistant (Linux isolated source copy)

- `python tools/run_portable_regressions.py --jobs 4`: **44/44** portable C++ executables PASSED (includes modified motion and hole-pattern tests).
- `python -m unittest discover -s tests -p '*.py' -q`: **1192/1192** Python tests PASSED.
- `g++ -std=c++20 -Wall -Wextra -Werror ... feature_dependency_plan_v166_tests.cpp ...`: **410** graph/rebuild assertions PASSED.
- `g++ -std=c++20 -Wall -Wextra -Werror ... manufacturing_hole_patterns_portable_tests.cpp`: **45** manufacturing-hole assertions PASSED.
- `g++ -std=c++20 -Wall -Wextra -Werror ... motion_swept_clearance_portable_tests.cpp`: **30203** continuous motion assertions PASSED.
- `python tools/verify_130_tests.py`: **130** CTest registrations confirmed.
- Sprint 18 corrected suite offline audit: 160 configured; no source warnings or errors; `live_windows_verified=false` (offline audit by design).

**Not yet verified:** full Windows MSVC/Qt/OpenCascade build, 130 native CTests against Sprint 19 source, GUI availability of these three new backend APIs, expanded manual acceptance.

## Apply update to the user’s existing Windows root

Use the separate guarded `CADWorkbench_S19_Backend_Overlay_20261121.zip` archive, not the full GitHub source ZIP, for the current installed development tree. Extract it and run `INSTALL_S19_BACKEND.ps1` from a new PowerShell terminal. It checks SHA-256 of every replaced file and archives all originals, including source manifests, for rollback. It refuses unknown source revisions. Old Sprint 18 evidence is read-only.

## Build/regression on Windows

From the project root, after applying the overlay:

```powershell
$env:PYTHONUTF8='1'
$root='C:\Users\hamza\Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench'
Set-Location -LiteralPath $root
$python="$env:USERPROFILE\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe"
& $python tools\verify_130_tests.py
if ($LASTEXITCODE -ne 0) { throw '130-test contract failed' }
& $python tools\preflight_major_build.py --root .
if ($LASTEXITCODE -ne 0) { throw 'Source-integrity preflight failed' }
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RUN_V170_COMPREHENSIVE_AUDIT.ps1 -VcpkgRoot 'C:\vcpkg' -Parallel 4
$code=$LASTEXITCODE
Write-Host "Native comprehensive audit exit: $code"
```

The comprehensive audit can report a separate manual-acceptance pending status; inspect *native build* and *CTest* results independently rather than interpreting exit code 0 or 3 alone.

## Next sprint candidates

- Atomic cache replacement by rebuild wave (with OpenCascade B-rep verification, cancellation and persisted source revisions).
- Expose plate-hole screening in a context-aware cut dialog and link its limits to shop/process configuration.
- Capture per-pose AABB+uncertainty from saved assembly motion studies, with conservative warnings surfaced as engineering reports.
- Finish 60 manual acceptance cases and recheck 130 native CTests after each geometry-engine change.
