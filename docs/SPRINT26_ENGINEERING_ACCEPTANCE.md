# Sprint 26 — deferred native engineering acceptance checklist

This file is a **review checklist, not an automated UI script**, and none of these cases is claimed passed. Perform after a consolidated Windows MSVC + Qt + OpenCascade build and 130/130 native CTests. The Sprint 16 protected executable is the rollback baseline.

| ID | Engineering scenario | Required observation |
|---|---|---|
| S26-F1 | Prepare an edit affecting two dependent parts and a linked drawing | Read-only preview records source fingerprint, both root tokens, affected drawings and annotation IDs; no Undo record |
| S26-F2 | Change one feature parameter after preview | Reviewed commit refuses stale proposal; CAD geometry, drawing and undo stack unchanged |
| S26-F3 | Change source B-rep after preview | Refusal before commit; original receipt not altered |
| S26-F4 | Omit one newly stale drawing acknowledgement | Refusal with exact missing impact; no partial edits |
| S26-F5 | Commit an unchanged reviewed proposal with complete acknowledgement | Atomic multi-root rebuild, one undo restores both parts, redo restores both |
| S26-F6 | Induce a downstream OCCT rebuild failure | Original bodies, dependent geometry, drawing state and undo history retained |
| S26-A1 | Saved 5-solid workcell with a revolute joint; independently checked path solver | All 10 unordered pairs assessed, source fingerprint and geometry revisions bound |
| S26-A2 | One body has an altered geometry token | Entire review fails closed; no misleading partial report |
| S26-A3 | Hidden mid-motion collision with clear endpoints | Observed conflict or REVIEW_REQUIRED, never automatically CLEAR |
| S26-A4 | Exact solver failure / speed bound contradicted | Review fails closed, original report output untouched |
| S26-A5 | Saved document contains surface bodies | Surfaces explicitly listed as excluded; no claim of universal assembly safety |
| S26-R1 | Create checkpoint of saved design then restore to new directory | Byte-for-byte SHA-256 match; original file unchanged |
| S26-R2 | Try to restore to an existing directory or original path | Operation refused; no overwrites |
| S26-R3 | Tamper with checkpoint or receipt checksum | Restore refused, output absent |
| S26-R4 | Simulate interrupted restore / disk-full | No active-scene mutation; inspect cleanup of partial new folder |
| S26-R5 | Open restored `.cadscene` manually | Reopen succeeds, part count and important dimensions match original saved version |

Do not treat these as evidence until screenshots/logs and actual native outcomes have been inspected. Separate formal 60-case engineering manual acceptance remains open.
