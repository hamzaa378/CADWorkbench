# CADWorkbench vs Autodesk Fusion — prioritized engineering gap review

Assessment date: 2026-11-21. Based on the inspected Sprint 22/23 source and
public Autodesk Fusion product documentation (October/November 2026).

## Scope note

Fusion is a multi-domain commercial CAD/CAM/CAE/electronics/PDM system. Exact
feature parity is not the same as usable reliability or acceptance. CADWorkbench
already has serious native C++/OpenCascade parametric, assembly, drawing,
sheet-metal and change-management code, but newer adapters remain uncompiled.
No numeric product-completion percentage can responsibly be derived from source
file counts, portable tests, or the 160 GUI scenarios alone.

## Relative gaps and rough engineering effort

These are estimates for experienced C++/OCCT/Qt engineers including feature
integration and regression QA, not commitments. PM = person-month of effective
full-time engineering. Calendar durations assume a focused 4-person team with
reusable existing code, parallel tasks, and QA. Dependencies can add delays.

| Gap | Current status / highest-impact closure | Effort (PM) |
|---|---|---:|
| Robust parametric editing / topology across edits | Narrow supported persistent witnesses, mixed DAG and batch rebuild; need wider topology classes, durable reattachment and native integration | 12-24 |
| Complex assemblies / joint motion / configurations | Joint solves, hierarchy and conservative bounds exist; need full joint mate authoring, exact swept collision narrow-phase and efficient large assemblies | 12-24 |
| Native drawings / MBD / GD&T production quality | SVG/DXF and revision checks exist; need associative dimension robustness, detailed standards-compliant drawings and issue workflow | 9-18 |
| Production-ready sheet metal / fabrication | Folded/flat and bend checks exist; need more flange/rip/relief, material libraries, robust linked flat revisions and true manufacturability | 9-18 |
| CAM, toolpaths, posts and machine simulation | Manufacturing checks and handoff are NOT CAM; need 2.5D to multi-axis toolpaths, verification, tooling and postprocessors | 18-48 |
| CAE simulation / meshing / validation | Measurements and approximations are not solver-grade FEA, buckling, thermal/fluid or nonlinear studies | 24-60 |
| Surface/form/mesh/reverse engineering | Partial loft/surface/editing and mesh repair; missing mature freeform, robust advanced blending and imported-body workflows | 12-30 |
| PCB/electronics co-design | Largely absent | 24-60 |
| Cloud PDM, co-editing and governance | Local saves/revisions/handoffs only; missing secure synchronization, conflict resolution and role/audit platform | 18-36 |
| User workflows, QA, portability and scale | Native UI feature breadth but many formal acceptance gaps; need feature integration, performance on real assemblies, packaging and end-user studies | 12-30 |

Rows are NOT additive; many streams overlap. Estimates are deliberately broad.
A focused 4-person team might establish a reliable mechanical design MVP for
selected workflows in **9-18 months**, and a mature broad mechanical CAD stack
in **2-4 years** depending on requirements. Complete Fusion-class parity across
CAD/CAM/CAE/electronics/PDM is a **multi-year, multi-team** undertaking (5+
years with substantial specialist staffing), not the next few source sprints.
A solo developer would need substantially longer. Reassess after native build,
acceptance tests and a bounded requirements matrix.

## Highest-return roadmap, in order

1. Close live OCCT `SceneDocument` integration, geometry validity and topology
   persistence with native tests before adding another dozen small utilities.
2. Ship one full part→assembly→drawing→unissued handoff workflow with actual
   post-edit change impacts, rollback and visible stale drawing warnings.
3. Make articulated collision checks conservative by default; then add exact
   narrow-phase checks for suspected intervals, backed by fixtures and native QA.
4. Improve sketch/feature usability, repair tools, configuration management and
   performance on larger mechanical assemblies.
5. Start bounded CAM (2.5-axis drilling/pocketing) only after CAD data integrity
   and manufacturing handoff are reliable; defer 5-axis, FEA and ECAD parity.

## Autodesk public references

- https://www.autodesk.com/in/products/fusion-360/overview
- https://www.autodesk.com/products/fusion-360/features
- https://www.autodesk.com/products/fusion-360/blog/september-2026-major-product-update-whats-new/
- https://www.autodesk.com/products/fusion-360/blog/october-2026-major-product-update-whats-new/
- https://help.autodesk.com/cloudhelp/ENU/Fusion-ReleaseNotes/files/FIC-REL-NOTES-INC.htm
