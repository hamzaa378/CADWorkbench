# Sprint 45 — industrial workflow and UI development candidate

Baseline: the flat S44 GitHub source archive, manifest 3936105e386625ec902df6b1ddc7529e9a1d4f53ffbab9a0e7f67e1a5f3c6038. Do not modify the old GitHub checkpoint or Sprint41 HF1 executable. Planned allocation for this pass only: 65% engineering backend, 30% UI/workflow, 5% packaging/verification. Future passes return to 75/20/5. These are priorities, not measured elapsed-time fractions.

## New capabilities

- Industrial workspace with Machines, Motion, Revise, Manufacture and Validate groups. Reuses existing QActions and command IDs; prior eight workspace selector values and nine ribbon tabs remain stable. Short ribbon labels with full tooltip text. No Autodesk assets or exact Fusion replication.
- Assembly > Create conveyor support frame and size drive. Generates square-ended RHS support rails, crossmembers and paired legs from user dimensions, stations and material code. Default 2400 x 800 x 900 mm, 60 x 60 x 3 RHS, four stations, 14 solids, 14,240 mm net cut length and 76.46026 kg nominal mass. Actual frame creation uses the existing reviewed S41 solid-builder transaction, including geometry checks against the scene, receipt generation, Undo checkpoint, and independent stock extraction. User chooses unique member prefix. Preview invalidation protects against stale edits; export TXT and commit require current validated review. This does not create actual belt or roller solids, welds, bracing, anchors or joints.
- Nominal horizontal conveyor drive and indexing worksheet. Effective drag = m*g*mu + added resistance. Acceleration force = drag + m*a. Factored roller torque = factored force * radius. Motor torque = roller torque/(reduction*efficiency); rpm follows roller diameter and belt speed. Speed-limited symmetric trapezoid/triangle calculates point-to-point time. This is not a motor duty-cycle rating, belt tension/slip check, dynamic simulation or structure rating.

## Acceptance workflow to run after a new native build

1. Open Industrial workspace; verify every group invokes the existing menu action, all previous workspace choices still work, and keyboard navigation/tab labels work at normal and high DPI.
2. In a fresh empty scene open conveyor support frame; calculate and validate. Confirm default 14 solids and stated cut length. Export the unissued report; create the reviewed frame. Verify selected intact members produce stock rows in Linear stock cut plan. Save, reopen, Undo/Redo on supported transaction, and verify receipts/volume/IDs. Reopen verification and Undo/Redo are separate because history may not persist across reopening.
3. Reject wall >= half section; reject too-close stations, duplicate names, invalid IDs, and positive volume intersection with an existing solid; verify no scene mutation. Change a valid input after preview; verify Create/Export disable until revalidation.
4. Verify the alternate 3101 x 905 x 1001 mm frame, 65 x 65 x 4 RHS, five stations yields 17 solids. Repeat save/reopen and stock checks. Verify invalid inputs never create a partial frame.
5. Verify default drive results: running force 90.60788 N, accelerating force 138.60788 N, factored roller torque 10.395591 Nm, acceleration distance 312.5 mm, 2000 mm index time 5.25 s. Change move distance to 100 mm; triangular profile 1 s, peak speed 200 mm/s. Review limitations and report inputs.

## Verification

- Focused C++ suites: conveyor, S41 structural members, stock, gantry, robot, full-pose IK and browser query: 7/7 GCC; new suite also Clang. 1500 deterministic valid-configuration property trials per new suite execution. 100 portable registrations; other 93 not rerun here.
- Independent OCP replay: default 14, alternate 17 valid solids, analytic volume and oriented bounds checked, zero positive-volume overlaps. Default STEP round-trip 14 solids and aggregate volume conserved. Independent Python kernel replay, not the Windows application.
- Python discovery: 1,191 tests ran, 1,188 passed and 3 skipped. Additional historical workspace test script: 7/7 passed. 130 native CTest registrations preserved. No new native binary or GUI results. S44 160/160 and 36/36 remain historical evidence; formal approval remains 0/60.
