# Sprint 53 delta acceptance (specification only)
Preserve S51 HF2; execute against the next verified candidate executable.
Use process-owned HWNDs and parent dialog ownership. Do not retest historical
UI cases routinely. Do not count a blocked or unexecuted case as PASS.

| ID | Required native UI scenario |
|---|---|
| D53-01 | Publish saved nonempty mechanical model; enter metadata in separate dialog; cancel once; save via native file picker; verify checksum and no active scene mutation. Reject dirty scene and overwrite. |
| D53-02 | Select library folder, filter filenames, inspect a valid package, reject corrupted package; reopen library and verify stored folder. |
| D53-03 | Extract independent editable scene via nested review and Save picker; reopen; compare geometry/metadata/history and confirm source unchanged. Reject existing output path. |
| D53-04 | Insert package into a current assembly; review duplicate overlap rejection, then non-overlapping placement; verify unique IDs and joints, undo/redo and reopen. |
| D53-05 | Select an irregular planar face including an inner loop; extrude obliquely; reject in-plane vector; cancel preview; apply after review; validate volume and undo/reopen. |
| D53-06 | Select mixed section faces, reorder in separate window, preview and commit solid loft; reject duplicate or hole-containing section; validate topology, persistence and undo. |
| D53-07 | Confirm existing fixed-shape commands still available; verify new Create group and menu actions. |

Retirement gate: existing workflow equivalence, valid geometry, persistence,
Undo/Redo, regression compatibility, native UI accessibility, and no uncovered
legacy use case. Only then move a replaced command to a compatibility submenu
or remove its duplicate entry. Never delete historical scene readers.
