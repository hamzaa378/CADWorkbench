# CADWorkbench Sprint 29 — Difficult-first backend integration checkpoint

**Date:** 2026-11-22. **Mode:** source-only, without a native Windows build.

## What Sprint 29 actually implements

### 1. Multi-witness OpenCascade lineage (high-risk geometry first)
- `src/core/MultiWitnessLineage29.h` requires three independent output-pose distance observations per candidate at **each** staged geometry operation. A candidate needs exact OCCT history, final B-rep membership, matching edge/face kind, and all three distances within tolerance.
- `src/core/OcctMultiWitnessAdapter29.cpp` gathers retained, modified and generated subshapes from actual OCCT operation builders, checks the output B-rep and subshape membership, measures each transported witness against every candidate, verifies the stage, and then checks the full multi-stage chain. Duplicate/near-identical witness locations, missing history, ambiguities and merged descendants are not repaired automatically.
- **Limitation:** witnesses must be independently generated/transported by the caller, including through geometry changes. This is a conservative reference review, not a universal B-rep persistent-naming solution. The OCCT adapter is native-source-only and NOT Windows-compiled.

### 2. Multi-branch articulated assembly trajectories
- `src/core/AssemblyJointPosePlanner29.h`: builds world-space rigid poses for fixed, revolute and prismatic joints on an explicitly grounded, cycle-free rigid-body tree. Validates joint limits, axis normalization, rigid transforms, component connectivity, monotonic motion keyframes, and sample coverage.
- `src/core/ArticulatedPoseSceneBridge29.cpp`: replays the authored path at arbitrary times requested by the **existing** exact OCCT articulated interference checker, using `pose(t) * inverse(pose(start))` relative to the saved geometry frame. It checks saved-document geometry tokens, document revision and fingerprint, and requires explicit independent source-frame alignment confirmation.
- **Limitations:** tree-structured kinematics only, no closed-loop dynamic solving or servo/load prediction. Joint speed/reach bounds and source-frame alignment need independent engineering validation; a pose or sampled contact check is NOT a collision-free certificate. The bridge is not Windows-compiled.

### 3. Long multi-revision assembly/drawing review
- `src/core/EngineeringRevisionChain29.h` evaluates consecutive engineering history snapshots through the existing Sprint 28 change cascade and review gate, refusing duplicate/skip revisions, missing geometry evidence, outdated drawing revision, and missing independent assembly acknowledgement.
- `src/core/EngineeringHistorySceneAdapter29.cpp` combines the actual saved SceneDocument review adapter across 2–128 saved snapshots with per-transition native lineage evidence. It provides an **UNISSUED, read-only** combined report and cannot approve fabrication or edit geometry.
- **Limitation:** the native adapter cannot prove that an externally supplied list includes every historical saved document; a trusted repository/storage revision log is needed for that proof.

## Focused regression / performance cases
- 48 topology operation stages with 96 independently tracked references (4,608 observed stage edges).
- 60-body chain, 101 motion sample times, 6,060 computed world-pose records, plus a branched revolute + prismatic example and invalid-input cases.
- 32 successive parametric part + assembly + drawing change-review records; stale revision, bad topology and missing acknowledgements are blocked.

## Expected source-only validation
```
python -B tools/verify_s29_source_only.py
python -B tools/preflight_major_build.py --root .
python -B tools/verify_130_tests.py
python -B tools/audit_full_source.py
python -B -m unittest discover -s tests -p '*.py' -q
python -B tools/run_portable_regressions.py --compiler g++ --jobs 4
python -B tools/run_portable_regressions.py --compiler clang++ --jobs 4
```

Do **not** claim the native code is compiled, the 130 Windows CTests passed on this Sprint, or the UI is accepted. The protected compiled Windows baseline remains the earlier verified release. The 13 UI source files remain unmodified. No GUI automation scripts are shipped in this GitHub source package.

## Next work
1. Capture real topology witness points at the moment of each OCCT operation from editable feature tools, not after the fact.
2. Bind kinematic zero frames to persisted joint-frame metadata, with native round-trip and exact collision integration acceptance.
3. Add trusted repository revision indexing and persistent drawing dimension reattachment diagnostics.
4. Once enough source changes accumulate, run the deferred MSVC/Qt/OCCT build and **all 130 native CTests** plus the manual engineering acceptance suite before claiming release-grade status.
