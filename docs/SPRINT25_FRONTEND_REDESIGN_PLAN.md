# CADWorkbench frontend redesign plan (Sprint 25 source checkpoint)

**Plan only. No UI files are modified by Sprint 25. No native executable is built.**

## Starting point and constraints

The current Qt desktop source already has a browser dock, assembly dock, properties dock, timeline dock, tool search, SketchCanvasDialog, CadViewport, and engineering/planning dialogs. All 13 `src/ui` files remain byte-identical to the last UI-updated Sprint 18 source. Rather than cloning Fusion 360's appearance, focus on completing an engineer's working loop: part → parametric edit → assembly → drawing → manufacturing review.

Do not publish the private Windows UI automation scripts or the collected screenshots as part of the public GitHub source. Retain a private acceptance suite and independently review release evidence. Source-only tests never substitute for native Qt/MSVC builds or operator acceptance.

## Release A — navigation and design environment (estimated 3–5 engineering weeks)

- Consolidate the existing workspaces under a consistent ribbon/toolbar with `Design`, `Assembly`, `Drawings`, `Sheet Metal`, `Manufacture`, and `Inspect`. Keep legacy commands reachable and maintain keyboard shortcuts.
- Make the model browser show a stable hierarchy: document → assembly path → component occurrence → feature history → reference dependencies. Highlight the current item in viewport, browser and property inspector together.
- Replace multi-modal dialogs with staged, undo-safe property panels where practical; preserve Esc cancellation and confirm-before-commit semantics.
- Add task-oriented recent file/project access, clear unsaved-state indicator, unit system display, contextual Help, status feedback, and searchable commands with synonyms.
- Add accessibility tests for keyboard-only navigation, high-DPI scaling, focus order, and meaningful error text.

**Acceptance:** existing 21 Sprint 17 and 160 Sprint 18 workflows still work on the then-built candidate; manually verify keyboard control and view selection. UI design targets are not completion claims.

## Release B — genuinely editable parametric timeline (5–9 weeks)

- New history inspector shows feature dependencies and affected drawings, not just a flat list.
- Preview geometry edits using detached model staging, display source revision tokens, and warn about ambiguous persistent edge/face references. Explicitly prompt for re-selection when an OCCT witness cannot be mapped uniquely.
- Offer edit/reorder/suppress/rollback controls only for the validated feature-node types. Do not silently reorder nodes with dependency conflicts.
- Surface one operation's one-step undo/redo receipt; render blocked-result reasons for stale source fingerprints and unacknowledged drawing impacts.
- Add viewport comparison of before/after geometry only after source-staging correctness is demonstrated in native testing.

**Acceptance:** representative 10–100 feature chains with sketch edits, downstream dependent bodies, save/reopen, a rejected stale change, and a deleted/ambiguous witness. Rollback must restore identical bodies and history.

## Release C — professional assembly workspace (5–10 weeks)

- Expose component occurrence tree, mate/joint editor, constraint conflict diagnostics and permitted joint coordinate ranges.
- Add motion timeline with simple keyframe curves, play/scrub/reset, joint-rate annotations and clearance heatmap.
- Distinguish **observed collision**, **conservatively certified clearance under supplied speed bounds**, and **unresolved / review required**. Never display a green safety badge for unresolved intervals.
- Show involved body IDs, time span, minimum observed gap, assumptions, and suggested mitigation actions. Keep exact OCCT checks on a worker with cancellation and progress.
- Provide component isolation, ghosting and contact highlighting, and a report export that never changes the document.

**Acceptance:** double-joint assembly, constrained four-bar, two independent arms, change of a joint limit, and an obstacle missed by endpoint-only checks. Compare CAD-rendered poses with the joint solver output.

## Release D — drawing-to-manufacturing review flow (4–8 weeks)

- In the drawing workspace show source model revision, stale sheet/annotation state, projected views, dimensions, BOM revisions, and explicit acknowledge/reissue actions.
- Introduce a guided `Manufacturing Review` wizard: (1) design snapshot and changed parts, (2) drawings/BOM, (3) traceable measurements and tooling constraints, (4) reviewer sign-off handoff preview.
- Make release gates actionable and copyable: identify exact part ID, drawing sheet, stale geometry token, missing instrument ID or review role. No implicit signoffs.
- Keep exported handoffs **UNISSUED_REVIEW_ONLY**, with independent role approval outside the application until a genuine authorization system is implemented and audited.
- Preview all output filenames and hashes; integrate explicit error recovery without overwriting old handoffs.

**Acceptance:** unchanged revision, changed sketch affecting two bodies, stale drawing, missing inspection evidence, reused configuration evidence, removed sheet, and aborted handoff with no partial published package.

## Release E — reliability and productivity (3–6 weeks, parallel where safe)

- Async geometry operations with UI thread responsiveness and a cancel button; read-only progress updates linked to staged transaction IDs.
- Document recovery panel listing verified independent backup copies; verify SHA-256 before offering to open a copy as a *new* document, never overwrite the current scene on recovery.
- Incremental browser/timeline refresh for long histories; virtualization for >1,000 tree rows; configurable performance budgets and telemetry only with user opt-in.
- Autosave only after a separate crash-recovery design review (current Sprint 25 checkpoint is a manually requested copy of an already saved file, **not** unsaved-change autosave).
- Focus on rendering responsiveness for 100–1,000 component assemblies; lazy-loading is not claimed implemented.

## UI implementation order and release rules

1. Freeze last verified UI code and add stable user-visible terminology/interaction contracts.
2. Implement Release A and the foundation of B in new Qt UI branches, using the saved engineering backend adapters.
3. Integrate C and D only after their native C++ adapters compile and scene persistence is verified.
4. Do native Windows MSVC/Qt/OpenCascade builds in consolidated checkpoints, then all 130 CTests and the private GUI acceptance suite.
5. Keep manual engineering acceptance separate: the 60 formal manual cases remain pending until actual operators verify them.

## Effort

About **20–38 experienced full-time engineer-weeks** across the main stages, with overlapping work and a dedicated native build/QA gate. A small, highly skilled multi-person team could complete selected workflows in 3–6 calendar months; a solo developer typically needs longer. This is an estimate, not a delivery promise.

## Non-goals of this source-only checkpoint

No Qt redesign, no new `.exe`, no cloud PDM, no manufacturing certification, no unrestricted parametric topology naming, no exact continuous proof for arbitrary rotating deformable mechanisms, and no licensed/guaranteed Fusion 360 parity.
