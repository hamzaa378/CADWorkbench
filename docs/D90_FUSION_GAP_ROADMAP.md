# D90 closure and gap roadmap — 2026-11-30

D90 is a closure candidate, not full A–D completion or measured Fusion parity. C83 HF1 remains protected (130 native CTests, 53 scoped UI). Retain 70:30 D:A/B/C priorities for this integration; subsequent work is dependency-driven.

## Original roadmap tracking

Sources: V170_FIFTY_MAJOR_FEATURE_ROADMAP.md, V170_IMPLEMENTATION_STATUS.md, V170_ACCEPTANCE_RESULTS.csv, V170_FUSION_OFFLINE_80_PERCENT_GAP_20261107.md, SPRINT48_PARALLEL_GAP_CLOSURE.md, ../FUSION_GAP_ASSESSMENT_20261121.md, UNIVERSAL_FEATURE_MIGRATION.csv and Mega C/D notes. The original 50-target status: 44 partial, 5 outstanding, 1 bounded implemented (#14 mass tensor). D90: 47 partial, 2 open (#29 exploded sequences, #40 machine-specific posts), 1 bounded delivered. #37 drilling, #38 pocket/contour, #39 replay advance from outstanding to partial. 48/50 touched (96%), 1/50 bounded delivered (2%), heuristic half-credit index 49% vs 46% historical. Not a measured completion rate. Detailed row-level criteria in D90_50_FEATURE_TRACKING.csv. Original formal P/A/D ledger has 60 NOT_RUN entries: no formal 95% approval; target >=19/20 per stream and all critical cases. C83's 53 scoped tests are not that ledger.

D84 standalone replay delivered in scope; D85 native job replay and saved bundles in source, graphical associative timeline pending; D86 nominal datum and inspection in source, semantic GD&T incomplete; D87 planar placement and interference in source, persistent planar joint/nested editing incomplete; D88–D90 pocket and reference improvements in source, independent kernel tests passed; D90 integration and live runner prepared but not executed. On track for incremental development, behind original breadth and formal acceptance goals. No calendar baseline exists for schedule variance. November 21 gap assessment warns against equating test counts with parity.

## Same historical offline weighted rubric

Exclude cloud PDM, storage, hosted computation and collaboration; include local simulation, rendering, electronics. Some Fusion capabilities depend on extensions. Subjective source-coverage credits, not a benchmark or measured parity; D84–D90 native testing pending. No Fusion run conducted.

| Department | Weight | Nov 7 credit | D90 estimated credit | Dept % | Main gap |
|---|---:|---:|---:|---:|---|
| Parametric solids |25|11|17|68|General topology and feature DAG|
| Sketch |12|5|7|58.3|Constraint rank, DOF, curves and live editing|
| Assemblies |12|5|7.5|62.5|General joints, nested editing, large assemblies|
| Drawings/GD&T |10|4|6.5|65|Semantic tolerances, dimensions, section views|
| Surface/mesh/sheet metal |10|4|6|60|Freeform, G1/G2, arbitrary flanges/reliefs|
| CAM |12|1|6|50|Feature recognition, multi-tool, adaptive, posts, machine simulation|
| CAE |8|0.5|1.5|18.75|Validated mesh/solver, loads and results|
| PCB |5|0|0|0|No integrated schematic/layout|
| Rendering/animation |3|0.5|0.8|26.7|Materials, lighting, renderer, animation|
| Interoperability/workflow |3|1.5|2.1|70|Complex roundtrips, API, UX, installer, scale|
| Total |100|32.5|54.4|54.4|25.6 indicative points short of 80|

Core first five: 44/69=63.8% vs 29/69=42.0%. Broad offline +21.9 indicative points, not measured growth. Full product scope includes additional cloud features. Official references: https://www.autodesk.com/products/fusion-360/overview ; https://help.autodesk.com/cloudhelp/ENU/Fusion-Designs/files/ASM-DESIGN-MODELING-MODES.htm ; https://help.autodesk.com/view/fusion360/ENU/?contextId=MFG-REF-3D-ADAPTIVE-CMD ; https://help.autodesk.com/cloudhelp/ENU/Fusion-360-API/files/SheetMetalIntroduction_UM.htm ; https://help.autodesk.com/cloudhelp/ENU/Fusion-Drawing/files/DWG-SYMBOLS.htm .

## Implementation and acceptance plan

| Stage | Deliverables | Required evidence |
|---|---|---|
| D90 P0 | Fresh MSVC build, 130 CTests, 21 native fixtures, 61 live cases; focused retries | Exact source/exe pins, CTest XML/discovery/logs, all scoped cases PASS, previous exe unchanged |
| D91 A | Common operation ancestry resolver, ambiguity-safe split/merge; DAG invalidation; sketch rank/DOF/conflict and on-canvas profile/guide editing | Adversarial topology changes, rollback, upstream edit through independent body features, save/reopen, P01–P20 |
| D92 B | Persisted planar DOFs, general joint residual/Jacobian and limits; nested definition/occurrence propagation, drag/drive, explode/BOM | Robot, four-bar, XY stage and gear; loop closure, singularities, limits, collisions, nested edit, A01–A20 |
| D93 C | General trimmed-loop flanges, holes, reliefs; exact develop/refold; bounded multi-edge blends; G1/G2 surfaces and validity/healing | Enclosure with arbitrary profile, refold/DXF area, seam curvature, invalid edit rollback, STEP geometry |
| D94 D drawings | Typed datum and feature-control frames, bounded geometric tolerance evaluation; associative dimensions, section/detail, BOM and issue | Geometry edit and stale/ambiguous cases, drawing regeneration, symbols, dimensional/geometric inspection, D01–D20 |
| D95 C/D CAM | CAD-derived boundaries/islands, offsets and entry/exit, multi-tool library, persistent timeline, rest machining, stock/holder and kinematic simulation, sandboxed posts | Round, rectangular and island pockets; deviation and volume, fixture collision, tool change, validated controller/simulator dry run; no production approval |
| D96 integration | Neutral formats, importer diagnostics; validated linear static/thermal solver and mesh; material provenance | STEP/DXF/STL topology/size checks, mesh convergence, analytic benchmarks, CPU/RAM/time on assembly tiers |
| D97 broad coverage | Local rendering/animation, contextual property UI, API and packaging; evaluate ECAD interoperability; optional cloud/PDM separate | Fixed representative Fusion task benchmark, original 60-case acceptance, repeat comprehensive 160+ applicable UI, usability and performance evidence |

Command retirement only after equivalence in geometry, history, parameters, persistence, old projects, error paths and live UI. Preserve primitives/templates where useful or unique; remove only genuinely superseded UI commands. D90 replaces one button; other U01–U14 groups KEEP. Native success is scoped, not industrial certification. No reliable remaining calendar duration follows from these planning credits.
