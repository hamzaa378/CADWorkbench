# Sprint 17 post-run selection and folded-input QA repair (2026-11-20)

## Grounded Windows evidence

The original 21-workflow Windows run yielded 12 PASS, 9 AUTOMATION_BLOCKED, 0 FAIL. After the modal-recovery overlay, the targeted nine yielded 3 PASS, 3 assertion FAIL, and 3 PRECONDITION_BLOCKED. The three recovered PASS workflows were history reload/edit, component reload, and drawing revision preservation.

The three remaining joint setup cases displayed `Create revolute joint` or `Create prismatic joint` instead of the expected input dialog; actual Qt `MainWindow::createRevoluteJoint` and `createPrismaticJoint` return a warning when `selectedIds().size() != 2`. The rigid-joint scenario saved a file without a persisted `parts[1].assembly_joint.type`: the previous scenario did not detect the rigid-joint validation dialog before asserting the scene field. These are **not proven CAD joint solver bugs**.

The folded edit scenario saved `-90` instead of the requested `-60`, and the folded undo scenario could no longer find the stored folded definition. Qt `Edit folded sheet-metal body` uses three QLineEdit controls and two QDoubleSpinBox controls. The driver previously accepted keyboard fallback without proving these input fields were changed. The application may have received unchanged values; a live Windows inspection of the new captured controls and scene data is needed before treating this as a CAD source defect.

## Repair (automation-only, no rebuilt executable)

- Prefer anchored adjacent QTreeWidget Shift+Down selection over unverified Ctrl+click in the broad UIA candidate list.
- Add independent `assert_selection(count=2)` immediately before each rigid, revolute or prismatic joint command. Inspect actual Qt selection inspector text or SelectionItem pattern; **unknown is AUTOMATION_BLOCKED**, and an observed mismatch is PRECONDITION_BLOCKED. This avoids falsely blaming the joint solver.
- Recognize rigid-joint error dialogs before attempting to save and assert joint data.
- Read back the three textual inputs in the folded-sheet editor when accessible. If keyboard fallback cannot verify input, a persisted mismatch becomes AUTOMATION_BLOCKED rather than a confirmed CAD failure. If the inputs are independently verified and the scene still disagrees, retain a true FAIL assertion.
- Require the changed folded bend to be present in the *pre-undo saved scene* before testing Undo. This prevents a no-op edit followed by Undo of model creation from being misdiagnosed as broken Undo.
- Keep menu-first / Ctrl+K fallback and skip truly unavailable commands. Do not classify menu placement as an error.

## Verification boundary

- Cross-platform Python unit tests: 367/367 pass.
- `audit_complex_suite.py`: 21 scenarios / 327 steps / 0 errors / 0 warnings.
- No Windows GUI test or MSVC rebuild was executed in this Linux environment. The verified Sprint16 CAD executable, source manifest and native compiled build remain unchanged in the overlay install path.
- Recommended Windows retest: `a_rigid_joint_parent_link`, `a_revolute_motion`, `a_motion_undo_redo`, `a_prismatic_translation`, `s_folded_edit`, `s_folded_edit_undo`.

## Result interpretation

- PASS only when independent assertions complete.
- PRECONDITION_BLOCKED if the inspector or a CAD warning proves required model selection/setup absent.
- AUTOMATION_BLOCKED if Qt controls or entered input values cannot be confirmed.
- FAIL if verified input and persisted CAD scene disagree. Preserve actual files and screenshots for geometry diagnosis.
- No actual Windows results for the patched six scenarios yet; do not raise engineering acceptance percentages on this patch alone.
