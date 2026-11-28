# Sprint 49 — Reusable engineering foundations

Source-only candidate based on exact verified S48 archive manifest `ec5220bbc661c01ea86f029befad7e49cb12c4c224e50cceb8b6b67383828478`. Planning allocation 75% engineering / 20% UI / 5% QA and packaging (not measured time). Protect the original S41 HF1 executable and S44 GitHub checkpoint. No project schema migration.

## 1. Assemblies and motion

Assembly > Review absolute-anchor motion links (Industrial > Compose). The reusable `MotionRelations49.h` defines absolute anchors, bounded coordinates and a deterministic acyclic pose-coordinate resolver; roots may be overridden but followers cannot be directly driven. The S47 schedule compiler now shares the absolute affine evaluator, while retaining its prior relative-mode behavior. Use `follower = followerAnchor + ratio*(leader-leaderAnchor)` with native degree/mm coordinates, including mixed units. Absolute anchors avoid drift when a follower's current pose changes. Chains, duplicate followers, cycles, invalid root limits and out-of-range resulting keys are rejected. Save/load a versioned external JSON link recipe bound to stable joint/body/occurrence identities, joint types and limits. Changed current pose and keyframes are deliberately allowed; every reapplication requires full sampled scene review. Existing S48 recipes remain separate and unchanged. Reviewed tracks commit through the existing scene transaction. No live links inside scene serialization, closed-loop solving or continuous contact certification. The portable graph resolver is a foundation for those later additions, not yet wired to direct native pose editing.

## 2. Parametric modelling and configuration studies

Edit > Engineering equation worksheet > Compare configurations. Select a blank independent dimension alias and enter 2–12 distinct numeric values (mm or pattern count). `ConfigurationSweep49.h` generates independent worksheet rows and unit-checked plans from the original baseline. Linked worksheet formulas are evaluated for each case; invalid numeric/unit/range/count or cyclic expressions reject the entire algebraic setup without partial results. Native previews then use the existing detached geometry rebuild for each valid case and report success/rejection separately. No live changes, automatic best-design selection, persistent variant catalog or cross-body live formula graph. Next: named variant sets, reviewed selected-variant application and topology-aware dependent regeneration.

## 3. Associative drawing transactions

File > Review drawing source batch > Also review and repair stale witnessed edge dimensions. Opt-in combined review invokes existing kernel witness recovery and measurement checks on a detached scene, then validates source geometry/data tokens and renders selected SVGs in memory. Up to 12 sheets; one undo checkpoint for the whole batch; ambiguous, missing or legacy index-only stale annotations and stale GD&T block the entire operation. No automatic dimensional approval, GD&T approval or issuance. Original source-refresh-only mode preserved. Next: geometry-linked dimension witness diagnostics, opt-in auto preview after model edits and explicit approval routing.

## 4. CAM foundation

Inspect > Nominal facing path planner (Industrial > Manufacture). `NeutralPath49.h` defines shared move/plan types and checks path envelope, finite coordinates and rates, vertical descent/retract and clearance-only XY rapids; both peck drilling (S48) and facing use it. `NeutralMachining49.h` generates a bounded raster over rectangular stock with explicit stepover (at most 80% of tool diameter), stepdown, plunge/cutting/rapid feed and safe plane. X overhang equals tool radius; unobstructed stock vicinity and a suitable plunging tool are assumed. Every layer retracts to clearance. Default 100 x 80 x 10 mm stock, 20 mm tool, 1 mm removal, 0.5 mm stepdown, 10 mm stepover gives 40 moves, 2517.222... mm nominal travel. Neutral unissued CSV only, no NC code, no stock-removal simulation, tool-holder or fixture model, spindle/acceleration model, process-specific feeds or machining safety certification. Next: model-based feature recognition, stock/tool coordinate setup, pocket and contour strategies, tool libraries and visualization.

## Reuse and maintainability

New Qt tools moved into `src/ui/EngineeringFoundations49.cpp` with small entry points in MainWindow. No other 11 protected original UI files modified. Four historical static tests updated only for explicit additional UI module inventory and new ribbon action, keeping the old file-hash guards. No original formal acceptance criteria changed. Original source version and v24 scene format remain intact.

## Verification evidence

- New portable suite: 10,348 assertions per compiler run (GCC and Clang); 1,000 randomized motion graph cases, 98 valid configuration sweep trials, 1,000 randomized facing layouts; rejection and output rollback checks. The first trial at count 1 was corrected to count >=2, retaining the original equation rule.
- Four focused portable suites passed per compiler: new foundations, S47 composition, S48 gap closure, S39 equations. 104 suites registered; remaining 100 not freshly run this pass.
- Python: 1,209 executed tests, 1,206 passed, 3 skipped, after explicit UI-inventory test updates. Python kernel-reference tests are separate from Qt/native execution.
- Native regression additions: `foundations49()` (two-sheet rejection on stale GD&T, detached preview, atomic repair, undo/redo, reopen) plus anchored track assertion in `assemblyComposition47()`. Uncompiled/unrun. No new standalone kernel model generated. 130 native CTest registrations retained.
- 60 formal acceptance cases remain unapproved. Source checks do not establish native geometry correctness or UI usability; compile and retarget native/UI tests in a separate build directory when ready.
