# Sprint 53 — reusable model library and geometry-driven solids
Source candidate based on verified S51 HF2, via S52. No scene format migration.
Do not replace the S51 HF2 executable or run its pinned UI gate against this candidate.

## Model publishing and sharing
File > Reusable model packages > Publish saved model package. Save a nonempty
scene first. Choose a name, optional author, version, optional license/reuse terms,
and a new .cadmodel filename. The package contains the complete saved .cadscene
bytes, not an exported STEP model. It includes whatever history, geometry, drawing,
part metadata and notes were saved in that scene. Inspect the original for
confidential information before sharing. The format is not encrypted or signed.
Only load trusted model packages. The SHA-256 verifies payload integrity, not
publisher identity. No cloud service, accounts, access control or automatic
updates are included. File sharing is through ordinary file transfer.

File > Reusable model packages > Browse local model library lets a user select a
folder and remembers it in QSettings. The nonrecursive scan visits at most 256
package filenames. Filter by filename; Inspect metadata verifies the selected
payload checksum. No package is automatically loaded into the design.
Extract editable copy validates the payload by loading it into a detached scene,
then writes the original scene bytes to a new file; use File > Open to edit it.
Insert snapshot uses the existing S47 reviewed placement operation: independent
identities, preserved eligible tree joints and motion tracks, interference review.
Snapshot insertion does not preserve live feature dependencies, drawings,
stock/revision receipts or closed-loop networks. The editable full-scene copy
retains the original saved project content. Output files are new-only and never
overwrite a destination. A crash or write failure can leave a partial new file;
the reader rejects truncation or checksum mismatch. Maximum payload 32 MiB.

Format: ASCII magic line CADWORKBENCH-MODEL-1, newline; single UTF-8 JSON object
line (schema, name, author, version, license, bytes, sha256); newline; exact raw
scene bytes. Header < 16 KiB. `python tools/model_package53.py model.cadmodel`
provides offline inspection, optionally `--extract new.cadscene`. That utility
checks integrity only, not kernel validity; the application must validate the
scene. This envelope can later support thumbnails/catalogues and a separately
versioned signed registry without changing scene serialization.

## Geometry-driven solid operations
Create > Extrude selected planar face as solid: any valid planar trimmed face,
including curved edges and inner loops, with a translation vector having a
nonzero normal component. Create > Loft selected section faces as solid:
2–8 distinct planar single-loop faces, explicit reorder dialog, differing
edge counts and curved planar outlines supported where kernel compatibility
succeeds. Loft holes are rejected. Both use detached preview, stale source
reference and document revision guards, positive volume and topology validation,
and one atomic add/undo checkpoint. These are independent solids, not
associatively regenerated feature histories. Existing solids can overlap the
new solid by design; this is modelling, not an assembly collision clearance
certificate. Boolean add/cut modes are not part of these commands.

Legacy shape-specific commands are retained until native equivalence is
demonstrated. No existing command has been removed. See the migration register.
The new UI includes separate metadata and section-order dialogs, file pickers,
and a separate Apply/Cancel preview. These need native delta tests.

## Acceptance scope
See SPRINT53_DELTA_UI.md. The new native subcase in the existing articulated
scene test is included but not yet compiled/run. Independent kernel replay and
Python protocol/static tests do not establish native application acceptance.
