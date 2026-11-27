# CADWorkbench Sprint 20 — backend implementation checkpoint (2026-11-21)

**Do not build or promote a Windows executable yet.** This source checkpoint extends the Sprint 19 C++ backend. The user requested several substantial source rounds before the next Windows native build. No Windows MSVC / Qt / OpenCascade application build has been performed for this Sprint 20 candidate.

## Development baseline

- Full Sprint 19 source: `CADWorkbench_v170_Sprint19_BackendEngineering_GitHub_Source_20261121.zip`.
- Sprint 18 Windows UI verification: 160 passing results across eight shards, mixed-suite-revision reconciliation passed; the three amended linear-pattern assertions passed individually.
- Protected previous Windows native baseline: 130/130 CTests, **not rerun on Sprint 19/20**.
- Sixty separate formal manual engineering acceptance cases: not completed.
- This increment **does not** edit `src/ui`, `SceneDocument`, geometry B-rep modeling code, build directories, existing CAD files, or the Sprint 18 evidence archive. CMake header listings and the portable regression runner are expanded. Exactly 130 native CTest registrations remain.

## Actual C++ implementation added

| File | Backend callable API | Engineering impact | Limitations |
|---|---|---|---|
| `src/core/FeatureRebuildTransaction.h` | `cad::dependency::stageFeatureRebuild` | Dependency-aware staged output selection, per-wave execution callback, reusable output journal, cancellation, validation and caller-state atomicity | Only output identities; caller must supply a scratch B-rep evaluator and perform real OCC validation + atomic scene commit; callbacks must not modify live document |
| `src/core/HolePatternToleranceReview.h` | `cad::hole_patterns::reviewPatternWithTolerances` | Guaranteed lower bounds for hole-to-edge, bore-web and fixture-keep-out clearance under specified centre/diameter/fixture uncertainty; violation identification | 2D face-plane geometry; no drill clearance, 3D wall thickness or GD&T certification |
| `src/core/BendProcessPlanner.h` | `cad::sheet::planBendProcess` | Minimum front/rear setup change sequence honoring user-supplied precedence, angular capacity and minimum grippable flange constraints (up to 12 bends) | Abstract setup optimization; not proof of press brake reach, collision, die, or springback |
| `src/core/DrawingReviewGate.h` | `cad::drawing_audit::assessDrawingReviewReadiness` | Revision-bound independent-review screening; blocks stale annotations, unreviewed body and annotation updates, and unacknowledged deletions | No digital signatures, issue authorization or automatic drawing release |
| `src/core/ThermalAssemblyFitReview.h` | `cad::workshop::assessThermalFitRange` | Worst-case assembly tolerance stack over a uniform linear thermal expansion range, reports worst hot/cold margins | Assumes stable tolerances and linear coefficients; no gradients, nonlinear deformation or material effects |

All new API calls fail closed on malformed input and leave caller result unchanged. A valid-but-noncompliant manufacturing configuration is reported via the result disposition, not confused with an input parsing error.

## Regression evidence at source-only checkpoint

- `python tools/run_portable_regressions.py --jobs 4`: **49/49 executable suites passed**, including the five new suites. The portable suite compilation uses GCC/Clang, not Windows MSVC.
- `python -m unittest discover -s tests -p '*.py' -q`: **1192/1192 passed**.
- `python tools/verify_130_tests.py`: **130 unique native CTest registrations preserved**, NOT executed.
- Five focused test programs include dependency-wave atomicity, increasing hole uncertainty, tooling precedence cycles, drawing deletion review, and thermal-range monotonic checks.
- Existing Sprint 18 UI scenarios are not rerun, modified, or treated as proof that Sprint 20 features are reachable in Qt.

## Installation and protection

Install the **cumulative** `CADWorkbench_S20_Cumulative_Backend_Overlay_20261121.zip` for the user's known Windows development root only after reviewing its guarded dry-run. It recognizes the corrected Sprint 18 source baseline and the Sprint 19 source baseline, but rejects unknown edits to any file it will replace. It checks the corrected Sprint 18 suite tokens, source manifest integrity and known Sprint 17 stale hashes, writes source-only changes, and creates rollback backups outside the CADWorkbench tree.

The full `CADWorkbench_v170_Sprint20_BackendEngineering_GitHub_Source_20261121.zip` is for clean source review / a new Git checkout. It contains **no compiled executable**. Do not extract the full source snapshot over the protected user's CADWorkbench root.

## Next development candidates before the Windows build

1. Integration of the staged dependency engine with a real shadow-TopoDS build transaction, persistence and topology witness validation (native geometry engine change, high risk).
2. Introduce real material/tool catalogs and operation-specific checks for manufacturing drill patterns and bend sequencing. Add `SceneDocument` adapters only after a clean native baseline is reconfirmed.
3. Use real saved part/assembly pose data for broad-phase motion safety and temperature-dependent fit reports.
4. Upgrade drawing revision approvals to an explicit revision-controlled engineering change workflow with accurate affected-body linkage.
5. After an additional substantial integration round, build **once** using MSVC/Qt/OpenCascade, run the full 130 native CTests and Python + portable gates, then rerun focused GUI workflows. Keep manual acceptance distinct.
