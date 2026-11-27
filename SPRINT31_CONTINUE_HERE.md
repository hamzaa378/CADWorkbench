# CADWorkbench Sprint 31: source-only checkpoint

Base: cumulative Sprint 30. This checkpoint is a source candidate, **not** a
Windows native release. Protected Sprint 16 compiled executable and Sprint 18
UI evidence remain untouched. No UI automation scripts or binaries are shipped.

## Implemented

1. `ReviewedTopologyCommit31`: explicit engineer-selected face/edge from the
   **pre-feature** OpenCascade B-rep; three witness checks, new persistent
   face/edge anchors, detached whole-feature-tree preview, exact revision and
   drawing acknowledgement checks, then existing one-undo batch commit. Limited
   to active sequential selected-edge and supported planar-face operations.
   Branch inputs and nonplanar selection fail closed. Native Windows compilation
   and real B-rep acceptance **not yet run**.
2. `AtomicRegeneration31`: executes the Sprint 30 dependency plan with
   provenance-tagged artifacts, staged memory accounting, cancellation and
   all-or-nothing publication. Portable execution policy does not itself hold
   OpenCascade B-reps or replace SceneDocument's native geometry engine.
3. `DrawingCascade31`: validates source and annotation revision obligations
   across hundreds of drawing sheets, distinguishing repairable from blocked
   annotations. This is a review, not automatic drawing approval.
4. `DetachedAutosave31`: opt-in Qt timer and *actual unsaved-state snapshots*
   from a detached copy of SceneDocument. Writes to a separate recovery
   directory, verifies SHA-256, and atomically updates a hash-linked JSON
   journal. No active CAD file is overwritten. The app UI has NOT registered
   the new timer. Recovery browsing and orphan pruning are not implemented.

AutosaveJournal31 verifies bounded hash-linked metadata; on-disk snapshots must
be independently SHA-256 checked before restore.

## Limits and next native gate

The native Qt/OpenCascade source adapters are uncompiled. The static adapter
contracts only check that expected calls exist. Windows CMake/MSVC compilation,
all native registered CTests, save/reopen/undo/redo acceptance, real topology
split/merge behavior, and interactive workflow testing are NOT VERIFIED.
Portable regression tests establish policies, not native geometry correctness.
The new autosave controller must be explicitly owned and started by the app;
its document-provider lifetime must be respected.

## Portable checks

```
python tools/run_portable_regressions.py --compiler g++ --jobs 3
python tools/run_portable_regressions.py --compiler clang++ --jobs 3
python -m unittest discover -s tests -p '*.py' -q
python tools/audit_full_source.py
python tools/verify_130_tests.py
python tools/verify_s31_source_only.py
```

Never count these as a substitute for Windows-native validation.
