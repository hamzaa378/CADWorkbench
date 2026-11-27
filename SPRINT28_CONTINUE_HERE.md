# CADWorkbench Sprint 28 — complex topology and change-impact integration

**Development status:** Source-only candidate. All edits are based on the Sprint 27 source snapshot. **No new Windows executable or native Qt/OpenCascade build has been performed.** Sprint 18 protected UI source remains byte-identical. This GitHub package excludes UI automation scripts and build outputs.

## What actually changed

1. **Multi-stage OpenCascade reference tracing** (`TopologyLineageReview.h`, `OcctTopologyLineageAdapter.{h,cpp}`): a native adapter reads *fresh* `BRepBuilderAPI_MakeShape::Modified/Generated` history and confirms candidate edges/faces belong to the final operation result. An exact point-to-subshape distance is checked against an explicit tolerance for each stage. A stable reference is carried through successive operations only if exactly one descendant contains its transported witness. The portable engine rejects missing faces, ambiguous splits, merges, unverified history and disconnected or cyclic geometry revisions; it never silently assigns topological names. The caller must retain original OCCT builder instances **from the same operations** and supply a separate output-pose witness for each reference at each stage. The adapter does not reconstruct history from saved STEP/B-reps or guarantee a mapping through arbitrary remodeling. A live Windows native compile/test remains outstanding.

2. **Causal dependency repair diagnostics** (`DependencyRepairAdvisor.h`, `RebuildFailureSceneAdapter.{h,cpp}`): inspects persisted `ShapeFeatureNode` IDs, input DAG, feature parameters, cached geometry outputs, external source tokens, an actual failed operation ID, linked dependent bodies, and saved drawing source IDs. Produces structured JSON with the first errors, downstream blocked feature IDs and specific **manual** corrective actions. Handles dangling, forward, duplicate and cyclic references, missing sources/cache, invalid parameters and OCCT geometry failures. **Nothing is automatically repaired** and failed outputs are not committed.

3. **Paired engineering revision cascade** (`EngineeringRevisionCascade.h`, `EngineeringRevisionSceneAdapter.{h,cpp}`): compares saved before/after part geometry tokens, revisions, assembly groups and reusable definition IDs; traces linked-body dependency paths, warns when dependent outputs were not proven rebuilt, flags affected drawing IDs and unadvanced sheet revisions. The native adapter asks `SceneDocument::drawingSheetSourceStatus` about *real* saved drawing and annotation freshness. JSON output is explicitly unissued, read-only and not an authorization to manufacture.

4. **Unified review policy and native coordination** (`EngineeringChangeGate.h`, `EngineeringRevisionSceneAdapter.cpp`): a green result requires matching before/after tokens, real OCCT kernel-lineage verification for changed existing bodies, valid saved geometry and feature freshness, and exact acknowledgement sets for affected drawings and assemblies. Unresolved, missing or stale evidence makes the result **BLOCKED_FOR_ENGINEERING_REVIEW**, not a guessed pass. Actual re-selection, drawing approval and manufacturing release remain separate user actions.

## Regression evidence (source-only)

- New focused portable suites: `topology_lineage_review_portable_tests.cpp`, `dependency_repair_advisor_portable_tests.cpp`, `engineering_revision_cascade_portable_tests.cpp`, `engineering_change_gate_portable_tests.cpp`.
- Tests include 48-stage/128-reference lineage, a 1,024-feature causal failure chain, a 300-body linked assembly with 75 drawings, stale drawing tokens, missing ancestors, ambiguous splits, merged faces, invalid numeric and revision evidence, and missing engineering acknowledgements.
- Source contracts: `tests/test_sprint28_integration_contracts.py`.
- The portable tests do not exercise BRepBuilderAPI history on actual OpenCascade shapes. The three native adapters have **not** been compiled in the Windows Qt/OCCT environment.

## Full source-only verification (Windows)

Prerequisites: Python 3.13 available at `~/Downloads/CADWorkbench_UI_Python313/Scripts/python.exe`; GCC/Clang only if running portable C++ separately. From the **new** extracted project root:

```powershell
$env:PYTHONUTF8 = '1'
$py = Join-Path $env:USERPROFILE 'Downloads/CADWorkbench_UI_Python313/Scripts/python.exe'
& $py tools/verify_s28_source_only.py
& $py tools/preflight_major_build.py --root .
& $py tools/verify_130_tests.py
& $py tools/audit_full_source.py --root .
& $py -m unittest discover -s tests -p 'test_*.py'
```

On a machine with portable C++ compilers (not Windows Qt), run:

```
python tools/run_portable_regressions.py --compiler g++ --jobs 4
python tools/run_portable_regressions.py --compiler clang++ --jobs 4
```

**Do not imply these steps built the CADWorkbench executable.** CMake stays Windows-only and requires native Qt6/OpenCascade. The existing 130 Windows CTests remain registered but cannot count as passed for Sprint 28 without the real native build.

## Priority next work / acceptance gate

1. Native Windows compile all Sprint 19–28 adapters, correct compiler/API diagnostics, and run all 130 CTests plus targeted revision/topology integration scenarios.
2. Add durable operation lineage journaling inside `SceneDocument` transaction boundaries so the real same-operation `BRepBuilderAPI` objects or verified geometric successor witnesses can be consumed before they disappear. Never persist raw transient `TopoDS_Shape` handles as a substitute for validated ancestry.
3. Wire affected-drawing review into a deliberate user-controlled batch transaction; do not auto-advance drawing revisions or accept an annotation based only on its source token.
4. Extend reviewed Qt workflows to show the actual split/merge or lost-reference candidates, the failed feature and downstream impact tree, with manual re-selection and rollback. Until then the new analysis is an SDK/source capability, not a user-facing UI feature.
5. Re-run protected UI and formal 60-case engineering acceptance after native integration. Keep previously verified Sprint 16 exe and Sprint 18 UI evidence protected.
