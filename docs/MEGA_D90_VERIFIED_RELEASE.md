# CADWorkbench D90 HF1 — verified engineering prerelease

30 November 2026. Consolidated Mega A+B+C+D source publication. Windows native configuration and compilation passed; 130/130 native CTests (111.52 seconds), 21/21 native fixture hashes, 61/61 scoped UI cases (59 original and two HF1 retries). The original D90 source also passed 133/133 portable C++ executables. Full Python regression timed out without a final result. The formal 60-case acceptance programme remains outstanding; no claim of full Fusion parity or industrial certification.

## Highlights

- Parametric feature history, multi-loop profiles, persistent geometry witnesses and coordinated regeneration.
- Component patterns, mechanical assemblies, industrial mechanism and robot workflows, reviewed planar placement and sampled interference checks.
- Surface sewing and trimming, linked folded/flat sheet-metal geometry, variable-radius fillets.
- Ordered native CAM jobs, circular and tool-rounded rectangular pocket planning, roughing/finishing and successive stock removal.
- Drawing-linked dimensional inspection, uncertainty guard bands, nominal datum frames and independent manufacturing bundle geometry audit.

## Verification provenance

Original D90 source archive: `21841c084b4845d180ec6157543170a703514fdbe7f8314a4c18fe13e88c2067`.

Original native-tested manifest: `1228d8ba2e2cc50974c52a82cc8d5e751d78cd9e410986a36984134cebfd5b22`.

Reported executable SHA-256: `0afebb9c17f78f2fdabf76689214d305d60ed82b3505c7a2100134d29eca661c`.

The exact original manifest is retained in `d90_native_verified_baseline/SHA256SUMS.txt`. The original two blocked UI scenarios (rectangular pocket and nominal datum) passed on the same executable with the external HF1 interaction overlay. [Machine-readable summary](MEGA_D90_VERIFIED_RELEASE.json) includes the per-case results and archive fingerprints. The original and retry archives were independently merged and native JUnit and fixture hashes checked. No compiled executable is shipped.

The publication manifest is new: documentation, verifier provenance pin and the exact HF1 scripts were added. All native C++ and existing build/gate scripts are byte-identical to D90. The overlay in `tools/mega_d90_hf1_verified_retry` is historical and deliberately accepts only the original D90 source manifest, not this publication manifest. To reproduce the historical merge use the original D90 ZIP and evidence. For a fresh native build use the D90 Windows gate; the historical two-case UI recovery is not automatically integrated into the fresh gate. Keep evidence and use a new build directory.

## Build and next steps

Run `python -B VERIFY_SOURCE.py` and, after staging, `python -B VERIFY_SOURCE.py --git-index`. See [D90 gate](MEGA_D90_CLOSURE.md) (historical pre-build plan), [generalization roadmap](D90_FUSION_GAP_ROADMAP.md) and [migration register](D90_COMMAND_MIGRATION.csv). The next development work prioritizes general parametric dependencies, sketch constraints, assemblies, advanced geometry and integrated manufacturing rather than object-specific generators.

Private development prerelease recommended: legacy source/docs retain historical local paths, and no project-level license was supplied. Review licensing and privacy before public publication.
