# CADWorkbench Sprint 17 – Browser and Evidence Repair (20 November 2026)

## Why this version exists

Live Windows run reported `Expected 1 bodies; observed 0` after reopening a saved box, and `Cannot access body row 0; 0 candidate UIA rows` although the screenshot visibly showed a `Parametric Extrusion` in the Design Browser. The CAD executable was already Windows-build verified and the basic manual smoke test passed 8/8. These errors require verification of the automation observation mechanism before declaring a geometry failure.

## Corrective changes in the automation only

1. Body count is read from the persistent `Showing M of N bodies` Design Browser summary, falling back to the transient status bar. Counts are not inferred from body display names, and view filtering does not change the model total. Unconfirmed or contradictory UIA observations are `AUTOMATION_BLOCKED`, not geometry `FAIL`.
2. After *Open CAD scene*, the driver verifies that the CADWorkbench main-window title changes to the expected `.cadscene` filename and the open dialog closes. Only then can it cross-check the actual saved JSON `parts` array to avoid false body-count failures when the Qt tree cannot be enumerated. Merely finding a scene file on disk does not prove it loaded.
3. Body selection accepts **any** real body display name, not only Box/Constrained/Folded/Cylinder. With inaccessible row children, it tries a verified Design Browser tree focus navigation, followed by the five specifically sourced scope controls (`All`, `Hidden`, `Stale`, `Solids`, `Surfaces`) and the Qt Tab/Home/Down focus sequence. It never uses hard-coded pixel positions, OCR or unrelated application windows.
4. Removed discovery-only `command_probe` from the end of `parametric_solid` and `folded_geometry`: geometry assertions and command presence now have distinct outcomes. The separate discovery scenarios remain.
5. Menu discovery now checks a found action is enabled. A disabled command is not counted as a discoverable executable action. Menu-first, Ctrl+K fallback, `NOT_AVAILABLE` semantics are preserved.
6. Each blocked or failed scenario writes `driver_diagnostic.json` containing the precise operation, CAD-owned window titles, bounded UIA controls, and control accessibility. Screenshots and native CAD save-dialog diagnostics are still retained.
7. Added an offline scenario/source consistency audit. Its output is not engineering acceptance evidence.

## Scope and verification

No C++, Qt or OCCT implementation changed; the precompiled `build/Release/CADWorkbench.exe` and verified Sprint 16 manifest remain untouched. Automated Python regression tests and the offline source audit run in Linux. The *Windows-specific driver changes still require live Windows acceptance* before claiming any GUI workflow passed.

### Launch in a fresh PowerShell session (after installing the overlay)

```powershell
Set-Location "$env:USERPROFILE\Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench"
$python = "$env:USERPROFILE\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe"
$exe = Join-Path (Get-Location) 'build\Release\CADWorkbench.exe'
if (!(Test-Path $python)) { throw 'UI Python environment missing' }
if (!(Test-Path $exe)) { throw 'CADWorkbench.exe missing' }
& $python .\automation\windows_ui_preflight.py
if ($LASTEXITCODE -ne 0) { throw 'UI dependency preflight failed' }
& $python .\automation\audit_ui_scenarios.py
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RUN_SPRINT17_UI_WORKFLOWS_WINDOWS.ps1 -ExePath $exe -Python $python -AllowActiveDesktop -Only 'box_save_reopen,parametric_solid'
```

Run the whole 16-scenario suite only after inspecting focused results. Leave the host Windows session unlocked, awake, in a secure location, and do not use the mouse/keyboard during desktop automation. Network access is unnecessary once dependencies are installed.

## Report interpretation

- **PASS**: all relevant assertions verified. A functional test passing does not imply engineering acceptance.
- **DISCOVERED**: feature/action found; function not tested.
- **NOT_AVAILABLE**: neither enabled menu route nor command search matched; continue testing, *not* a UI inconsistency.
- **AUTOMATION_BLOCKED**: Qt accessibility, file-open confirmation, modal focus, or another driver observation is incomplete; not evidence of a CAD geometry bug.
- **PRECONDITION_BLOCKED**: test setup/model state is insufficient.
- **FAIL**: a verified assertion contradicted the expected engineering/model or saved-file state.

A remaining limitation is native Qt focus navigation: the new browser fallback is source-grounded but has **not been proven** on this particular Windows Qt build. If it still fails, share `report.json`, the scenario's `driver_diagnostic.json`, and screenshots. Do not re-label an inaccessible widget as a product regression.

## Next automation targets

Use dependable scene-file/title verification and selected-body operations as the foundation for actual scripted parametric dimension editing, fold-to-flat consistency, drawing-source update and assembly joint motion. Discovery-only checks cannot substitute for these multi-step engineering workflows. The 60 formal manual acceptance cases remain independent.
