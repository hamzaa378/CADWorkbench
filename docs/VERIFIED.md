# Current verified checkpoint — D90 HF1

130/130 native CTests; 61/61 scoped UI cases; 21/21 fixture hashes. See [current release](MEGA_D90_VERIFIED_RELEASE.md) and [results](MEGA_D90_VERIFIED_RELEASE.json). D90 original portable C++ 133/133; full Python incomplete. Native code unchanged; no fresh publication build. All following entries are historical.

---

# Mega D Pass 1 candidate

13 focused D84 Python/OCP tests passed and independent Boolean comparison matched C83 Windows stock outputs. Native application unchanged, no fresh native or GUI gate run. See [D84 scope](MEGA_D_PASS1.md). C83 native/GUI verification below remains historical.

---

# Current verified checkpoint

C83 native / HF1 UI verified: 130/130 native CTests, 53/53 scoped live UI cases and 19 fixture files. See [release record](MEGA_C83_VERIFIED_RELEASE.md). Historical C83 manifest and executable remain pinned. This publication is not a new native run.

---

# Current verified checkpoint

Mega A+B Final HF2 — HF3 UI Verified (29 November 2026): 130/130 native CTests and 44/44 combined live UI cases. See [the current release record](MEGA_AB_VERIFIED_RELEASE.md) and [sanitized results](MEGA_AB_VERIFIED_RELEASE.json). Publication metadata is updated; native source and build scripts are unchanged. Preserve the original tested HF2 source ZIP and executable. The historical HF3 overlay only accepts the original pins.

---

Historical material follows.

## Sprint 65 HF1 candidate

See [HF1 scope](SPRINT65_HF1_BOUNDARY_LOOP.md). 25,163 portable assertions per compiler; independent recorded-fixture replay passed; new native/UI runs pending. Prior S65 130 native and 30 UI passes apply only to original executable.

# Sprint 65 acceptance candidate

See [the executable gate](SPRINT65_NATIVE_DELTA_GATE.md). Production C++ unchanged from S64; 31 executable UI candidates, 0 run on Windows. Six focused suites passed per compiler (380,857 assertions), full Python 1,268 passed and three skipped. 130 native registrations retained, native compilation and acceptance pending. No promotion or formal approval.

# Sprint 64 source candidate

See [Sprint 64 engineering integration](SPRINT64_INTEGRATION.md). Project motion definitions, boundary patch and rigid snapshot placements. Three portable suites passed per compiler (254,337 assertions), new suite 18,003 assertions with Qt-style macro definitions; six independent OCP reference cases. Python 1,261 passes and three skips. Native and GUI acceptance remain pending; no formal promotion or legacy removal. Preserve Sprint 51 HF2; build Sprint 65.

# Sprint 63 source candidate

See [Sprint 63 mechanical geometry](SPRINT63_MECHANICAL_GEOMETRY.md). New portable suite: 122,815 assertions per compiler with Qt-style macros; three focused suites through the registered runner: 187,328 assertions per compiler (GCC and Clang). Python: 1,257 passes, 3 skips. Independent OCP: six solids, four trimmed-boundary checks. Native integration and new delta UI acceptance pending; preserve S51 HF2; build S65. The older S60 portable test include path was corrected to `core/PlanarEngineering60.h` for the shared runner, no assertions changed.

# Sprint 62 source candidate

See [Sprint 62 revision-bound components](SPRINT62_EXTERNAL_COMPONENTS.md). New portable policy: 12,995 assertions per compiler (GCC and Clang); two focused suites, 75,002 assertions per compiler. Full Python: 1,253 passed, 3 skipped, after correcting the S46 source-test boundary to the original conveyor function. Five independent OCP references passed. Static audit: 721 source files, no problems. Native integration, new UI scenarios and formal acceptance remain pending; next planned build S65. Preserve S51 HF2.

# Sprint 61 source candidate

See [Sprint 61 profile history](SPRINT61_PROFILE_HISTORY.md). Three focused portable suites passed with GCC and Clang (62,007 new profile dependency assertions per compiler). Full Python suite: 1,248 passes, 3 skips. Static source audit: 717 files, no problems. Two independent planar-face overlap reference cases passed. New native and UI checks pending; next planned build Sprint 65. Preserve S51 HF2. No formal acceptance promotion.

# Sprint 60 consolidated source candidate

See [S56–60 engineering notes](SPRINT60_CONSOLIDATED_ENGINEERING.md). New portable suite passed under GCC and Clang; Python suite 1,244 passes and 3 skips; six independent kernel references. All new native and GUI tests pending. Preserve S51 HF2. No formal acceptance promotion.

# Sprint 55 source candidate

See [Sprint 55 closure notes](SPRINT55_PARTIAL_FEATURE_CLOSURE.md). S55 adds guarded in-place direct profile results, hollow lofts with one inner loop per section, closed tangent-continuous sweeps and configured shared-model extraction. Nine independent OCP references passed; native and delta UI tests have not run. The S51 HF2 native executable remains the protected verified baseline (130 CTests, 14 delta UI passes). No legacy removal or formal acceptance promotion.

# Sprint 52 source candidate

See [Sprint 52 reusable workflows](SPRINT52_REUSE.md). The protected S51 HF2 build passed 130 native CTests and 14 delta UI scenarios, with raw native JUnit and UI evidence audited in the preceding checkpoint. The following older entries are historical snapshots, not current status. Sprint 52 passed four focused portable suites per compiler and 1,224 Python tests (3 skipped). Its native UI and compilation remain pending.

# Sprint 51 verification candidate

See [Sprint 51 runbook](SPRINT51_NATIVE_DELTA_GATE.md). 14 executable delta UI candidates, not yet run. Original 130 native CTests are registered, not freshly passed. Historical results below belong to HF1 or earlier source passes. Witnessed annotation repair lacks a dedicated UI test; the existing native S49 regression subcase covers this path. No formal acceptance promotion.

# Sprint 50 candidate status

See [Sprint 50 engineering integration](SPRINT50_ENGINEERING_INTEGRATION.md). Source only: four focused portable suites passed under GCC and Clang; 1,215 Python tests passed (3 skipped). 105 portable suites registered, 130 native CTests retained, no new native build or GUI execution. Nine delta UI candidate workflows and an outstanding delta coverage checklist are included for Sprint 51. All formal cases remain unapproved.

# Sprint 49 candidate status

See [Sprint 49 reusable engineering foundations](SPRINT49_ENGINEERING_FOUNDATIONS.md). Source-only: four focused portable suites passed under GCC and Clang, 1,206 Python tests passed (3 skipped), 104 portable suites registered, no new native build or GUI execution. All 60 formal cases remain unapproved.

# Sprint 48 candidate status

See [Sprint 48 parallel gap closure](SPRINT48_PARALLEL_GAP_CLOSURE.md). New source changes are **not native- or GUI-verified**. 103 portable suites registered, six freshly run; original 60 formal criteria remain unapproved. Historical status follows.

# Sprint 47 verification status

The new candidate is **not native- or GUI-verified**. See [Sprint 47 development notes](SPRINT47_ASSEMBLY_COMPOSITION.md), [Sprint 46 development notes](SPRINT46_INDEXED_CONVEYOR.md) and [Sprint 45 development notes](SPRINT45_CONVEYOR_INDUSTRIAL.md) for actual portable and independent kernel results. The text below records historical HF1/S44 verification only. The new source has a different manifest. Do not reuse the old executable gate for this candidate.

# Verified functionality and limitations

Checkpoint: Sprint 41 HF1 application, verified through Sprint 44. The original Windows environment used Visual Studio 18 2026 x64 and an existing Qt/OCCT dependency prefix. HF1 fixes frame receipt reopening by canonicalizing generated part numbers before signing. Sprint 42–44 were verification changes, not new C++ features.

## Evidence

- Original Windows native gate: configure/build/CTest PASS, 130/130 tests. Source manifest `f5a858233b6ad79388165f7d39de4a2670f51aa7ee8523836526464806e13b8d`; historical executable `4dfb052aae84acee7f8ef339705bf76738e3e0519cbc1e86cedda48ee04a1794`. The native gate was reproduced in the uploaded S44 evidence, not rerun during repository packaging.
- S42: 11/11 industrial UI cases. S43: operator aggregate reports 160/160 unique scenarios, no missing or rejected runs; not every raw shard was uploaded for independent review. S44: uploaded all-run archive inspected; all 36 distinct probes PASS, same executable and manifest; 19 repeated supporting workflows, 2 direct formal candidates and 15 industrial workflows. Do not add repeated workflows to claim a count of unique tests.
- Flat-layout packaging: the original 928-file HF1 manifest is retained under `docs/hf1_original_metadata/`. Only README and two Git metadata files are changed; their exact originals are also archived. Original application, native build and test sources remain byte-identical. New manifests describe the flat layout and must not be confused with the original native gate digest. The 99 portable suite pass record is historical; Windows wrappers and remote CI are not freshly executed.

## Industrial tests (15/15)

| ID | Workflow |
|---|---|
| I01 | Six-axis saved robot motion tracks |
| I02 | Twin-rail linear stage motion |
| I03 | Cartesian machine motion |
| I04 | Structural bridge gantry motion |
| I05 | Shaft rotation |
| I06 | Full TCP pose inverse kinematics |
| I07 | Invalid robot target rejection |
| I08 | Robot mass and nominal static-load worksheet |
| I09 | Bridge dimensional revision |
| I10 | Structural frame manufacturing cut lengths |
| I11 | Gear and lead-screw calculations |
| I12 | Stock cutting optimization |
| I13 | Robot dimensional revision |
| I14 | Analytical beam sizing |
| I15 | Multi-axis robotic motion |

Selected observed outputs from the prior S44 evidence audit: robot full-pose target residual 0.000004 mm and 0 degrees, zero positive-volume overlaps at nine discrete samples for the tested IK path, 2,000 mm³ measured overlap and 5/10 mm clearance in analytical cube tests, 25 robot body identities preserved in dimensional revision, 3,900 mm frame cut length, gear ratio 3:1 and 28.5 Nm nominal output torque, beam centre deflection 0.2305 mm for the tested 2,000 N load.

## Not yet approved

60 original formal cases (20 each parametric, assembly, drawing/sheet metal) remain NOT_RUN for formal approval. Two direct candidates passed, 31 cases have partial evidence and 27 lack dedicated automation. All 18 critical criteria must pass and each stream needs at least 19/20 for the 95% gate. The original criteria and verifier are in `docs/V170_ACCEPTANCE_RESULTS.csv` and `tools/verify_95_acceptance.py`. Formal acceptance must not be automatically promoted from partial probe results.

Outstanding: advanced sketch constraint verification, topology split/merge and persistent-reference tests, closed-loop mechanisms, associative drawing dimensions and automatic regeneration, broader usability/performance and recovery. Kinematics and discrete interference samples are not continuous collision certification; worksheets and beam formulas are not FEA, dynamic physics or manufacturing approval. No Linux/macOS native app build is supported by the current Win32 CMake configuration.


## Sprint 53 candidate (not native verified)
Reusable model packages, local library, editable extraction and snapshot insertion; planar face extrusion and ordered section-face solid loft. Six focused Python tests and four independent OCP reference solids passed. Full pytest discovery: 442 passed, 3 skipped, 206 subtests passed. The new native subcase and delta UI scenarios are unrun. No legacy command retired. See SPRINT53_MODEL_REUSE.md.

## Sprint 54 candidate (not native verified)
Unified detached profile result workflow, selected-face revolve and open tangent-continuous edge-chain sweep, validated local package import and revision-label comparison. Eleven independent OCP reference solids passed. Focused Python tests: 11 passed (17 subtests); pytest tests/ discovery: 447 passed, 3 skipped, 212 subtests passed. Native CTests and UI remain unrun. All legacy commands retained. No scene format migration. See SPRINT54_UNIVERSAL_PROFILE_OPERATIONS.md.
