# Mega C Pass 2 — C79

Priority allocation 80% Mega C / 20% A+B closure (not measured hours). Source-only candidate. No scene schema change. Preserves every Pass 1 file. Do not replace the verified A+B HF2/HF3 executable.

## Engineering changes

- Inspect > Develop folded sheet with proposed holes > Create perforated folded and flat project. Uses the saved current folded recipe and flange-local holes with positive edge, bend and web clearances. Constructs a detached closed exact line/circular-arc wire, extrudes it, builds the shop K-factor developed blank, and makes real cylindrical through cuts normal to each straight flange and its mapped flat position. Limits: 1–32 holes; legacy folded contour validation plus independent developed length, single-solid kernel topology, per-hole removed volume and final volume checks. Outputs a new independent scene with two frozen solid alternatives; folded geometry uses recipe-local coordinates and the flat model is moved in Z by sheet width+10 mm for non-overlap. User reviews before saving to a new project. The original recipe and model remain unchanged. No associative hole feature tree or automatic source update; K-factor shop length is not necessarily equal to geometric mid-surface length. No holes across bend zones, bend relief, springback, tooling or certified manufacturability.
- Inspect > Review nominal toolpath against fixture envelopes. Optional explicit selection of up to 64 solid bodies before invoking command. Actual OCCT world-space bounds with shape tolerances, translated by authored stock origin. World and stock axes must be aligned. Fixture identities and extents reported; existing manual box mode retained. Continuous conservative swept-envelope test on linear CSV moves; no precise fixture shape collision, stock removal, machine simulation or controller certification.
- A/B: cylindrical anchor selection requires mutual axis/radius equivalence across the complete candidate group. An exact saved-radius group retains precedence over unrelated coaxial radii. Pairwise checking rejects nontransitive tolerance chains independent of traversal order; deterministic representative selected by radius difference, radius, point and axis. No finite face identity or general passive joint solve.
- `tools/cadscene_inspect.py`: standard Python read-only scene inventory, strict JSON duplicate-key/schema/unit/part checks, bounded input, exact raw Base64 B-rep extraction into a new directory with safe numbered filenames and SHA-256 inventory. Never modifies original file. This is not a native kernel validator or a complete scene converter; use CADWorkbench STEP export for interchange preserving supported assembly hierarchy. No assembly reconstruction from raw extracted bodies or feature history conversion.

## Native CAD file format

`.cadscene` is CADWorkbench's own JSON format; current schema `cadworkbench.scene.v24`, mm units. Serialized bodies include Base64 OCCT B-rep and custom metadata/history; direct opening requires CADWorkbench. Text inspection is possible. For standard exact geometry exchange use File > Export STEP (or IGES); STL is mesh-only. DXF is supported for drawings and flat patterns. Native application metadata/feature history is not a standardized STEP feature timeline.

Example from extracted repository root (replace path):

```
python -B tools/cadscene_inspect.py "C:\path\model.cadscene"
python -B tools/cadscene_inspect.py "C:\path\model.cadscene" --extract "C:\path\model_breps"
```

The extraction destination must be new. Each raw B-rep can be read by a compatible OpenCascade-based tool. For the actual HF3 Windows configuration scene, a single B-rep was extracted and opened/validated independently with OCP. No raw user scene or machine path is distributed in this package.

## Verification scope and future native acceptance

123 portable GCC C++ executables passed; 1,310 Python tests passed, 3 skipped. Focused C79 3,349 and existing joint 10,029 assertions passed under GCC and Clang. Independent Python OCP probe built from coordinates emitted by the actual portable C79 planner: exact folded solid had four cylindrical bend faces, three new cylindrical hole faces; flat solid had three cylindrical hole faces; both valid single solids and each removed 314.159265 mm³. Independent probe exercised the same modelling primitives but is not a compile/run of SceneDocument.cpp. Existing `--folded-sheet-metal` native test extended with invalid hole rollback, actual pair creation, source identity/revision preservation, destination undo/redo and save/reopen. All 130 native registrations retained. New UI path not yet executed or included in full automated acceptance. Next consolidated build: rerun 130 CTests, existing 44 scoped UI scenarios (port HF3 recovery without repinning old evidence), plus new C78/C79 cases for exact sheet pair, cancellation, stale/invalid recipe and non-overwrite, fixture stock translation with known crossing/noncrossing path. Retain native logs and screenshots. Further work: persistent associative cut/refold, exact surface trimming/healing, machining-feature and stock simulation, general assembly graph and drawing-reference requirements.
