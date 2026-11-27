# CADWorkbench Sprint 26 — revision-safe interactive workflow infrastructure

**Status: SOURCE-ONLY candidate.** Windows Qt/OpenCascade compilation and 130 native CTests were not performed. The last verified Sprint 16 executable and Sprint 18 UI evidence are not superseded. All 13 C++ UI source files are unchanged.

## New engineering workflows

### 1. Two-stage parametric feature-edit review

`FeatureEditReviewSession.{h,cpp}` uses the existing `SceneDocument::previewShapeFeatureTreesBatch` to generate a detached OCCT preview and captures the design fingerprint, ALL edited root geometry revisions, SHA-256 of each submitted feature node (including input IDs, parameters, suppression and order), and SHA-256 of the complete preview. A later commit **must** re-preview exactly the same candidate; reject any stale source, changed feature parameter, deleted root or new drawing impact. The drawing-sheet AND annotation acknowledgements must be complete and exact. An eligible edit delegates to the existing `commitReviewedFeatureTreesBatch` / `setShapeFeatureTreesBatch` single-undo atomic batch. The session is an engineering review contract, not a cryptographically signed approval.

### 2. Complete solid assembly articulated motion review

`CompleteAssemblyMotionReview.{h,cpp}` enumerates EVERY unordered pair among 2–32 saved solid bodies and refuses subset-based claims. Each body needs an exact saved geometry token, independently authored upper surface-speed bound (mm/s), and maximum positional error (mm). The existing exact OCCT articulated path review checks the joint-solver pose callback, uses certified Lipschitz bounds, and distinguishes **observed conflict**, **conservative clearance under assumptions**, and **unresolved interval**. The result is labeled with source fingerprint, all pair count and explicitly excluded surface bodies. It does **not** certify an assembly containing surfaces, and does not provide a path solver or independently establish velocity bounds.

### 3. Recovery checkpoint restoration

`RecoveryRestore.{h,cpp}` accepts the signed-*looking but not authenticated* JSON receipt from Sprint 25 only as descriptive evidence; it reads the SHA-256 referenced backup and independently verifies the bytes. Recovery requires a **brand new dedicated destination folder** under an existing parent and writes `RecoveredDesign.cadscene` using `QSaveFile`. Neither original saved design nor active `SceneDocument`, current checkpoint, or undo history is modified. This restores the last saved checkpoint, not unsaved edits; it is not a crash-proof autosave service. Native Windows power-loss and file-access tests remain required.

## Verification and scope

- New portable suites: `feature_edit_session_policy_portable_tests.cpp`, `complete_assembly_motion_policy_portable_tests.cpp`, and `recovery_restore_policy_portable_tests.cpp`.
- Source integration contracts: `tests/test_sprint26_integration_contracts.py`.
- Existing 130 native CTest registrations remain unchanged, not executed.
- No new frontend commands, UI automation, executable, build or installer are included.

For the next Windows build checkpoint, run source preflight, the portable regressions with GCC/Clang, native Windows CMake/Qt/OpenCascade build and **all** native CTests, and exercise at least: stale edit rejection, single Undo after reviewed multi-root edit, changed drawing acknowledgement, 3+ solid joint-driven complete-pair review, checkpoint recovery integrity and cancellation. Do not claim production approval or universal topology naming.
