# CADWorkbench Sprint 23 — Source-only production integration checkpoint

Date: 2026-11-21. **NO native Windows Qt/OCCT build and NO new executable were produced.**

## Source lineage

Base: `CADWorkbench_v170_Sprint22_IntegratedEngineering_GitHub_Source_20261121.zip`.
Cumulative C++ tree retains the earlier verified UI implementation from Sprint 18.
This source is a **candidate**, not a native-verified CADWorkbench release.
The previous Windows executable and Sprint 18 GUI acceptance records remain protected.

## New source implementations

1. `src/core/ReviewedFeatureCommitPolicy.h`, `ReviewedFeatureCommit.h/.cpp`:
   strict structured parsing of SceneDocument's detached multi-body feature preview,
   fingerprint and per-body geometry-token preconditions, exact explicit drawing
   stale-sheet/annotation acknowledgements, then a call to the EXISTING
   `SceneDocument::setShapeFeatureTreesBatch`. That API independently rebuilds
   OpenCascade geometry and linked descendants and creates one undo checkpoint.
   No direct geometry data writes or drawing approvals are performed by this gate.
   Acknowledgement acknowledges NEED FOR REVIEW, not successful engineering signoff.
2. `src/core/ChangeHandoffGate.h`, `ChangeHandoffSceneAdapter.h/.cpp`:
   compares actual prior/current saved document body and drawing inventories,
   closes the dependency impact graph, rejects stale revisions and exact drawing
   acknowledgement mismatches, then invokes the Sprint 22 revision-bound
   UNISSUED handoff; this independently revalidates current source identity,
   evidence, reviewers and SHA-256-inventoried export transaction.
   No fabrication order or authenticated approval is issued.
3. `src/core/ConfigurationReleaseMatrix.h`:
   separately checks per-configuration shop jobs and provenance, prevents
   measurement evidence IDs being reused across variants, reports blockers,
   and refuses blanket family readiness if any variant lacks evidence.

## Verification (Linux/source only)

- 59/59 portable C++ regression executables passed (3 new suites).
- 1216/1216 Python/source/reference tests passed (10 new contract tests).
- The 130 native CTest registrations are retained, NOT executed for Sprint 23.
- Newly added native adapters are included in CMake but have not been compiled
  by MSVC/Qt/OpenCascade. API compatibility, integration and undo/redo must be
  verified during the eventual Windows native build.
- Source SHA256 manifests regenerated for this checkpoint and preflight passed.

## What the new source does not do

- No new UI controls; it adds callable native APIs for subsequent integration.
- No automatic topology naming in all geometry cases; OCCT witnesses can be
  ambiguous and require manual reattachment.
- No continuous exact rotational collision certification.
- No CNC CAM, solver-grade FEA, PCB CAD, cloud PDM or authenticated signatures.
- No new Windows executable, no CMake configure/build, no native CTest run.
- The 60 formal manual engineering acceptance scenarios remain open.

## Native integration and verification backlog

1. Build with the user's Windows vcpkg/MSVC/Qt/OpenCascade environment once
   multiple accumulated sprints are ready, then rerun full 130 native CTests.
2. Add native tests for feature-edit receipt revisions, stale-document refusal,
   exact drawing impact acknowledgements, one-undo behavior and failed tool rollback.
3. Test change-handoff against saved/reloaded real CAD scenes (fresh and stale
   geometry, missing/reused evidence, drawing deletion and safe package rollback).
4. Expose the review workflow through a real UI with explicit preview and human
   acknowledgement, avoiding implicit approvals.
5. Then rerun relevant Sprint 18 GUI engineering workflows and the separately
   controlled formal manual acceptance suite.

## Distribution

- Sprint 23 development ZIP: includes cumulative core and UI source but strips
  automated GUI runners/suites, build outputs, .pyc and transient evidence.
  Not a production release.
- Separate Sprint 18 UI source ZIP: last demonstrated Windows GUI code baseline,
  without GUI automation runners. It intentionally excludes uncompiled newer
  backend features. The original 160/160 GUI evidence is external and comes
  from prior executable verification; this ZIP is not independently recompiled.
