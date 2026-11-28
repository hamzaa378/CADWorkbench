# Sprint 50 engineering integration — 27 November 2026

Source-only cumulative candidate from Sprint 49. Keep Sprint 41 HF1 / S44 verified executable and repository intact. No new native Windows build or GUI acceptance has been performed. The scene schema remains v24.

## Reusable engineering changes

- `reviewLinkedPose50`: solve absolute-anchor relationships for a static pose on a detached document, enforce joint bounds, reject direct follower commands and unsupported live mate/dependency networks, audit solid overlaps, and commit one undoable transaction only after review. Saved tracks remain unchanged. No live persistent coupling, transition/path guarantee or dynamic simulation.
- Configuration sweep handoff: select a successful independent geometry preview, load its expressions into the parent worksheet, invalidate previous approval and require another complete geometry review before application. Not persistent named configuration management.
- `NeutralPocket50.h`: bounded blind rectangular pocket planning with radius-offset lanes, depth layers, finishing loop and retracts; default 63 moves, 1930.28 mm ideal travel, 560.057 s ideal movement. Requires centre-cutting tool; radiused corners. No fixture/holder checks, stock removal, controller code or machining approval. `combine` re-audits multiple neutral operations under a common clearance/depth envelope; no combined-job UI yet.
- Drawing diagnostics: inspect each selected sheet independently, then separately review the full atomic refresh/repair batch. This is not continuous automatic drawing regeneration.

## Verification

Four focused portable suites passed on both GCC and Clang. S50 suite: 293,983 assertions per compiler (1,000 pocket layouts and 1,000 linked-coordinate cases). Full Python: 1,218 tests, 1,215 passed, 3 skipped, including four offline owner-window tests. 105 portable suites registered (only four rerun). 130 native CTest registrations retained; new native linked-pose subcase remains uncompiled/unrun. Historical source-layout tests were adjusted for new function signature; no historical geometry assertions weakened. Offline tests are not Windows UI acceptance. No formal case promoted.

## Sprint 51 scope

Build in a new isolated Windows build tree using the known-good dependency prefix. Verify source hashes, configure, build and run all 130 native CTests. Do not run the historical 160, 11 or 36 UI suites again unless a specific regression requires a focused investigation. Run only automated delta scenarios for S45–51 functionality. See `tools/s51_delta_ui/README.md`. Nine executable candidate workflows are supplied; the additional delta coverage checklist is not an executed or completed suite. Finish its missing items in Sprint 51 before claiming all new features covered.
