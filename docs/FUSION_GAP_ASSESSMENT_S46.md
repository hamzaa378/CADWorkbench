# CADWorkbench versus Autodesk Fusion — Sprint 46 gap assessment

As of 27 November 2026. CADWorkbench scope: original Windows S41 HF1 (S42–44 verification) plus uncompiled Sprint 45–46 source. Autodesk scope: public Fusion product/Help documentation; advanced tools depend on plan/extension. This is a capability and workflow assessment, not side-by-side benchmarking, a parity percentage, a feature-count metric, or an industrial certification.

| Priority | Domain | CADWorkbench status and principal remaining gap | Fusion reference capability |
|---|---|---|---|
| P0 | General parametric design | Supported constraints, feature history, linked rebuilds, dimensions, Boolean/solid operations; arbitrary sketch editing, topology split/merge rebinding, complex cross-part regeneration, guide-controlled loft/sweep and repair need wider native evidence. | Integrated constrained sketches, parametric/direct modeling, feature editing, configurations. |
| P0 | General assembly authoring | Saved occurrences, mates/networks, joints, kinematic samples and some dimension-driven machines. Some machine revisions require isolated, intact recipes; new conveyor requires empty scene. Cross-component editing, reusable external subassemblies, persistent motion coupling, contact sets, robust closed loops and joint repair are not at equivalent demonstrated breadth. | In-context components, assembly relationships, constraints, joints, motion links and contact sets. |
| P0 | Usability / scalability | Qt workspaces/ribbon, browser, timeline and dialogs; native feature breadth but many modal/numeric workflows, limited direct manipulation and unmeasured large assembly responsiveness. Source maintenance risk: large SceneDocument and MainWindow translation units. | Integrated context-aware modeling, component browser, design workspaces and selection-driven workflows. |
| P0 | Associative technical drawings | Orthographic, section/detail, annotation, exports and revision/stale checks exist; full dimension reattachment, automatic updates, GD&T, tolerances and multi-sheet production quality are not yet formally demonstrated. | Associative 2D part/assembly documentation and automated drawing tools. |
| P1 | Sheet metal | Linked folded/flat and bend/export work tested in selected cases; arbitrary multi-flange, relief, corner, bend-table and round-trip manufacturing coverage still needs deeper acceptance. | Sheet metal rules, flanges, flat patterns, drawing/DXF/manufacture workflows. |
| P1 | Surface/form/mesh | Selected surface loft/offset/trim/thicken/stitch and faceted STL/OBJ import; no mature freeform/T-Spline equivalent or broad arbitrary mesh/complex surface editing coverage. | Solid, surface, T-Spline and mesh/direct modeling. |
| P1 | CAM | Stock plans, BOM, cut lists, fit/machining reports, STEP/DXF exports; no verified general toolpath generation, tooling/fixtures, machine collision simulation or CNC postprocessing comparable to Fusion Manufacture. | Machining/turning/additive toolpaths; advanced multi-axis capabilities depend on subscription/extensions. |
| P1 | CAE | Measurements, motion/clearance adapters, discrete nominal pose checks, mass and static analytical sizing. No solver-grade integrated FEA (mesh, materials, BCs, stress results), nonlinear, modal or thermal studies; no general dynamic/contact physics or validated continuous collision proof. | Simulation studies including advanced simulation and generative tools (availability varies). |
| P2 | Data and collaboration | Local CAD files, revisions and engineering handoff with Git for source; no comparable cloud project/versioning/team editing governance and reusable external library ecosystem. | Cloud data management and collaborative design. |
| P2 | Electronics and optimization | No verified integrated PCB schematic/routing/ECAD-MCAD platform or generative design system. | Integrated electronics/PCB and generative design tooling. |

Most critical gap is not the number of machine templates but the ability to build and modify *arbitrary* mechanisms from reusable components and confidently propagate edits into drawings and manufacturing. Keep separate evidence gates: historical HF1 130 native CTests, 160 comprehensive UI, 11 industrial UI and 36 engineering probes (some repeated); formal approval 0/60; S45/S46 native and UI unrun. The 95% internal acceptance gate requires 19/20 in each of three workstreams and all 18 critical cases; it is not commercial parity.

## Prioritized next work

1. User-authored component library and reusable subassemblies, mixed-scene insertion with dependency/receipt safeguards, persistent geared/screw/belt motion links and closed-loop authoring. Integrated robot-conveyor fixture/workpiece workflow with safe coordinate frames; test with independently designed mechanisms, not only generated examples.
2. Expand formal P/A/D acceptance automation: constraints, persistent face/edge IDs, dependency rebuild, mate rebinding and associative drawing regeneration. Native evidence and failure recovery before claiming completion.
3. Viewport direct manipulation, command previews, browser/component/timeline consistency, shortcuts and discoverability, then stress tests and packaging.
4. Bounded CAM, e.g. 2.5D toolpath verification/postprocessor, only after geometry and manufacturing links are dependable. Consider integrating a validated simulation solver rather than equating beam/torque formulas with FEA. Defer broad ECAD/cloud/generative parity until mechanical workflows are mature.

Public references:
- https://www.autodesk.com/products/fusion-360/features
- https://help.autodesk.com/cloudhelp/ENU/Fusion-GetStarted/files/GS-WORKSPACES.htm
- https://help.autodesk.com/cloudhelp/ENU/Fusion-Assemble/files/ASM-JOINTS.htm
- https://help.autodesk.com/cloudhelp/ENU/Fusion-Assemble/files/ASM-COMPONENTS.htm
- https://www.autodesk.com/in/products/fusion-360/overview
