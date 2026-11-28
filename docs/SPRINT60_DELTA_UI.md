# Delta-only native UI specification after HF2 (not executable automation)
Retain S52–55 specifications. Do not rerun the old 14 UI scenarios routinely; compile in a separate candidate directory and run all 130 native tests. Handle independent top-level and nested input windows using process, HWND, owner-chain and native file picker verification; never click an ambiguous window by caption only.

| ID | New scenario |
|---|---|
| D56-01 | Loft with two bore loops, explicit permutations, reject duplicate, confirm volume and save/reopen. |
| D56-02 | Preview and save profile recipe, load after reopen, reject changed source or target token, verify no overwrite. |
| D57-01 | Enter multiple sketch loops, reject overlapping/outside cutout, save/reopen and Undo/Redo. |
| D58-01 | Select planar face, enter hole centers in separate window, diameter/depth/web windows, cancel through-all choice, reject edge/web violation and stale preview; verify correct volume and one undo. |
| D58-02 | Enter irregular copy vectors, reject positive overlap, verify three copies and one undo; verify free occurrence identities where applicable. |
| D59-01 | Select convex face, inspect bend band using separate JSON input, reject crossing cutout or vertex ambiguity. |
| D60-01 | Select convex face, generate contour, export neutral CSV, reject invalid stock/depth and curved/concave boundary. |
| D60-02 | Select affected drawings, check stale sheets/annotations, review batch before commit. |

Catalogue CLI checks are offline tests, not UI scenarios. No historical or new scenario is counted passed until it actually runs.
