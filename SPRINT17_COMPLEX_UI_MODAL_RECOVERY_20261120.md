# Sprint 17 — Complex Windows UI: native modal recovery and selection diagnostics

Date: 2026-11-20. This is an **automation-only** repair. The CADWorkbench C++ application, executable, geometry algorithms and original Sprint 16 source manifest are unchanged.

## Live Windows evidence that prompted the repair

The 21-scenario run in `CADWorkbench_UI_Evidence\20261120_151658_489` ended with **12 PASS, 9 AUTOMATION_BLOCKED, 0 FAIL**. The nine blocked cases were: `p_history_reload_edit`, `a_component_reload`, `a_rigid_joint_parent_link`, `a_revolute_motion`, `a_motion_undo_redo`, `a_prismatic_translation`, `s_folded_edit`, `s_folded_edit_undo`, `d_revision_preservation`. The three reopening workflows left a native `Open CAD scene` (#32770) file picker visible. Several Save As workflows left the Qt Ctrl+K palette visible rather than the `Save project` picker. Revolute/prismatic creation produced `Create revolute joint` and `Create prismatic joint` message dialogs, not the expected parameter form. That last pattern may indicate a two-body selection/precondition problem and **must not be mislabeled a CAD geometry defect**.

## Implementation

- If the native open picker remains visible after setting the filename and invoking Open, use a CAD-process-verified Alt+N/Enter retry and only mark reopened once the CAD window title confirms the selected scene. Never type into the main window if the file picker has vanished.
- On explicit Save As workflows, if `Save project` cannot be found, dismiss a verified CAD command palette and try `Ctrl+Shift+S`. Do not send keystrokes while another CAD-owned modal is present. A saved-file assertion still requires the output file to exist.
- Recognize CAD error dialogs titled `Create revolute joint` and `Create prismatic joint` when the test expected the numerical joint form; report `PRECONDITION_BLOCKED` with the selection route, not a geometry failure.
- Read the app's exact inspector label `N bodies selected` where accessible to detect incorrect multi-selection. If Qt does not expose the inspector label, its absence is **unknown**, not proof that zero bodies are selected.
- New cross-platform regression tests for these cases and risky keyboard safeguards.

## Testing performed locally

Cross-platform Python/source regression: **359/359 PASS**. These tests use mocked Win32/Qt dialogs; **the repair itself is NOT yet live-verified in Windows**. C++/native CTests and user-saved engineering projects are untouched.

## Recommended Windows sequence

1. Apply `APPLY_SPRINT17_COMPLEX_UI_MODAL_RECOVERY.ps1 -ExistingRoot <existing Sprint16 CADWorkbench root>` on the existing Windows installation. It validates the Sprint16 protected source manifest, checks the installed complex automation driver hash, and creates a backup.
2. Run the full complex UI launcher with `-Only "p_history_reload_edit,a_component_reload,a_rigid_joint_parent_link,a_revolute_motion,a_motion_undo_redo,a_prismatic_translation,s_folded_edit,s_folded_edit_undo,d_revision_preservation"` to focus on the nine blocked cases.
3. Share new `report.json`, the complex launcher log and relevant `driver_diagnostic.json`/screenshots. If joint dialogs become `PRECONDITION_BLOCKED`, verify whether the inspector showed `2 bodies selected`; that may require adding Qt accessibility identifiers in a later compiled CAD release.
4. If the nine cases run, repeat all 21. Do not count the 60 formal acceptance cases as completed just from these automation results.

The user requested menu-first command invocation, Ctrl+K search as the fallback and graceful skip of unavailable features; these rules remain unchanged.
