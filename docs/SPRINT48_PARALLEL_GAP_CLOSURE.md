# Sprint 48 — Parallel gap closure

Cumulative source candidate, 2026-11-27. Keep S41 HF1 / S44 as the protected verified Windows/GitHub checkpoint. Planning allocation: 75% engineering, 20% UI, 5% QA and packaging. These are not measured times. No project schema migration, Windows compilation or new UI acceptance in this pass.

## Implemented in source

1. **Reusable component update review** (Assembly > Review reusable component update). Stage the existing definition synchronization on a detached scene, check positive-volume overlap of every affected target against other solids (including hidden bodies), report affected drawing owners, and apply in one checkpoint. Preserve occurrence identities, placement and original source. Refuse targets with independent history, linked dependents, tree joints, generated machine/frame receipt scopes or scenes with live mate networks. This is a conservative explicit update, not automatic propagation or live external design linkage. The legacy direct synchronization command is retained for compatibility.
2. **Drawing source batch review** (File > Review drawing source batch). Select 1–12 existing sheet owners, reject duplicates/missing sources/stale witnessed annotations, stage source geometry and BOM token refresh, generate complete SVGs in memory, then commit all changed links in a single undoable edit. No exports or release approval. Existing manual dimensions and authored GD&T are not inferred or reapproved. This does not automatically regenerate after arbitrary geometry edits.
3. **Motion edit recipes** in the S47 coordinated motion dialog. Save reviewed timing/ratio inputs to an external JSON file. Load checks exact initial movable joint inventory (IDs, occurrence IDs, units, coordinate, bounds, tracks), 512 KiB cap, duplicate joints and bounded inputs. Loading edits controls only; full review must succeed before tracks are committed. Not a permanently active mechanical coupling. A changed joint state requires a new recipe or restoration of the original state; this avoids silently compounding retiming.
4. **Nominal drilling path planner** (Inspect and Industrial > Manufacture). Enter rectangular stock dimensions, safe Z, tool diameter, feed/rapid, peck increment and explicit XY/depth rows. Validate tool envelopes, hole spacing, depth and move limits. Generate ordered XY rapids at clearance, feed-only descents and retracts. Export review CSV, ideal motion length and time. No model feature extraction, fixtures, tool holder, spindle, breakthrough allowance, machine controller code, or stock-removal simulation. The tool assumes a safe initial point (0,0,safeZ); not a machine safety certificate.
5. **Browser and command discoverability.** Search assembly paths, component definition/name, joint type, saved drawings and motion tracks. Extend stale filtering to parametric, interleaved and in-place histories. Add aliases for module insertion, motion recipes, drilling paths and drawing review; existing menu labels remain intact.

## Verification

- New portable suite `gap_closure_48_portable_tests.cpp`: 16,133 assertions under GCC and Clang, including 1,000 randomized valid drilling plans per run and rollback for invalid input, tool envelopes, depth, overlap and move budgets; browser/alias tests. Six focused GCC suites passed. 103 portable suites registered, remaining 97 not freshly executed.
- Python discovery 1,204 tests, 1,201 passed, 3 skipped; source contracts are not native execution. Static audit and full package verification separate.
- Native `gapClosure48()` subcase added to existing articulated scene executable: detached sync preview, identity preservation, stale drawing transition, duplicate batch rejection, one-step refresh undo/redo, collision rejection and reopen. **Uncompiled and unrun**. 130 CTest registrations unchanged.
- No new kernel model independently generated this sprint. Historical geometry/industrial evidence remains valid only for its original build or independent reference.

## Gap work plan

| Area | S48 increment | S49 continuation / dependency |
|---|---|---|
| Reusable definitions | Reviewed local occurrence propagation | Persistent source definition revision + occurrence rebinding; needs versioned scene model and tests |
| Motion links | Portable external reviewed edit recipes | Stable live relation graph with absolute anchors, cycle/limit rules and native pose transaction; needs serialization and Undo/Redo |
| Drawings | Atomic reviewed source refresh, 1–12 sheets | Witness-based dimension repair and opt-in automatic preview regeneration; depends on topology resolution |
| CAM | Neutral peck drill path | Model-derived hole centres, tool library, fixture/holder clearance; machine-specific postprocessing only after validation |
| Parametric | Better stale detection | Prioritize cross-body dependency and sketch constraints; current sprint does not improve geometry solver |
| UI | Assembly-aware filtering and command search | Contextual property inspector and viewport manipulators, after native interaction audit |
| Sheet metal | Existing workflows unchanged | General flange/relief and multi-stage edit improvements |
| CAE/freeform | Not implemented in S48 | Independent solver/mesh and surface roadmap; no superficial checkbox parity |

All original 60 formal criteria remain unapproved. The historical 160 comprehensive and 36 extended probes do not establish acceptance of this new source. Next candidate should improve these foundations rather than accumulating isolated machine templates. Build and retarget the UI suite only in a separate native directory when ready; do not overwrite the HF1 gate.
