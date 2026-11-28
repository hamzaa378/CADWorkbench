# CADWorkbench v1.70.0

**Engineering development checkpoint — Sprint 41 HF1, verified through Sprint 44 (27 November 2026).** Windows-native C++20 CAD workbench using Qt 6 and OpenCascade. This is source, not a binary distribution or a certified production release.

CADWorkbench supports parametric solid modelling, persistent feature history, assemblies and joints, engineering drawings, folded/flat sheet metal, industrial machine layouts, kinematic studies, engineering worksheets and manufacturing exports. The industrial workflow tests exercise a six-axis robot, linear stage, Cartesian machine, bridge gantry and shaft assembly.

## Build and run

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

The application source is directly in the repository root (`src/`, `tests/`, `tools/`, `CMakeLists.txt`). This flat-layout repack keeps all original HF1 application/build/test code unchanged; only repository metadata (`README.md`, `.gitignore`, `.gitattributes`) and packaging manifests differ from HF1. The original manifests and metadata are preserved under `docs/hf1_original_metadata/`. The current manifests cover the entire flat package. Historical source documents retain their original dates and statements; the status in this README and `docs/VERIFIED.md` supersedes outdated preliminary labels. Root GitHub Actions runs portable checks only.

## Verified on the original Windows HF1 build

| Check | Result |
|---|---:|
| Native CTests | 130/130 PASS |
| Focused industrial UI (Sprint 42) | 11/11 PASS |
| Comprehensive UI (Sprint 43) | 160/160 PASS (operator-side aggregation) |
| Extended engineering automation (Sprint 44) | 36/36 PASS, including 15 industrial and 19 repeated historical workflows |
| Formal engineering acceptance | 0/60 approved |

No new native Windows build was performed while packaging this snapshot. A fresh clone must be built and tested locally; its executable hash may differ from the historical verified binary. Automated test results are not feature-parity percentages or industrial safety certification.

## Distribution and privacy

Keep the repository private until project ownership/licensing, dependency distribution obligations and historical documents have been reviewed. No project-level open-source license is supplied. Private UI automation, raw desktop evidence, user profiles, build products and dependency binaries are not bundled here. Preserve those locally with the original verified executable and source archive. Do not publish screenshots or raw logs without reviewing them.
