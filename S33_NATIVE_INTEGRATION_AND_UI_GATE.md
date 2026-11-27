# Sprint 33 QA and release requirements

The `File > Sprint 33 engineering UI test readiness...` dialog is an **observability feature**, not a test runner or release approval. It reads model data through `SceneDocument` and `runDocumentAudit` and exports evidence without modifying scene state.

## Windows build stages

- Gate W0: Installer source SHA-256 manifest and static preflight pass.
- Gate W1: CMake configure using Visual Studio 17 2022, x64, Qt 6.5+ and OpenCASCADE 8.0.1+.
- Gate W2: MSVC native application and test targets build successfully.
- Gate W3: >=130 registered native CTests discovered and **all pass**. The protected 130 list is unchanged, not a promise of execution.
- Gate W4: Qt/OCCT runtime DLLs deploy and `CADWorkbench.exe` launches without crash.
- Gate U0: Optional automated UIA smoke against the new executable, accurately distinguishing unsupported UIA access from a failing application.
- Gate U1: P0 18 smoke and P1 48 functional cases all PASS with real evidence.
- Gate U2: P2 26 performance, reliability and accessibility scenarios tested and documented. Any BLOCKED/FAIL must be resolved or explicitly accepted with engineering rationale.
- Gate U3: Run the historical UI automation scenarios **on the new build**, plus 60 remaining formal manual engineering workflows.

## UI test coverage selection

The separate QA pack contains the complete 92-case matrix, recorded statuses, a non-fabricating evidence-gated tracker, and an optional pywinauto UIA smoke utility. Categories: file lifecycle, actual parametric modeling, topology references, assemblies and motion, saved drawings and revision propagation, multi-flange sheet-metal, manufacturing review, autosave/restore, performance and inaccessible UI states.

**High-risk blockers:** unsupported topology referenced as current; inconsistent undo/rebuild; stale drawing falsely marked approved; geometry loss after save/reopen; false-negative intermediate motion collision; manufacturing release despite stale evidence; autosave changing the active project; restore writing over the source file; native DLL startup crash.

The bundle does not contain UI automation code. The GUI QA pack stays separate from GitHub source to comply with the user's distribution choice.
