# Mega D Pass 6 — D89 cumulative engineering candidate

Based on exact D88 ZIP SHA-256 `d354b6be0378e2e881828f56bf7670567dbf888a15cae2f8dc8315ed58a4e814`. The predecessor manifest is preserved. Development priority remains 70% D and 30% remaining A+B+C; not measured effort. C83 HF1 (130/130 native CTests, 53/53 scoped UI) remains the protected Windows executable. No Windows compilation or new live UI execution in this pass.

## D/C — Roughing and wall finishing
Inspect > Review and replay manufacturing job > Create circular pocket job. A new radial finishing allowance (0 = original single operation) generates two ordered stages with the same ideal vertical centre-cutting flat-end cutter. Roughing removes concentric layers inside the reduced radius; finishing plunges at the centre and uses a radial feed and full-depth wall chord pass. The allowance must exceed twice the requested chord tolerance, fit within the cutter radius and leave room for roughing. Tool containment, chord error, flute depth, operation budgets, safe-home return and declared fixture screening remain mandatory. No general engagement, helical entry, automatic feature recognition, exact machine collision, controller code or tool-change claim. Existing rectangular job fixture declarations are retained and screened; changed stock dimensions with fixtures or pinned stock reject replacement. The original editor stays unchanged on cancellation or rejection. Actual detached solid replay is still a separate explicit action. Default allowance zero preserves single-operation planning. Rough and finish output remains in the existing native job bundle format.

## A — Spline reference integrity
Require at least degree+1 poles and reject interior knot multiplicity exceeding degree for nonperiodic directed witnesses. Discontinuous interior representations are conservatively rejected; no general curve reparameterization or topology recovery.

## B — Tighter conservative planar motion screening
Every instant is within half an interval of a sampled endpoint; expand each sampled box by half the existing full-interval travel bound plus numerical pad, including the final pose. A fixture must be separated from all expanded sample boxes. Exact sampled overlap and final fit checks remain mandatory. This can reduce unnecessarily unresolved envelopes without claiming continuous clearance for overlapping envelopes or a persistent planar constraint solver.

## D — Independent native bundle geometry review
`python -B tools/verify_native_job_geometry89.py <bundle>` first runs D88 byte, receipt and motion checks; then independent OCP reads every saved B-rep, validates one solid per stage, recomputes volumes, and verifies each later solid has no material outside the preceding one within declared numerical tolerance. This is not cutter-path replay or authentication. Requires OCP; unavailable dependency fails explicitly. Can reject shifted equal-volume solids and fake geometry even if metadata is internally consistent. Test fixtures are synthetic, not native D89 acceptance evidence.

## Verification
- Eight focused portable executables GCC; D89 5,346 assertions also passed Clang. See d89_focused_regressions.txt.
- Independent OCP replay of compiled C++ generated rough/finish paths: 503.225758896 and 118.311080786 mm3 removed, final stock 19378.463160318 mm3, valid single solids. See d89_finishing_kernel_probe.json.
- Focused Python results in d89_focused_python.txt, including native bundle geometry tests.
- Added native CTest assertions in existing test executable for two-stage replay and fixture rollback. Native assertions unexecuted. Full portable and Python suites not rerun. All existing native CTest registrations retained.
- Next integration: preserve 53 C83 UI cases, implement live D85-D89 job create/rough/finish/fixture retention/rejection/cancel/replay/export, datum and inspection worksheets, planar placement/interval review; execute native build and CTests. No new live UI runner in D89.
