# Current private GitHub publication checkpoint

Mega A+B Final HF2 — HF3 UI Verified (29 November 2026): 130/130 native CTests and 44/44 combined live UI cases. See [the current release record](MEGA_AB_VERIFIED_RELEASE.md) and [sanitized results](MEGA_AB_VERIFIED_RELEASE.json). Publication metadata is updated; native source and build scripts are unchanged. Preserve the original tested HF2 source ZIP and executable. The historical HF3 overlay only accepts the original pins.

For this snapshot, use a separate branch of the existing **private** repository. Extract the ZIP into a fresh folder, verify with `python -B VERIFY_SOURCE.py`, copy repository contents (including dotfiles but never overwrite `.git`), stage all tracked release files, verify `python -B VERIFY_SOURCE.py --git-index`, then commit and push. Review historical paths and licensing before changing visibility. Suggested commit: `Release verified Mega A+B engineering checkpoint (HF2/HF3)`. Do not force-push or delete the working build.

---

Historical material follows.

> Use a separate development branch or standalone source directory. Do not replace the verified Sprint 44 tag or claim the new application is verified.

# Update your existing CADWorkbench repository

This ZIP contains the repository contents directly, with no nested project folder and no `.git` directory. Keep the repository private pending review of historical paths and licensing.

1. Close CADWorkbench and ensure all existing changes are backed up. Fetch/pull in GitHub Desktop if needed, and review any uncommitted work. Make a separate full backup of the local repository, including hidden `.git`.
2. Extract the ZIP into a new temporary directory. Confirm `src`, `docs`, `tests`, `tools`, `scripts`, `.github`, and `CMakeLists.txt` are directly inside it.
3. Run `python -B .\VERIFY_SOURCE.py` from that extracted directory. Keep the existing repository's `.git` directory intact. Remove old contents other than `.git` only after your backup is confirmed; copy all new extracted contents (including hidden dotfiles) directly into the existing repository root.
4. Run `python -B .\VERIFY_SOURCE.py` from the repository root. In GitHub Desktop review all additions, modifications and deletions, then commit to the existing branch (or a new review branch) and push. Do not create a new Git history or force-push. Five historical logs have explicit ignore exceptions so no force-add is required for them.
5. After committing, run `python -B .\VERIFY_SOURCE.py --git-index` to check every staged/tracked source byte and file name; fix missing or unexpected files before pushing. The same check can be used after `git add --all` when using CLI Git. A clean clone should pass both checks.

Suggested commit message: `CADWorkbench Sprint 49 reusable engineering foundations source candidate`.

After pushing, clone into a separate folder to verify the remote contents and then use the Windows build guide. The flat source manifest is new; original native and UI evidence remains linked to the historical HF1 manifest and original executable. Do not pass off a newly compiled binary as the original verified binary.
