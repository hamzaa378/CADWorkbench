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
