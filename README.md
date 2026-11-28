# CADWorkbench v1.70.0

**Sprint 62 external component revision source candidate — based on the verified Sprint 51 HF2 checkpoint (27 November 2026).** Windows-native C++20 CAD workbench using Qt 6 and OpenCascade. This is source, not a binary distribution or a certified production release.

CADWorkbench supports parametric solid modelling, persistent feature history, assemblies and joints, engineering drawings, folded/flat sheet metal, industrial machine layouts, kinematic studies, engineering worksheets and manufacturing exports. The industrial workflow tests exercise a six-axis robot, linear stage, Cartesian machine, bridge gantry and shaft assembly.

## Build and run

Do not build Sprint 62 yet; the next consolidated native gate is Sprint 65. See [Sprint 62 revision-bound components](docs/SPRINT62_EXTERNAL_COMPONENTS.md) and [Sprint 61 profile history](docs/SPRINT61_PROFILE_HISTORY.md). Preserve Sprint 51 HF2 and its native build directory. The Sprint 51 runner is retained for historical provenance, not for testing this candidate. See [Sprint 60 consolidated engineering notes](docs/SPRINT60_CONSOLIDATED_ENGINEERING.md), [Sprint 55 closure notes](docs/SPRINT55_PARTIAL_FEATURE_CLOSURE.md) and [Sprint 54 development notes](docs/SPRINT54_UNIVERSAL_PROFILE_OPERATIONS.md) and the [universal feature migration register](docs/UNIVERSAL_FEATURE_MIGRATION.csv).

- [Windows build guide](docs/BUILD_WINDOWS.md) — prerequisites, known dependency reuse, clean configure/build/CTest and launch.
- [Verified functionality and limits](docs/VERIFIED.md) — the current authoritative verification status.
- [GitHub publishing and clone verification](docs/PUBLISH.md) — upload safely and verify every source hash.
- [Machine-readable verification summary](docs/verification_summary.json) — sanitized results, not original raw evidence.

From the repository root in PowerShell, after installing prerequisites and bootstrapping vcpkg:

```powershell
$env:VCPKG_ROOT = 'C:\vcpkg'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\BUILD_WINDOWS.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\LAUNCH_WINDOWS.ps1
```

The application source is directly in the repository root. Sprint 45 added conveyor support-frame geometry and the Industrial workspace. Sprint 46 adds a nominal indexed belt conveyor with solid roller/support/belt/workpiece geometry and synchronized joint tracks. Sprint 47 adds reviewed independent assembly snapshot insertion, cross-assembly track sequencing and ratio-based coordination, and whole-scene sampled pose review. Sprint 48 adds guarded component synchronization, atomic reviewed drawing-source refresh, external motion-edit recipes, nominal drilling paths and assembly-aware browser search. Sprint 49 adds explicit absolute-anchor motion recipes, independent parametric configuration previews, combined witnessed drawing repair/refresh, and a shared neutral path auditor with multi-pass facing. Sprint 50 extends these foundations with reviewed linked static poses, reviewed configuration handoff, rectangular pocket paths, independent sheet diagnostics and a delta-only GUI candidate. See [Sprint 50 integration and Sprint 51 plan](docs/SPRINT50_ENGINEERING_INTEGRATION.md), [Sprint 49 reusable engineering foundations](docs/SPRINT49_ENGINEERING_FOUNDATIONS.md), [Sprint 48 development notes](docs/SPRINT48_PARALLEL_GAP_CLOSURE.md), [Sprint 47 development notes](docs/SPRINT47_ASSEMBLY_COMPOSITION.md), [Sprint 46 development notes](docs/SPRINT46_INDEXED_CONVEYOR.md), [Sprint 45 development notes](docs/SPRINT45_CONVEYOR_INDUSTRIAL.md) and [Fusion capability gaps](docs/FUSION_GAP_ASSESSMENT_S46.md). The historical S44 source manifest is archived under `docs/s44_baseline/`; the current manifest identifies a different, uncompiled candidate. Root GitHub Actions runs portable checks only.

## Verified on the original Windows HF1 build

| Check | Result |
|---|---:|
| Native CTests | 130/130 PASS |
| Focused industrial UI (Sprint 42) | 11/11 PASS |
| Comprehensive UI (Sprint 43) | 160/160 PASS (operator-side aggregation) |
| Extended engineering automation (Sprint 44) | 36/36 PASS, including 15 industrial and 19 repeated historical workflows |
| Formal engineering acceptance | 0/60 approved |

The table refers only to the protected S41 HF1 baseline. Sprint 51 HF2 subsequently passed 130/130 native CTests and 14/14 new-feature UI scenarios. Sprints 52–62 have not been natively built or UI-tested. A fresh clone must be built and tested locally; its executable hash may differ from the historical verified binary. Automated test results are not feature-parity percentages or industrial safety certification.

## Distribution and privacy

Keep the repository private until project ownership/licensing, dependency distribution obligations and historical documents have been reviewed. No project-level open-source license is supplied. Historical private UI automation, raw desktop evidence, user profiles, build products and dependency binaries are not bundled here. Preserve those locally with the original verified executable and source archive. Do not publish screenshots or raw logs without reviewing them.
