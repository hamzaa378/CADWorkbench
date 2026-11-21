# Sprint 17: Save-file dialog recovery (Windows UI overlay)

## Reported evidence

The first Windows UI run completed command discovery but blocked on Qt dialogs.
After the dialog overlay and PowerShell launcher fix, both `box_save_reopen`
and `parametric_solid` proceeded beyond geometry creation/body count but failed
at `save_file`, reporting `Output missing or too small: *.cadscene`.
This does **not** establish a CAD geometry failure. The former driver chose
`edits[-1]` when it could not locate a labeled File name input and returned
without waiting for the expected file to exist.

## Repair

- No C++/Qt CAD sources or compiled application were modified.
- The driver now prioritizes verified filename editors (UIA name / id 1148 /
  FileNameControlHost) and refuses to assume the last Edit is the filename.
- Qt-native fallback uses the title- and process-verified modal before Alt+N.
- The save step waits for the exact expected file path and rejects ambiguous
  outcomes as `AUTOMATION_BLOCKED`, not a CAD geometry `FAIL`.
- If the dialog remains visible after an unsuccessful attempt, a second
  verified keyboard attempt is allowed. There is no blind re-save after an
  unknown dialog closes.
- On failure, the report lists the available filename controls, files in
  the test workspace, and visible CAD-process windows. When possible it saves
  a process-scoped `file_dialog_diagnostic.png` and links it in the report.
- Tests cover bad filename selection, successful Save output, safe fallback,
  missing files, and report screenshots.

## Windows run

Use `APPLY_SPRINT17_SAVE_DIALOG_FIX.ps1 -ExistingRoot <verified Sprint16 root>`.
This preserves the already compiled app and active Sprint17 launcher.
Then run `RUN_SPRINT17_UI_WORKFLOWS_WINDOWS.ps1` using the **existing** standard
Python 3.13 UI environment and `-Only "box_save_reopen,parametric_solid"`.

If the scenarios remain blocked, upload the newest `report.json` and the
scenario-specific `file_dialog_diagnostic.png` file. A new full native build is
**not** required. Never count command discovery or dialog button clicks as
an end-to-end workflow PASS.

## Verification limits

Python/source tests and portable static audits run in the non-Windows
container. The Windows file picker, Qt6, UIA, and actual native saving
still require a real Windows run. Formal 60-scenario engineering acceptance
is separate from this UI smoke suite.
