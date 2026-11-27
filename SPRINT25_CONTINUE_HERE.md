# CADWorkbench Sprint 25: complex engineering reliability and UI plan

**SOURCE-ONLY development checkpoint, NOT a Windows-native verified build or release.**

## New backend additions

1. `ArticulatedPathNarrowPhase.h` and `ArticulatedExactSceneAdapter.{h,cpp}`: adaptive exact OCCT distance/contact checks along externally solved multi-body articulated joint poses; independently certified speed bounds are mandatory. Unresolved intervals remain REVIEW_REQUIRED.
2. `PersistentTopologyRevisionLedger.h`: a fail-closed witness lineage across multiple detached feature revisions. Requires independent OCCT witness verification for each submitted stage; not universal topology naming.
3. `DrawingFabricationTrace.h` and `DrawingFabricationSceneAdapter.{h,cpp}`: saved SceneDocument body/drawing change chain, updated drawings, geometry-bound inspection and explicit acknowledgement. No drawing issue or release approval.
4. `sprint25_complex_stress_portable_tests.cpp`: 512-feature incremental DAG rebuild, cancellation and invalid dependency rollback; 16-component/120-pair configuration review.
5. `AssemblyConfigurationSafetyMatrix.h`: per-configuration clearance matrix with strict geometry token binding, no duplicate evidence and no promotion of unresolved contact checks.
6. `DocumentRecoveryCheckpointPolicy.h`, `DocumentRecoveryCheckpoint.{h,cpp}`: copy a clean, SAVED source document to a separate Qt QSaveFile backup; verify SHA-256, report checkpoint identity, never modify the active file. NOT autosave for unsaved work, and native crash/power-loss testing pending.

Frontend source unchanged. Detailed UI implementation and acceptance plan: `docs/SPRINT25_FRONTEND_REDESIGN_PLAN.md`.

## Verification boundary

- `python tools/run_portable_regressions.py --compiler g++ --jobs 4` and corresponding `clang++` command run the 67 registered portable tests (including six Sprint 25 suites).
- `python -m unittest discover -s tests -p '*.py' -q` runs source tests; some tests may depend on optional packages.
- `python tools/preflight_major_build.py --root .` verifies source SHA-256 manifests and known source regressions.
- `python tools/verify_130_tests.py` checks registrations only, not a native execution.
- Native Windows Qt/OpenCascade compilation and 130 CTests are DEFERRED at user request; CMake registers source files but this is not proof the new native adapters compile.

## Handover/source policy

This is a cumulative source snapshot from the cleaned Sprint 24 GitHub tree. No compiled executable, build folder, UI automation runner, UI evidence screenshot, `.pyc`, or private logs are included. Preserve older Windows-built Sprint 16 and accepted Sprint 18 evidence. Do not update their source in place. The new source folder is for continuing development.
