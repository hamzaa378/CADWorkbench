# CADWorkbench Sprint 32: last source-only round before Windows native build

**STATUS: SOURCE CANDIDATE. NOT A WINDOWS COMPILED RELEASE.** Sprint16 built app
and Sprint18 last-verified interactive UI remain protected separately. Sprint32
intentionally changes *only* `src/ui/MainWindow.h` and `.cpp` within the 13
tracked Qt UI files; the other 11 files retain their last-verified hashes.

## Changes

- **Qt recovery UX:** opt-in 5-minute autosave controller for unsaved edits;
  manual recovery checkpoints; journal browser with independent SHA-256
  validation; safe restore to a new directory using QSaveFile. On invalid or
  full journals the timer disables rather than silently overwriting history.
- **RecoveryCatalog32:** portable evidence/restore selection policy. A copied
  scene can only be offered for restoration after metadata, location, file
  type, size and SHA-256 checks. Journal chain must remain intact.
- **Cleanup utility:** `CLEAN_OLD_CADWORKBENCH_DOWNLOADS_S32_SAFE_20261122.ps1`
  is supplied separately; previews by default, pins exact plan SHA, requires
  explicit consent, backs up OUTSIDE Downloads and verifies each byte before
  deletion. Preserves older compiled/verified UI baselines and latest source.
- **Sprint33 native build gate:** prepared PowerShell script provided separately,
  NOT executed. Requires Windows MSVC 2022, Qt6, OpenCascade 8.0.1, CMake.

## Native limitations and important known issues

- All Sprint19-32 new Qt/OpenCascade adapters need full MSVC compilation,
  the existing 130 native CTests, actual UI acceptance, and 60 manual engineering
  cases. Source tests do not establish runtime success.
- The Sprint31 autosave journal is bounded to **256 entries** and one original
  source path per journal. Switching to a different saved project in one global
  autosave journal will fail closed and disable the timer. A per-document
  journal relocation/migration is recommended for the next sprint before
  general production use.
- Detached copy serialization shares immutable OCCT handles and needs native
  save/reopen validation. The recovery browser verifies byte integrity but
  does not guarantee the document is valid or opens in a native application.
- No GUI automation scripts or compiled binaries are present in this package.
- Old historic Sprint24-27 source-only verifiers intentionally pin **all 13**
  UI files to Sprint18; Sprint32's own verifier replaces those legacy checks
  because two UI files are intentionally changed. Eleven UI sources remain
  byte-for-byte identical to the last UI-updated source.

## Next acceptance sequence

1. Install Sprint32 to a **new** directory and retain old projects unchanged.
2. Run source manifest + portable Python, GCC and Clang regressions.
3. Run `RUN_S33_WINDOWS_NATIVE_BUILD_GATE_PREPARED_20261122.ps1` after native
   prerequisites have been verified, using an isolated new build directory.
4. Resolve MSVC or Qt/OCCT errors; run native CTests and examine results.
5. Test actual feature repair, save/open, restored checkpoint, autosave and
   drawing/assembly updates, then UI and formal manual engineering acceptance.
6. Only after independently verified backups and builds, consider executing
   the **opt-in** cleanup tool for old Downloads copies.
