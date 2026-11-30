# CADWorkbench — Mega A+B+C+D D90 HF1

Native engineering CAD/CAM workbench built with C++20, Qt 6 and OpenCascade. Parametric modelling, mechanical assemblies, robotics, surfaces, sheet metal, engineering drawings, nominal CNC planning, stock simulation and dimensional inspection.

**Verified development prerelease — 30 November 2026:** 130/130 Windows native CTests, 61/61 scoped live UI cases (59 original + 2 HF1), 21/21 native fixture hashes; original D90 portable C++ regression 133/133. Full Python regression incomplete. See [release details](docs/MEGA_D90_VERIFIED_RELEASE.md), [verification summary](docs/MEGA_D90_VERIFIED_RELEASE.json) and [generalization roadmap](docs/D90_FUSION_GAP_ROADMAP.md).

Verify source with `python -B VERIFY_SOURCE.py`; after staging use `python -B VERIFY_SOURCE.py --git-index`. The native-tested code is unchanged; this publication has a new metadata manifest. HF1 scripts are historical and pinned to the original D90 manifest. No formal engineering approval or complete Fusion 360 parity is claimed.

## Historical checkpoints

The entries below are retained for provenance and describe their status at the time, not the current D90 verification status.

---

> **D90 consolidated closure candidate:** [scope and Windows gate](docs/MEGA_D90_CLOSURE.md), [Fusion gap roadmap](docs/D90_FUSION_GAP_ROADMAP.md), [50-target tracking](docs/D90_50_FEATURE_TRACKING.csv). C83 HF1 remains protected.

# CADWorkbench Mega D Pass 6 — D89 development candidate

Two-stage circular pocket roughing and wall finishing with retained fixture inventory, tighter planar swept-envelope screening, stricter spline witnesses, and independent native job B-rep validation. See [Mega D Pass 6](docs/MEGA_D_PASS6.md). 70:30 planning priority; native Windows and UI verification pending. C83 HF1 remains protected.

# CADWorkbench Mega D Pass 5 — D88 development candidate

Native circular pocket job preparation with bounded chord error, swept planar fixture-envelope reporting, directed arc reference validation, inspection worksheet fingerprint and independent native job bundle audit. See [Mega D Pass 5](docs/MEGA_D_PASS5.md). Retains 70% Mega D / 30% remaining A+B+C planning priority. Native Windows and UI verification pending; C83 HF1 is the protected executable.

# CADWorkbench Mega D Pass 4 — D87 development candidate

Reviewed three-coordinate planar component placement using actual coplanar CAD faces, bounded sampled interference review including hidden fixtures, persistent rigid occurrence poses, symmetric plane witness and slot-web checks. See [Mega D Pass 4](docs/MEGA_D_PASS4.md). 70% Mega D / 30% remaining A+B+C priority; not measured work hours. Native Windows build and UI verification pending. C83 HF1 remains the protected verified executable.

# CADWorkbench Mega D Pass 3 — D86 development candidate

Revision-pinned dimensional inspection against actual linked drawing measurements, conservative uncertainty guard bands, and nominal three-plane CAD datum capture. See [Mega D Pass 3](docs/MEGA_D_PASS3.md). Windows native build and live UI verification pending. C83 HF1 remains the protected verified application. Earlier sections are historical.

# CADWorkbench Mega D Pass 2 — D85 development candidate

Native ordered manufacturing job review with detached stock stage geometry, explicit pinned CAD stock, common safe-home travel and actual capsule web clearance. See [Mega D Pass 2](docs/MEGA_D_PASS2.md). Windows native build and live UI acceptance pending. C83 HF1 remains the protected verified application. Earlier release material below is historical.

# CADWorkbench Mega D Pass 1 — D84 development candidate

Persistent multi-operation manufacturing job replay: actual independent OCP cutter Booleans, ordered stock history, continuous fixture envelope checks, replayable job and integrity receipt. See [Mega D Pass 1](docs/MEGA_D_PASS1.md). C83 HF1 remains the protected native-verified baseline; this is a separate candidate with standalone Python tooling, not a new native GUI release. All earlier release material below is historical.

---

# CADWorkbench — Mega A+B+C verified checkpoint

Windows-native engineering CAD workbench using C++20, Qt 6 and OpenCascade. Parametric modelling, persistent geometry, assemblies, industrial robotics, engineering drawings, sheet metal and nominal manufacturing workflows.

**C83 / HF1 UI verified (29 November 2026):** 130/130 native CTests; 53/53 scoped live UI cases (50 original + 3 focused retries); 19/19 native fixture files. See [current verified release](docs/MEGA_C83_VERIFIED_RELEASE.md), [machine-readable results](docs/MEGA_C83_VERIFIED_RELEASE.json) and [build gate](docs/MEGA_C83_INTEGRATION.md). Historical evidence is tied to the original C83 manifest and executable. This publication preserves the native-tested C++ and build scripts. No new native build performed. Private development prerelease; not industrial certification or Fusion 360 parity.

Verify with `python -B VERIFY_SOURCE.py`; after staging, `python -B VERIFY_SOURCE.py --git-index`. Use fresh build directories and preserve the verified C83 executable. All older release notes below are historical.

---

# CADWorkbench — Mega C Pass 2 (C79) source candidate

**29 November 2026.** Exact circular-bend perforated folded/flat solid pair, selected CAD fixture envelopes in stock coordinates, read-only CAD scene inspection and B-rep extraction, and order-independent cylindrical witness ambiguity rejection. See [scope and tests](docs/MEGA_C_PASS2.md). The protected A+B HF2/HF3 native results remain historical; C79 native Windows build/UI verification pending.

---

# CADWorkbench — Mega C Pass 1 source candidate

**29 November 2026: Mega C Pass 1 (C78).** Advanced surface sewing and arbitrary-plane face splitting, developed sheet-metal review with proposed holes, conservative continuous nominal toolpath fixture envelopes, and exact-radius cylindrical reference preference. See [implementation and acceptance scope](docs/MEGA_C_PASS1.md). The prior A+B HF2/HF3 Windows executable is protected; its 130 native CTests and 44 UI passes do not transfer to this new source. New native and live UI acceptance pending. All older instructions below describe historical checkpoints.

---

# CADWorkbench v1.70.0 — Mega A+B verified checkpoint

Windows-native engineering CAD workbench built with C++20, Qt 6 and OpenCascade. Supports parametric solids, persistent geometry history, mechanical assemblies, engineering drawings, sheet-metal workflows and manufacturing-oriented engineering studies.

**29 November 2026: Mega A+B Final HF2 — HF3 UI Verified.** Native MSVC build passed; all 130 native CTests and all 44 scoped live UI scenarios passed (41 original + 3 focused retries on the same executable). This is a source publication snapshot, not a binary distribution or industrial certification.

## Highlights

- Editable multi-loop sketches and coordinated parametric regeneration with reviewed reference replacement.
- Geometry-bound assembly joints, guarded reassociation, linear and arbitrary-axis circular component and fixed subassembly patterns.
- Nominal gear and rack-and-pinion motion, six-axis robot waypoint sequencing, multi-component clearance review and conditional interval bounds.
- Boundary surface creation using viewport or exact edge indices, engineering drawings and persistent model workflows.
- Native build, CTest, portable regressions and Windows UI acceptance automation.

## Build and verification

See [current release and limitations](docs/MEGA_AB_VERIFIED_RELEASE.md), [verification results](docs/MEGA_AB_VERIFIED_RELEASE.json), [Windows build guide](docs/BUILD_WINDOWS.md) and [GitHub publishing guide](docs/PUBLISH.md). Use a new Windows build directory and the consolidated `RUN_AB_FINAL_WINDOWS_GATE.ps1` gate with your installed dependencies. Verify the source snapshot with `python -B VERIFY_SOURCE.py`; after staging use `python -B VERIFY_SOURCE.py --git-index`.

Native-tested HF2 code is unchanged. The publication manifest is new because documentation and the HF3 historical overlay are included. The overlay is pinned to the original verified source and executable, not a fresh build. Keep that original source and executable separately. Prior release instructions below are historical and do not supersede this checkpoint.

**Distribution:** private repository pending review of historical paths and licensing; no project-level open-source license supplied. No new raw desktop evidence or build products included. The acceptance pass rate is not a Fusion 360 feature parity estimate.

---

## Historical README (retained for provenance)

> **Mega B Pass 2 / Mega A closure:** arbitrary-axis reviewed component patterns, analytic prismatic guides and guarded zero-pose jointed family editing. See [current scope and future verification](docs/MEGA_B_PASS2.md). Native Windows verification pending; preserve Sprint 65 HF1 CompileFix1. Earlier instructions are historical.

> **Mega B Pass 1 / Mega A continued closure:** reviewed circular and variable-count patterns, nominal rack-and-pinion motion, and staged joint/drawing guards. See [current scope and gate](docs/MEGA_B_PASS1.md). Native Windows verification pending; all earlier build instructions are historical.

> **Mega Release A, Pass 4:** source candidate for coordinated topology edits, loop-count changes, cylindrical joint anchors, reviewed linear patterns, local component-family updates, nominal gear links and robot sampling. See [current implementation and native gate](docs/MEGA_A_PASS4.md). Native Windows and GUI acceptance pending; preserve Sprint 65 HF1 CompileFix1. All earlier instructions below are historical.

> **Mega Release A, Pass 3:** cumulative source candidate with persisted editable multi-loop sketches, linked regeneration, witnessed circular reference recovery and optional atomic drawing repair. See [current implementation and native gate](docs/MEGA_A_PASS3.md). Native Windows and UI verification remain pending. Preserve Sprint 65 HF1 CompileFix1. Earlier release instructions below are historical.

> **Mega Release A, Pass 2:** candidate source, portable and independent geometry verification only. See [current implementation and gate](docs/MEGA_A_PASS2.md). The Sprint 65 HF1 compiled baseline remains protected; earlier instructions below are historical.

> **Mega Release A, Pass 1 (S66–69 development checkpoint):** candidate source, **not native-verified**. Exact S65 HF1 CompileFix1 baseline recovered and preserved separately. See [implementation, verification and continuation](docs/MEGA_A_PASS1.md). Do not run the historical S65 UI runner as proof of the new functions; use the dedicated new candidate gate in the linked implementation notes after accumulating the next consolidated source changes. The sections below are historical release material.

> **Sprint 65 HF1 candidate:** order-independent boundary-loop recovery and integrated UI fixes. See [HF1 notes](docs/SPRINT65_HF1_BOUNDARY_LOOP.md). Preserve original S65; native and UI verification pending.

# CADWorkbench v1.70.0

**Sprint 65 native and delta acceptance candidate — based on the verified Sprint 51 HF2 checkpoint (27 November 2026).** Windows-native C++20 CAD workbench using Qt 6 and OpenCascade. This is source, not a binary distribution or a certified production release.

CADWorkbench supports parametric solid modelling, persistent feature history, assemblies and joints, engineering drawings, folded/flat sheet metal, industrial machine layouts, kinematic studies, engineering worksheets and manufacturing exports. The industrial workflow tests exercise a six-axis robot, linear stage, Cartesian machine, bridge gantry and shaft assembly.

## Build and run

Use the [Sprint 65 executable native and delta gate](docs/SPRINT65_NATIVE_DELTA_GATE.md) for this candidate. Native verification is pending. See [Sprint 64 engineering integration](docs/SPRINT64_INTEGRATION.md) and [Sprint 65 acceptance preparation](docs/SPRINT65_GATE_PLAN.md). See [Sprint 63 mechanical geometry](docs/SPRINT63_MECHANICAL_GEOMETRY.md), [Sprint 62 revision-bound components](docs/SPRINT62_EXTERNAL_COMPONENTS.md) and [Sprint 61 profile history](docs/SPRINT61_PROFILE_HISTORY.md). Preserve Sprint 51 HF2 and its native build directory. The Sprint 51 runner is retained for historical provenance, not for testing this candidate. See [Sprint 60 consolidated engineering notes](docs/SPRINT60_CONSOLIDATED_ENGINEERING.md), [Sprint 55 closure notes](docs/SPRINT55_PARTIAL_FEATURE_CLOSURE.md) and [Sprint 54 development notes](docs/SPRINT54_UNIVERSAL_PROFILE_OPERATIONS.md) and the [universal feature migration register](docs/UNIVERSAL_FEATURE_MIGRATION.csv).

- [Windows build guide](docs/BUILD_WINDOWS.md) — prerequisites, known dependency reuse, clean configure/build/CTest and launch.
- [Verified functionality and limits](docs/VERIFIED.md) — the current authoritative verification status.
- [GitHub publishing and clone verification](docs/PUBLISH.md) — upload safely and verify every source hash.
- [Machine-readable verification summary](docs/verification_summary.json) — sanitized results, not original raw evidence.

From the repository root in PowerShell, after installing prerequisites and bootstrapping vcpkg:

```powershell
$env:VCPKG_ROOT = 'C:\vcpkg'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\RUN_S65_WINDOWS_GATE.ps1 -AllowActiveDesktop -Jobs 4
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

### Mega B Pass 3 (source candidate)
See [engineering scope, verification and deferred native instructions](docs/MEGA_B_PASS3.md). This cumulative candidate extends rigid/planar anchors, reviewed reassociation, fixed subassembly patterns, transmission receipts and robot trajectories. Native acceptance remains pending; preserve the last compiled baseline.

### Mega B Pass 4 (critical engineering source candidate)
See [implementation and deferred native acceptance](docs/MEGA_B_PASS4.md). Adds reviewed cylindrical and rigid-plane reassociation, adaptive whole-scene ordinary and live articulated motion review, and fixed subassembly resizing / coordinated refresh. No new native acceptance claim.

### Mega C Pass 3 (C80) — source candidate

See [engineering changes and verification scope](docs/MEGA_C_PASS3.md). Adds persistent exact perforated sheet manufacturing alternatives, bounded ideal flat-end cutter stock preview, rotated fixture setup, shell plane splitting and stricter joint-axis matching. Native C78–C80 compilation and UI acceptance remain pending; protected A+B HF2/HF3 checkpoint is unchanged.

### Mega C Pass 4 (C81) source candidate

Adds persistent straight-edge variable-radius fillets, CAD-derived nominal drilling from strictly recognized full bores, actual B-rep stock/target difference regions, and connected plane-trimmed surface regions. See `docs/MEGA_C_PASS4.md` and `docs/MEGA_C_PASS4_RESULTS.json`. Windows native build and live UI acceptance pending; retain the protected A+B HF2/HF3 executable.

## Mega C Pass 5 (C82) — final source-development increment

Mixed associative circular holes and angled slots, exact slot DXF, actual aligned-stock continuation and stricter cylindrical reference matching. See [Pass 5 scope and next native integration plan](docs/MEGA_C_PASS5.md). Windows candidate build and live UI tests are deferred to the next pass. The protected A+B HF2/HF3 executable is unchanged.

### Mega C83 integration candidate

See [Mega C83 native integration](docs/MEGA_C83_INTEGRATION.md). Use `RUN_MEGA_C83_WINDOWS_GATE.ps1` for a fresh native build and 53 scoped UI cases. Do not replace the verified A+B baseline. New native and live results remain pending.
