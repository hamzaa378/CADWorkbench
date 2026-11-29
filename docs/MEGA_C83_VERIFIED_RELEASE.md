# Mega A+B+C — C83 native / HF1 UI verified

29 November 2026. Native MSVC configuration and compilation PASS; all 130 native CTests passed (41.52 s), 19 fixture files verified. Original live UI gate 50/53; three HF1 automation retries passed without changing the C83 executable. Combined scoped UI gate 53/53. The native archive and UI merger were independently checked. See the machine-readable [release record](MEGA_C83_VERIFIED_RELEASE.json).

## Source and evidence provenance
The original native-tested manifest is archived in `c83_native_verified_baseline/SHA256SUMS.txt`. C++ files, CMake, existing build scripts and original UI runner are unchanged. Publication adds documentation, original HF1 overlay and manifest records only. Native receipts are pinned to the original manifest and executable, not this publication snapshot. The overlay in `tools/mega_c83_hf1_verified_retry` is historical and retains its original pins. For reproducing the focused recovery use the original C83 source and evidence archives; do not bypass the pins. For new native builds use `RUN_MEGA_C83_WINDOWS_GATE.ps1` in a fresh build directory; the original runner may need adaptation for recurring UI issues. No fresh native test is claimed here.

## Scope and limitations
Nine new Mega C scenarios: seam sewing, plane splitting, connected trimming, linked sheet slots, anchored variable fillet edits, rotated bore recognition, CAD fixture screening, successive stock removal and target comparison. Prior 44 A+B cases passed. No full industrial qualification, executable CNC approval, 160-case historical rerun or Fusion 360 parity claim. Variable fillet acceptance starts from a native-generated fixture, not initial viewport creation. Compiler deprecation and shadowing warnings remain. General planar joints, nested editable assemblies, G1/G2 construction, broad sheet topology editing, persistent CAM and associative GD&T are still open.

## Publishing
Private repository recommended: historical machine paths and licensing still require review. New raw screenshots, raw logs and binaries are not included. Stage all source files, run `python -B VERIFY_SOURCE.py --git-index` and commit. Keep historical source ZIP and native executable separately. Use a separate branch for Mega D development.
