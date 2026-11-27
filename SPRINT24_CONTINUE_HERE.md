# CADWorkbench Sprint 24 — Exact Rigid-Transfer Review + Paired-Revision Release Preflight

2026-11-21. This is a **source-only candidate**, based on the sanitized Sprint 23 GitHub development source. It is NOT a new executable or native-verified release. No Windows Qt/OpenCascade/MSVC application build was requested or performed. The last independently verified Windows UI executable and acceptance evidence remain in the user's protected Sprint 16–18 project and are not replaced.

## What changed in the actual source

### A. Continuous exact rigid-transfer review

- Added `src/core/RigidTransferNarrowPhase.h`: deterministic, reusable C++20 narrow-phase scheduler for **rigid piecewise-linear translations** of 2–12 bodies with 2–64 waypoints per body. Each body has an explicit position uncertainty; all paths share a time window.
- For each pair/linear interval the maximum relative translation speed is calculated **exactly from the authored motion** (not guessed from endpoint distances). A mathematically conservative Lipschitz distance lower bound covers all intermediate times. Intervals that cannot be proved clear are subdivided; if time/sample budgets are exhausted, results remain `ReviewRequired`, never automatically safe.
- Reports `CertifiedClear`, `ObservedConflict`, or `ReviewRequired` per pair. A measured contact/clearance violation is distinguished from an inconclusive bound. User-supplied clearance and uncertainty are both enforced. A callback failure or invalid input leaves the entire caller report unchanged.
- Added `src/core/RigidTransferSceneAdapter.h/.cpp`: **read-only native OpenCascade adapter** that evaluates actual valid saved solids in detached translated positions using `BRepBuilderAPI_Transform`, `BRepExtrema_DistShapeShape`, and overlap Boolean calculations. JSON results have no approval or manufacturing authorization.
- This is not articulated/rotational contact certification, flexible-body analysis, dynamic simulation, or tolerance proof beyond the declared position uncertainty. It does not edit the saved document or create an undo record.

### B. Revision-bound manufacturing change preflight

- Added `src/core/RevisionEvidenceBinding.h`: strict order-independent comparison of every body/drawing revision field, refusing duplicates.
- Added `src/core/ChangeReleasePreflight.h` and `ChangeReleaseScenePreview.h/.cpp`: read-only analysis of the **actual saved previous and current documents**, changed parts/assemblies/drawings, independent drawing acknowledgements, work-order requirements, evidence provenance, and human reviewer identities. Returns explicit blockers or readiness for a separately controlled, **UNISSUED** handoff; NEVER an approval.
- **Important correction in an existing integration:** `ChangeHandoffSceneAdapter.cpp` now rejects a work order with an incorrect OLD baseline or old drawings. Previously that path compared the previous scene for impact but passed the work-order evidence onward without binding the claimed old revision to the actual previous saved document. Its CURRENT scene and evidence checks remain in place.
- `ManufacturingReleaseSceneAdapter.cpp` now shares the same strict inventory matching implementation instead of maintaining a duplicated check.
- These APIs do not export anything during a preview and never issue production authorization. The existing handoff exporter still performs independent current-scene validation and transactional export.

## Verification limits

- **61/61** portable C++ executable suites passed with **GCC**, and **61/61** with **Clang**. Includes randomized pure-translation clearance comparisons and a failure-atomicity regression.
- **1,081/1,081** Python/source/reference tests passed. Both source SHA-256 manifests and static audit passed. All **130 native CTest registrations** were retained (not run).
- The native adapters were registered in `CMakeLists.txt` but **have not been compiled with MSVC/Qt/OpenCascade**. The source-only tests cannot establish that a new native build works.
- No UI automation scripts, generated UI evidence, cached binaries, or `.exe` files should be included in the GitHub ZIP. UI C++ source stays byte-identical to the earlier verified UI snapshot.
- The separate 60 manual engineering acceptance cases remain outside this sprint's claims.

## Next development directions

1. Native toolchain compile and CTests when the user authorizes a consolidated Windows build.
2. After build, native CTests for exact OCCT translation of real saved solids, shape validity checks, zero-clearance contact, and unchanged source scene before/after the review.
3. Real Qt UI integration: review motion/keyframe/clearance inputs, show unresolved time intervals; never imply unknown intervals are certified.
4. Deeper articulated (rotating) exact narrow phase with independent joint envelopes; more complex manufacturing provenance attestations and per-configuration review gates.

## Reproduce without a Windows application build

From a terminal with Python 3 and a C++20 compiler, in the extracted `CADWorkbench` directory:

```text
python tools/run_portable_regressions.py --jobs 3
python -m unittest discover -s tests -p '*.py' -q
python tools/preflight_major_build.py --root .
python tools/verify_130_tests.py
python tools/verify_s21_source_only.py
```

This workflow never configures CMake, does not create an `.exe`, and does not run any native Windows tests.
