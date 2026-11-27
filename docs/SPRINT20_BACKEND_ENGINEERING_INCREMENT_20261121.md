# Sprint 20 backend engineering — implementation details

This increment was added to the complete Sprint 19 source; it does not replace or discard previous CAD capabilities. All five features are C++ callable services, tested directly using portable C++ programs. They do **not** appear as new Qt menu commands yet.

## Parametric rebuild transaction

`FeatureRebuildTransaction.h` consumes the persisted proposed/previous `FeatureRecord` DAGs, immutable base/source revision tokens, a strictly aligned old output inventory, and the existing `planReuseAndScheduleWithSources` result. It prepopulates unchanged cached outputs, stages recomputed outputs in dependency waves, supplies dependency tokens to the executor callback, checks output identity and cancellation at wave boundaries, then produces an immutable output map and journal. A callback failure, missing dependency, invalid output token or cancellation leaves the caller's `StagedRebuild` untouched. **The executor must use scratch geometry; this API cannot roll back external side effects.** Actual OpenCascade geometry execution, persistent cache durable writes, shape validation, and live SceneDocument transaction commit are future work.

## Hole and fixture tolerance review

`HolePatternToleranceReview.h` builds on `inspectPatternOnPlate` and uses triangle-inequality conservative displacement budgets. For each hole the guaranteed boundary margin is reduced by center positional uncertainty and maximum bore radial growth; each pair web margin is reduced by both centers' displacements and radii growth; fixture gaps are reduced by both hole and keep-out growth and translations. It reports violated hole/edge pairs and keep-out IDs, excluding boundary/material-void points. This is conservative and can reject valid actual manufactured parts; passing means sufficient 2D separation under stated bounded errors only.

## Bend process ordering

`BendProcessPlanner.h` uses a bounded bitmask dynamic program over at most 12 stations, selecting front/rear approach assignments that minimize setup changes while respecting explicit input precedence. It screens user-supplied tool angle capacity and a simple necessary flange-grip length condition. Cyclic precedence or missing access yields a valid but infeasible plan. It does **not** claim collision-free folding or shop-machine feasibility; those require geometric toolpath and collision simulation.

## Drawing revision review

`DrawingReviewGate.h` calls `compareDrawingRevisions` and blocks approval-readiness until every changed source body, changed/current annotation and intentionally removed annotation has a matching, attributable revision-specific acknowledgement. Stale drawings cannot be acknowledged away. A signed/issued print, legal engineer approval or electronic signature is not implied by `readyForIndependentApproval`; it simply means the static evidence has passed pre-review checks.

## Thermal assembly fit

`ThermalAssemblyFitReview.h` augments the existing signed linear tolerance stack with per-term thermal coefficient and reference temperature. Because all temperature-dependent terms are linear in one **uniform ambient temperature**, the worst lower/upper fit envelope over a closed interval occurs at an endpoint. Both endpoint stacks are evaluated using the existing `calculateToleranceStack`, maintaining manufacturing worst-case bounds. RSS is not used as a guaranteed acceptance criterion. Cross-body temperature gradients, anisotropic expansion and nonlinear elasticity are beyond its scope.

## Files changed and built artifacts

New C++ headers: five in `src/core/`. New standalone test sources: five in `tests/`. Updated `CMakeLists.txt` to list headers; updated `tools/run_portable_regressions.py` to add five tests and link necessary portable support sources; two new docs and the latest `SPRINT20_CONTINUE_HERE.md`; regenerated two identical SHA256 source manifests. **No GUI, native executable or MSVC build output changed.**

## Regression commands used in isolated Linux source copy

```shell
python tools/verify_130_tests.py
python tools/run_portable_regressions.py --jobs 4
python -m unittest discover -s tests -p '*.py' -q
python tools/preflight_major_build.py --root .
```

These do not substitute for the final native Windows compile and formal GUI acceptance. The controlled overlay installer can apply/reapply and roll back; never copy only one C++ header into an unknown older branch.
