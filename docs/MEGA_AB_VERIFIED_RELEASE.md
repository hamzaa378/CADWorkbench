# Mega A+B verified engineering checkpoint — 29 November 2026

Native application: HF2. UI acceptance: HF3 external automation overlay, without a C++ rebuild.

| Gate | Verified result |
|---|---|
| MSVC / CMake configure and Release build | PASS |
| Native CTest | 130/130, no failures or skips |
| Native engineering fixture files | 14/14 hashes verified |
| Original live UI run | 41/44 passed, 3 blocked |
| HF3 focused retries | 3/3 passed |
| Combined scoped UI gate | 44/44 passed |

The uploaded native XML, discovery log, receipt and fixture indices were checked against the raw fixture files. The HF3 merger reproduced the supplied merged JSON semantically. All three original blocked scenarios passed on the same executable: configuration worksheet, viewport boundary patch and indexed boundary patch. Viewport selection took five attempts in the successful retry; this does not establish flawless hit testing.

The source, CMake and original build/test automation are byte-identical to the native-tested HF2 baseline. Only repository documentation, provenance records, the original HF3 overlay and the current source manifests are added or updated for publication. The publication manifest is distinct from the tested manifest; the original gate receipt is not valid for a fresh build or this new manifest. See [machine-readable evidence summary](MEGA_AB_VERIFIED_RELEASE.json) and [original HF2 manifest](mega_ab_hf2_verified_baseline/SHA256SUMS.txt). Raw screenshots, desktop traces, personal machine paths from the new evidence, and native binaries are intentionally not included. Keep the original evidence and executable privately.

## Scope

Persistent sketch and feature history, coordinated downstream reference replacement, editable multi-loop extrusions, associative component and fixed subassembly patterns, geometry-bound cylindrical and rigid plane joints, guarded joint reassociation, nominal gear/rack relationships, robot waypoint sequencing, adaptive sampled interference review and conditional continuous clearance bounds for supported tree motion. Drawings and manufacturing-related workflows are present within the documented scope.

Remaining limitations include independent planar motion, general live-network recovery, independently editable nested live documents, articulated subassembly patterns, actual gear tooth contact, Cartesian robot acceleration planning, unrestricted continuous collision proof and general drawing annotation reassociation. No claim of 90–95% feature parity, full historical 160-case rerun, production certification or formal approval.

## Reproduction

Use `RUN_AB_FINAL_WINDOWS_GATE.ps1` with a new build directory and your actual Qt/OCCT/vcpkg and Python paths. The original 44-case runner is unchanged and may need the same focused retries. `tools/mega_ab_hf3_verified_retry/` contains the exact historical HF3 overlay; its pins intentionally require the original HF2 source manifest and executable. Do not bypass them to test a new binary. A new release build requires its own receipt and acceptance results. For exact historical reproduction use the archived original HF2 ZIP, not this publication snapshot.

Private repository recommended until historical documents, project ownership and licensing are reviewed. No project-level open-source license supplied.
