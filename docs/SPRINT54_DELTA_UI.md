# Sprint 54 new-feature acceptance specification (not executable UI tests)
Run on next separately built candidate. Owner/PID/HWND verification, separate
input windows, explicit nested parent dialogs and native file-picker checks.
Retain S51 HF2 executable. Do not rerun old UI cases routinely.

| ID | Required workflow |
|---|---|
| D54-01 | Select planar face, separate axis/angle dialog, full and partial revolve; reject crossing and off-plane axes; cancel/commit; compare volume, undo/redo and reopen. |
| D54-02 | Capture planar face, switch selection mode, select open connected edges, reorder in separate path dialog, reverse first edge when needed, preview/apply, validate straight/curved path and inner-loop profile. Reject disconnected, duplicate, closed, sharp-corner or stale path. |
| D54-03 | New common result window for extrusion, loft, revolve and sweep; check independent result, Join/Cut/Intersect copies, missing/ineffective/disconnected results, stale preview rejection and unchanged source IDs, histories and volumes. |
| D54-04 | Import trusted package: Open picker, review metadata, choose folder, copy exact bytes; reject corrupt package and existing filename. Verify remembered folder and current scene unchanged. |
| D54-05 | Compare two revisions through sequential native Open pickers; check identical bytes, changed version, version conflict, different family and conflicting terms, and no model mutation. |
| D54-06 | Verify legacy profile commands remain accessible and new Face solids group is visible; check keyboard cancellation and focus restoration for nested dialogs. |

Use the combined S53/S54 final dialogs, not stale S53-only screen assumptions.
