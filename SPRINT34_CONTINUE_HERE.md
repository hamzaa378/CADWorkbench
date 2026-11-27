# Sprint 34 — multi-part industrial assembly engineering (source candidate)

## Baseline and release boundary

Derived from `CADWorkbench_Sprint33_AllSource_FreetypeFix_20261122.zip`, including the exact Qt `QByteArray::isEmpty()` correction already used in the verified Windows build (corrected file SHA-256 `e812b11541ad2771e4a2f022a9af06db0d54ff6c3400a187c8cc1dccd9123a57`). The protected Sprint 33 executable is unchanged. Its 130 native CTests passed on Windows, nine engineering UI workflows passed individually, and the recovery browser and journal integrity passed separately; there is no consolidated 10/10 automated run yet. Those results are not transferable to Sprint 34.

This package contains source only. No new vcpkg downloads, dependency reinstall, native build, native CTest execution, or Windows UI acceptance were performed. The old 130 CTest names remain unchanged; the existing `cadcore_v170_articulated_scene_transaction` executable now also runs the new native robotic arm transaction assertions. Sprint 34 is not a production-ready design or certified mechanical model.

## Implemented

- `RobotArmLayout34.h`: deterministic bounded concept layout from five input dimensions, eight body definitions, seven parent-child links, six movable coordinates, 0/2/4 s nominal tracks, and an independent five-sample world-frame reference from the existing Sprint 29 FK planner.
- `IndustrialAssembly34.cpp`: staged creation in a disposable document via existing OCCT primitives, component creation, translation, shared jaw occurrence, BOM metadata, appearance and joint/track authoring. The live document changes only after all stages succeed, with one undo checkpoint. Empty scene only. No new scene format.
- `assemblyPoseScope34`: select any occurrence in a joint tree, resolve its root, list all movable joints parent-first, reject invalid hierarchy, limit 128 bodies/64 movable joints, reject scenes with persisted live mate/articulated networks (use their existing editors).
- `sampleAssemblyTracks34`: read-only piecewise-linear coordinate sampling for every movable joint in the selected hierarchy. Requires valid saved tracks and common time coverage; rejects extrapolation and leaves outputs intact on failure.
- `reviewAssemblyPose34`: staged actual existing OCCT rigid-pose solver, numeric occurrence-origin review and optional atomic commit. Requires complete scoped target coverage. Rejects changes that would move editable feature/history-bearing bodies or leave linked dependents stale. No geometry collision or load certificate; ordinary tree poses only.
- Two new Assembly menu commands (named UI automation objects): `Create robotic arm starter assembly...` and `Multi-joint assembly pose workspace...`. The first has a configuration form and inventory review; the second has a joint table, home-target and saved-motion-sample controls, staged numerical preview, and explicit commit. The template makes real simple solids, not sketches or mockups. The UI is not yet Windows-verified.

## Try this after a later native build

1. Create a new empty design. Assembly > Create robotic arm starter assembly. Defaults: upper 180 mm, forearm 150 mm, section 36 mm, jaw gap 24 mm, travel 8 mm per jaw. Each link range 80–600 mm; width 24–60 mm; gap 12–60 mm; travel 1–25 mm and strictly less than half the gap. Review the inventory and create. Eight named occurrences should appear, grouped in Foundation/Arm/End effector. Appearance colors are visual only; materials unassigned.
2. Check Edit > Undo (all eight bodies disappear), then Redo (all return). Save a new `.cadscene`; never overwrite a baseline project.
3. Select any occurrence in the robot. Open Assembly > Multi-joint assembly pose workspace. Load saved motion sample at 2 s. Expected targets: base turntable +30 deg, upper arm −30 deg, forearm +45 deg, wrist +20 deg, both jaws +8 mm along opposed axes. Review and apply. Check undo/redo as one pose edit. Load the 4 s sample (all zero). Cancel preview and confirm no edit.
4. Save and reopen. Verify persistent occurrence IDs, parent-child links and keyframes. Use the existing assembly navigator, BOM/parts list (jaw PN RA-007 quantity 2), and motion analysis. Run existing interference scans separately before considering design clearance. Generate existing drawing exports and STEP exports after checking dimensions, materials and geometry.
5. Test a nonempty document refusal, invalid jaw travel, out-of-coverage motion time, an untracked movable joint, and independent assembly isolation. Test the new workspace on a plain rigid occurrence tree of user-authored parts. Use existing live mechanism tools for closed loops, and existing feature rebuild tools for editable/associative components.

## Important limits

The robot is a dimensioned concept assembly: simplified solid links and joint axes, not engineered bearings, fasteners, motor housings, cable routing or certified physical connections. The mounting base is the tree root, not an immutable world constraint. Link dimensions are chosen at creation; this is not a parametric assembly-size editor after creation. The saved motion is an illustrative open-loop sequence, not inverse kinematics, control software, smooth trajectory or a collision-free path. No payload rating, motor sizing, stress/FEA, manufacturing sign-off or real robot operation is implied. Numerical preview is not live viewport playback. Existing geometry-history transformations are not generalized by this sprint.

## Verification performed here

- 4 targeted portable C++ executables passed: new robot layout (6,503 assertions), prior articulated FK (18 assertions), prior joint interpolation (230), prior rate audit (18,015).
- Full Python discovery: 1,136 tests, OK (includes five new source-contract tests; this is not the native application).
- New native robot assertions are integrated in the existing articulated CTest but are NOT executed here. They check invalid input, shared definition and independent occurrence identity, atomic creation undo/redo, scoped timeline sampling, rejection without mutation, atomic pose review/commit, expected FK placement, persistence, motion-home and BOM grouping.
- Rebuilt both exact source manifests. All original tracked files retained. Source-only verification uses the preserved S33 contract plus Sprint 34 source contract. No binaries included.

## Next development

Develop actual parameterized motor/gearbox/housing and bolted-interface geometry, component-local feature-frame propagation for moving assemblies, richer joint authoring, collision-aware sampled motion preview, exploded assembly and assembly drawings, and a second industrial fixture/conveyor workflow. Defer Windows compilation until a substantial combined update, then use the proven old dependency prefix in a NEW build directory and run all 130 CTests plus the UI regression and newly authored robot acceptance. Do not reuse the protected build directory or invoke the obsolete isolated-dependency install scripts for this candidate.
