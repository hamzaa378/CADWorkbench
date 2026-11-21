# Sprint 17 — Two-stage folded-sheet edit confirmation (2026-11-20)

## Windows evidence

In the latest user-reported targeted Windows run, 4/6 previously unresolved assembly workflows passed. Both remaining folded-sheet workflows were AUTOMATION_BLOCKED: the saved second bend angle was still -90°, although the workflow requested -60°. This is not proof of a CAD defect.

## Source-grounded cause

`src/ui/MainWindow.cpp`, `MainWindow::editFoldedSheetMetal`, accepts the first five-field Qt editor, previews edited geometry using `document_.previewFoldedSheetMetalEdit`, then presents a *second* `QMessageBox::question` entitled `Review folded-body change` with Yes/No and **No as the default**. Only an explicit Yes calls `document_.editFoldedSheetMetalWithDevelopments` to commit the edited source. The previous test definitions skipped this second approval, then invoked Save As. An uncommitted -90° bend is the expected result if the preview is rejected.

## Changes

- Both `s_folded_edit` and `s_folded_edit_undo` now explicitly accept `Review folded-body change` with **Yes** immediately after the edit dialog.
- The Win32/UIA driver clicks an accessible **Yes** button, if available; otherwise, only after verifying the CAD-owned review dialog is foreground, it uses Alt+Y. It never uses Enter for this review, as the default is No.
- The driver verifies the review dialog actually closes. If not, it raises `AUTOMATION_BLOCKED`, not a geometry failure.
- The scenario audit fails if either workflow loses the explicit second confirmation.
- The undo workflow retains its existing assertion that the -60° edit persisted **before** invoking Undo; the final scene must return to -90°.

## Verification boundary

- Offline test suite and source checks pass. Real Windows Qt response to the explicit Yes action is **not yet verified**.
- A pass requires the saved `.cadscene` to contain bend angle -60°; after Undo, -90° must return. Merely closing a dialog is not sufficient.
- If the driver still reports `AUTOMATION_BLOCKED`, collect the HTML/JSON report, scenario screenshot, and native dialog diagnostic; do not claim a CAD failure until the input and confirmation are proved.
- Existing CAD C++, compiled executable, native build directory, and 130 native CTest registrations remain untouched.

## Deployment

Apply `CADWorkbench_Sprint17_FoldedReviewConfirmation_Overlay_20261120.zip` to the verified Sprint 16 installation with `APPLY_SPRINT17_FOLDED_REVIEW_CONFIRMATION.ps1 -ExistingRoot <root>`; it backs up changed automation files. Then run `RUN_SPRINT17_COMPLEX_ENGINEERING_WINDOWS.ps1` with `-Only 's_folded_edit,s_folded_edit_undo'` and the previously installed Python 3.13 environment.
