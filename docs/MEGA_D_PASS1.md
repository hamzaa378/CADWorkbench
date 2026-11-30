# Mega D Pass 1 (D84) — Persistent manufacturing operation replay

Base: verified Mega A+B+C C83/HF1 publication. Preserve the original native-tested C83 source, binary, and evidence separately. This pass adds a standalone Python/OpenCascade (OCP) tool and tests; no native C++ or CMake changes, no Windows native or live UI run.

## Engineering workflow
`tools/manufacturing_job84.py` accepts a bounded ordered JSON job, fixed aligned rectangular initial stock (X/Y minimum 0, Z maximum 0), a declared fixture-box inventory, and up to 16 nominal CSV operations. Each operation binds the exact path bytes by SHA-256 and specifies safe Z, depth, radius, flute length, tool-envelope height and margin. All future operations are preflighted before any geometry work. Every move is checked for continuous contact against conservative expanded fixture AABBs, including rapid and retract. Explicit empty fixture inventory means no fixture geometry was supplied; it is not evidence of machine safety. Safe Z is treated as a nominal start/reset for each operation at (0,0,safe_z); between-operation repositioning and tool change are not modelled.

Exact vertical cylinder plunges and capsule-shaped constant-depth XY sweeps remove material with OpenCascade Booleans from the preceding stock revision, not a fresh box. Each cut must preserve a valid single solid and non-increasing volume. An operation with no material removal is rejected. Each output B-rep is persisted with input/output hashes, removed/remaining volume and nominal path distance/time. The job output retains the original JSON, a normalized replayable job JSON, captured CSV bytes, stock snapshots and a hash-linked receipt. Validation or modelling failure before publication produces no destination. Existing destinations are never overwritten; I/O failure during final copying can leave an incomplete directory and verification will reject it. The verify command checks inventory, content hashes, path semantics and volume-chain consistency; it does not authenticate the author or rerun geometry. For fresh geometric verification run replay on the captured job into a new directory. Hashes are not signatures.

## Run
In a Python environment with OCP installed (available through `requirements-kernel-reference.txt`):

```powershell
python -B tools/manufacturing_job84.py replay examples/mega_d84_job/job.json --output D84_Example_Output
python -B tools/manufacturing_job84.py verify D84_Example_Output
python -B tools/manufacturing_job84.py replay D84_Example_Output/job.json --output D84_Example_Replay
```

Use a new destination each time. Output is raw `.brep` geometry, not a native `.cadscene` or a fully editable CAM timeline. The example contains two 20 mm traverses with a 3 mm cutter radius and 2 mm cutting depth. Use a trusted job file only. No CNC commands or machine safety certification, no cutting-force or engagement simulation, no automatic fixture/tool recognition, no general stock alignment, and no actual between-operation tool exchange or motion. Next stage: native C++ persistent operation model, actual CAD initial stock and per-operation setup identity, integrated operation tree, reviewed stock/target comparison and live UI tests.

## Verification
13 focused Python tests passed including actual OCP replay, output integrity and replayable snapshot, malformed path and fixture rejection, no-material rollback. An independent Boolean comparison with the uploaded C83 Windows successive-stock test showed zero volume in both differences for both stages. The test example reconstructs the same two paths using equivalent numeric values; it is not a copy of the raw desktop evidence. Static source audit passed, 130 existing native CTest registrations and 126 portable C++ registrations retained. No fresh native or portable C++ execution in D84; prior C83 test passage remains historical. See `MEGA_D_PASS1_RESULTS.json`.
