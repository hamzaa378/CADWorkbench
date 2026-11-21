# Sprint 17 extended engineering UI workflow automation — 2026-11-20

## Purpose and scope

This is **automation only** for the *user's existing verified Sprint 16 binary*. No native C++, Qt UI, OCCT implementation, CMake, or compiled executable is changed. It follows the user rule: execute via the visible menu if possible; otherwise search with Ctrl+K; if neither command is available, record NOT_AVAILABLE and move to the next independent scenario. The runner does not treat a command's location as an inconsistency.

The successful two-scenario live Windows baseline (box save/reopen and parametric solid) was reported by the owner on 2026-11-20. The **new 21-scenario suite has NOT been run against the Windows app** in this environment; its UI status is pending. Source audit and Python test results are not substitutes for actual Windows GUI execution or engineering signoff.

## Real engineering workflow cases

| Domain | Scenarios | Verification types |
|---|---:|---|
| Parametric | 5 | dimensional expressions, real hole features, geometry-token changes, undo/redo, reopened native scenes |
| Assembly | 7 | reusable component definitions, occurrence identity, 55 mm placement, rigid/revolute/prismatic joints, drive state and undo/redo |
| Sheet metal | 4 | signed bends, linked flat-source identity, edited fold geometry, refold CSV, undo |
| Drawings | 3 | actual SVG export, drawing revision linkage, upstream-edit stale-token retention, reviewed regeneration, scene round-trip |
| Quality/revisions | 2 | integrated preflight dialog, named history manifest with real snapshot bytes |
| **Total** | **21** | **322 scripted steps** |

The existing 16-scenario smoke/discovery suite is preserved and can still run through `RUN_SPRINT17_UI_WORKFLOWS_WINDOWS.ps1`. The new suite does **not** count 21 manual acceptance cases as passed. Some automated workflows contain multiple engineering assertions; others may be blocked by imperfect Qt accessibility and must not be marked as CAD defects without evidence.

## Required environment

- Windows machine where the verified CADWorkbench Sprint 16 binary has already been built.
- Python 3.13 64-bit environment at `%USERPROFILE%\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe` with `pywinauto`, `pywin32`, `comtypes`, `pillow` installed (the owner already confirmed this environment on 2026-11-20).
- Fully interactive **unlocked**, awake Windows desktop. The automation will control the mouse/keyboard while running. No internet needed once dependencies are installed.
- Isolated synthetic test workspaces under `%USERPROFILE%\Downloads\CADWorkbench_UI_Evidence\<timestamp>\<scenario>` only. Do not treat the test data as production or manufacturing certified.

## Changes and guardrails

- A second scenario inventory `automation/sprint17_complex_engineering_scenarios.json`, with 21 independent, source-referenced workflows.
- `compare_scenes` asserts identity, change, or invariance of precisely named native CAD JSON fields across saved scene revisions. Comparisons are performed on bounded local files; no private user project data is read.
- `assert_revision_history` checks the external `<scene>.history/manifest.json` and verifies referenced native snapshot content; this catches a revision action that merely popped up a dialog.
- Extended Qt browser keyboard selection for **adjacent** rows with an existing verified focus anchor. Never send multi-selection shortcuts to an unverified target; non-adjacent inaccessible rows are AUTOMATION_BLOCKED.
- The exact Qt label `Export reviewed revision...` is explicitly allowed for the reviewed drawing regeneration step.
- New `--suite`/`-Suite` and `--max-minutes`/`-MaxMinutes` options. The runner **stops starting new scenarios** after the budget and records remaining cases NOT_RUN_BUDGET; it finishes a currently active scenario. This is not a hard wall-clock process kill.
- Synthetic saves and exports are scoped to per-scenario evidence directories. No commands target user-owned CAD scenes, and no application binary is overwritten.

## Run

After applying the overlay, from a new PowerShell prompt:

```powershell
Set-Location "$env:USERPROFILE\Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench"
$python = "$env:USERPROFILE\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RUN_SPRINT17_COMPLEX_ENGINEERING_WINDOWS.ps1 -Python $python -AllowActiveDesktop -MaxMinutes 60
```

For a first live preflight, limit the run to a few representative cases:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RUN_SPRINT17_COMPLEX_ENGINEERING_WINDOWS.ps1 -Python $python -AllowActiveDesktop -Only "p_engineering_dimensions,a_component_occurrence,s_folded_flat_link,d_svg_orthographic" -MaxMinutes 25
```

The PowerShell script runs the Windows dependency check and an offline scenario/source audit before starting actual Qt GUI controls. Output is a timestamped `CADWorkbench_UI_Evidence` directory with `report.json`, `report.html`, `driver_diagnostic.json` and screen images as available, plus a transcript log under Downloads.

## Status and verification boundaries

- New-scenario configuration: validated without Windows desktop.
- Offline source audit: 21 scenarios, 322 steps, 0 expected command-label errors and 0 scenario structure warnings (local verification).
- All previous Sprint 16 source files remain retained; the overlay installer checks 695 original source hashes and protects `build/Release/CADWorkbench.exe` and source.
- **Pending:** live Windows 21-workflow execution, native CTest rerun after installation (no C++ changes), independent engineering review, and the separate 60-case acceptance ledger.
- A missing command yields NOT_AVAILABLE, not an inconsistency. A UI Automation accessibility problem yields AUTOMATION_BLOCKED. DISCOVERED is not a functional pass. A file/geometry assertion mismatch after a confirmed state is FAIL. NOT_RUN_BUDGET means no execution was attempted due to the stated time budget.

## Recommended next iteration

Analyze the earliest blockers by operation name, not just final statuses. Prioritize actual functional failures and improve the respective Qt automation selectors. Develop the remaining rigorous motion loops, multi-sheet drawing dimensions, topology lineage, closed-loop assemblies, manufacturing format round-trips, and performance/workspace recovery only after the first live Windows run identifies the accessibility/driver constraints. Preserve manual acceptance as a separate auditable gate.
