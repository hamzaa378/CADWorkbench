# Sprint 55 delta UI acceptance specification (not executable automation)

Use a separately compiled candidate and owner/PID/HWND-based dialog discovery. Keep the protected S51 HF2 binary and its build directory unchanged. No full historical UI rerun requested.

| ID | Required workflow |
|---|---|
| D55-01 | In the shared result dialog, choose Cut, opt into in-place, preview volume and apply; validate exact existing ID, no new body, new geometry token, downstream result and drawing stale state, Undo/Redo, save/reopen. Repeat Join and Intersect on suitable fixtures. Reject history-bearing and assembly targets, empty/no-op result and stale review. Verify dependent failure leaves all IDs, tokens and volumes unchanged. |
| D55-02 | Select two or more planar annular section faces, order in separate loft dialog, review and commit; verify expected wall geometry/volume and persistence. Reject mismatched or multiple inner loop counts and invalid through-bore. |
| D55-03 | Capture profile, select closed circular or multi-edge tangent path, inspect separate path order dialog; verify closed-path checkbox off rejects closure, opt in to produce a valid solid. Reject sharp seam, early revisit, disconnected path and stale capture. |
| D55-04 | Library dialog, trusted package metadata confirmation, separate preset selection, final summary and native Save dialog. Reopen configured copy, validate parameter values, active preset and linked outputs. Verify original package hash and active scene unchanged, cancellation and overwrite rejection; no preset produces clear error. |

Prior S52–54 delta specifications remain pending. The final UI automation should target changes relative to the verified S51 HF2 baseline, not rerun the already accepted older scenarios without reason.
