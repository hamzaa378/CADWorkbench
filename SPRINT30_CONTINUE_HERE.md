# CADWorkbench Sprint 30 — Native Engineering Reviews, Incremental Regeneration and Recovery

## Scope / verification boundary

This **source-only development checkpoint** builds on Sprint 29, whose previously updated Qt UI source has **not changed**. No Windows executable was built, no native CTest executed, and the new Qt/OpenCascade adapter files **have not yet been compiled**. The scripts contain no UI automation.

### Implemented source changes

1. `SavedEngineeringWorkflows30.{h,cpp}`: read-only native bridges for the **persisted** articulated joint network, the existing exact OCCT sampled-trajectory API, paired saved-drawing change/regeneration checks, and persisted multi-flange/refold plus linked-flat evidence. Stale geometry, unexpected revision changes, unverified annotations, or malformed flat development block review. The joint reviewer only covers **2–12 bodies** where the existing sampled exact-pair verification is available. No continuous collision certification is claimed.
2. `ManualTopologyReselect30.{h,cpp}`: explicitly authored candidate re-selection with actual post-edit B-rep membership, correct face/edge kind, three distinct transported points and OCCT distance-to-candidate measurements. **Read-only.** It does not rebind a live feature or regenerate descendants automatically; a reviewed commit and kernel-history integration remain to be connected.
3. `DrawingReassociation30.h`: portable, reject-by-default per-sheet manual annotation reattachment policy with independent acknowledgement and unique descendant checking. Never approves an engineering drawing implicitly.
4. `SheetMetalWorkflow30.h`: multi-flange neutral length, bend allowance, K-factor and relief checks, shop-limits and revision readiness. This is **planning math**, not material-specific springback or factory tooling certification. Native bridge calls existing actual refold and flat-pattern regeneration functions.
5. `IncrementalRegeneration30.h`: deterministic dependency closure and topological rebuild order, cancellation, bounded cache eviction with pinning and max single-step staging estimates. No geometry commits or renderer memory profiling yet.
6. `RevisionJournal30.h` and `SceneRecoveryJournal30.{h,cpp}`: sequence- and predecessor-bound recovery metadata. Qt adapter verifies the checkpoint and original saved file SHA-256, then uses `QSaveFile` to atomically rewrite a dedicated external journal. Audit supports newest-only or all-file verification. This is **not automatic autosave** or recovery of unsaved edits. Journal history is not cryptographically signed; protect the external head independently for tamper resistance.
7. `LargeDocumentLoadPolicy30.h` and `LargeDocumentLoadPreflight30.{h,cpp}`: bounded, cancellable, chunked `.cadscene` SHA-256 preflight; confirms file length and modification time stability. Does **not** replace the existing `SceneDocument::load` parser or provide actual lazy B-rep loading.

### Regression and release gates

- Run portable C++ tests using `python tools/run_portable_regressions.py --compiler g++ --jobs 4`, and analogously with `--compiler clang++`. A split run is valid only when every *registered* suite is observed passing; preserve both logs.
- Run `python -m pytest -q tests` and native **source contract** tests. Python test results do not establish native adapter correctness.
- Run `python tools/verify_s30_source_only.py`, `python tools/preflight_major_build.py --root .`, and `python tools/verify_130_tests.py`.
- Regenerate **both** `SHA256SUMS.txt` and `SOURCE_MANIFEST_SHA256.txt` after any source change, and re-run checks.
- The separate verified Sprint 16 executable and Sprint 18 160-scenario UI evidence are historical baselines, not Sprint 30 verification.

### Native integration tasks still REQUIRED

1. Compile all Sprint 19–30 native adapters against Windows MSVC, Qt 6.5+ and OpenCascade 8.0.1; fix any errors without compromising the previous baseline.
2. Add Qt commands/forms for manual topology selection, joint trajectory review, drawing stale annotations, and recovery journal browsing.
3. Add B-rep-in-the-loop tests for split/merge witness reassociation, drawing annotation rebinds, 2–12 body exact sampled motion and sheet-metal refold/flat agreement.
4. Add true cancellation to the native feature recomputation engine with staged rollback, implement on-demand loading and profile peak RSS, and schedule autosave/checkpoints with explicit user configuration.
5. Run **all 130 existing native CTests** plus new native regression registrations when ready; run real GUI acceptance and the pending 60 manual acceptance scenarios. Do not count the registration inventory as executed tests.
6. Preserve separate GitHub branches/tags for the last actually Windows-verified UI source and the newer uncompiled backend development source.

### Safety guarantees

No automated topology remapping after ambiguous kernel history; no manufacturing or drawing approval; no changes to live CAD scene during previews; no overwriting source CADScene files during journal writes; no automatic background activity; no CMake builds inside source-only installers.
