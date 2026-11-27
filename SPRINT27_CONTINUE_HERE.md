# CADWorkbench Sprint 27 — Reviewed constrained-sketch regeneration

**Status 2026-11-21:** SOURCE-ONLY DEVELOPMENT CANDIDATE. No Windows Qt/MSVC/OpenCascade compile, executable launch, native CTest run, or complete manual engineering acceptance has occurred for this increment. Preserve the last verified Sprint 16 executable and Sprint 18 UI evidence separately. UI C++ sources are unchanged from the last UI-updated baseline; this archive excludes all GUI automation scripts and generated evidence.

## What changed in real code

1. **Dimension edits to real sketch geometry:** `prepareSketchConstraintDimensionBatch` accepts keyed numerical constraint edits for saved, current constrained-polygon sketch extrusions, runs the actual `SketchSolver`, requires a fully constrained solution, then produces edited source geometries without changing the scene. It is deliberately not a new sketch solver.
2. **Multiple editable sketch roots, one transaction:** `SceneDocument::previewConstrainedSketchBatch` and `SceneDocument::setConstrainedSketchBatch` rebuild 1–16 persisted constrained sketch extrusion roots and their shape-feature stacks, then call the existing linked-body dependency regeneration ONCE after all roots have been staged. Failed B-rep, stale history, illegal sketch entity connectivity or dependent geometry leaves the original scene and undo history unchanged. One complete successful edit yields one existing `SceneDocument::checkpoint()`.
3. **Stable sketch entity mapping, no fictitious OCCT names:** `SketchTopologyRevisionPolicy.h` permits width/height/point-coordinate changes when authored sketch point, segment, circle, arc and spline identifiers and their connectivity remain identical. It rejects split, merge, removed/renamed entities, rewired point anchors or changed boundary routes. This does **not** certify persistent OCCT face/edge identity; changed geometry-linked witnesses require separate independent geometric verification, and drawing state is explicitly stale when affected.
4. **Two-phase engineering review:** `prepareReviewedSketchBatch` stores design fingerprint, document revision serial, original geometry tokens, exact serialized proposed sketch data and detached preview SHA-256. `commitReviewedSketchBatch` repeats the native preview and rejects missing/extra drawing sheet, annotation or assembly-impact acknowledgements. The existing real `SceneDocument` method alone commits, not the review adapter.
5. **Automatic engineering impact:** The detached preview returns changed root and dependent body identities, newly-stale saved drawing sheet IDs and annotation IDs, and assembly members requiring re-review. The process does not refresh drawing releases, reassign OCCT edge witnesses, certify mate safety, or issue manufacturing documentation.
6. **Recovery and persistence regression source:** Expanded the existing *registered* `linked_sketch_extrusion_v170_tests` operations/persistence modes with multi-sketch edits, dimensional source changes, dependent B-rep volumes, stale/invalid edits, one-step undo/redo, save/reopen and re-edit, 24 sequential source revisions, SHA-256 saved-file checkpoint creation, and restoration into a NEW directory. **These particular added native test cases have not been run.**

## Verification accomplished without Windows Qt/OpenCascade

- Portable C++ tests with GCC and Clang: 72/72 executables each. The two new pure-policy suites cover 3,430 targeted checks combined.
- Python/source contracts: 1,100/1,100 tests passed.
- Source manifests: both SHA-256 manifests agree and cover every tracked source file; verify with `python tools/verify_s27_source_only.py`.
- Existing 130 native CTest registrations retained. No native tests executed for Sprint 27. Existing UI source files remain hash-identical to their protected version.

## API usage (C++, future UI integration)

```cpp
// 1. Build dimension changes against the saved sketch constraints.
QMap<QString, QMap<int,double>> dimensions{{sourceBodyId, {{widthConstraintIndex, 28.0}}}};
QMap<QString, cad::SketchExtrusionRevision> edits;
QString issue;
if (!cad::prepareSketchConstraintDimensionBatch(document, dimensions, &edits, &issue))
    return; // no geometry changed

// 2. Obtain an impact report without touching the document.
cad::SketchBatchReviewSession session;
if (!cad::prepareReviewedSketchBatch(document, edits, &session, &issue))
    return;
// Parse session.previewJson to present changed bodies, stale sheets and
// assembly review items to the engineer. Obtain exact user acknowledgements.

// 3. Commit from the SAME permit and SAME proposed dimensions.
cad::SketchBatchCommitReceipt receipt;
if (!cad::commitReviewedSketchBatch(document, edits, session,
        approvedSheets, approvedAnnotations, approvedAssemblyMembers,
        &receipt, &issue))
    return; // rejected without modification
// Success: one undo checkpoint, linked descendants regenerated.
```

## Known engineering limitations

- This path is for **persisted constrained-polygon extrusion sketches** with stable authored topology. It does not handle arbitrary imported geometry, unsupported mixed interleaved feature history, B-spline face naming or topological splits/merges. Unmatched OCCT face/edge references must fail closed or be independently re-authored.
- The constraint-value helper requires a unique, fully constrained solution. An under-constrained sketch may still be edited using the preexisting sketch authoring workflow but is not eligible for the numeric fast path.
- The true compiled integration and the Qt dialog for initiating this reviewed batch remain unverified/unimplemented.
- A source change to a jointed body requires assembly re-review; this source does not automatically re-solve joint motion or prove collision freedom.
- Saved recovery checkpoints restore **saved files**, not unsaved changes; native power-loss behavior is not yet validated.
- Tests checking recovered documents, real B-rep volumes, persisted revision histories, drawing state, and single-step Undo require running native Windows CTests later. Source contracts are not substitutes.

## Next build gate — deferred by user

The next consolidated Windows build must compile and link all new native files against Qt 6/OpenCascade, run the full 130 CTests (including the enhanced registered sketch cases), run all Python/portable checks, manually exercise drawing and assembly invalidation, check save/open/corrupted-scene behavior, and compare performance on deep feature histories. Keep the previous Windows passing executable until completion.

## GitHub publishing

The full source ZIP contains `CADWorkbench/` and excludes generated `build`, `.exe`, `.dll`, `.obj`, `.pyc`, `__pycache__`, UI automation scripts, UI screenshots and local credentials. This is a source-only development snapshot: label repository/release **pre-release**, not “fully verified Windows build”.
