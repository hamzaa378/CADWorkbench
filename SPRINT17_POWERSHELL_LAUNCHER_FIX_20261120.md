# Sprint 17 Windows PowerShell 5.1 quoting repair (2026-11-20)

## Observed Windows blocker
The user's installed standard Python 3.13 environment imported `win32gui`,
`pywinauto`, and `PIL.ImageGrab` successfully. But the Sprint 17 PowerShell
launcher executed an inline `python -c` statement, and Windows PowerShell 5.1
stripped its embedded quote characters. The executed Python was syntactically
invalid (`struct.calcsize(P)` / `print(PASS: ...)`). This is a launcher defect,
not a missing dependency or a CAD/Qt dialog regression.

## Correction
The launcher invokes `automation/windows_ui_preflight.py` as a script path.
The script requires standard 64-bit Python with pywin32, pywinauto, comtypes
and Pillow. No dynamically constructed Python source crosses PowerShell.
The installer verifies all original Sprint 16 source hashes and the old
launcher SHA-256, preserves the compiled CAD executable, and backs up the
superseded PowerShell script. The new preflight file is installed once.

## Test and limitations
Local Python/source tests can verify quoting-contracts and preflight error
handling. Actual Windows PowerShell 5.1 and UI modal navigation still need
a live Windows session. Once the launcher passes, run only `box_save_reopen`
and `parametric_solid` first and inspect the current `report.json` rather
than the previous (stale) report. `AUTOMATION_BLOCKED` is not a CAD failure.

The original Sprint 16 Windows executable and native 130-test baseline are unchanged.
