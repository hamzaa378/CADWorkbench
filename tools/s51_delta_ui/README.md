# Sprint 51 delta GUI candidate

No Windows GUI execution performed. This runner requires the fresh native gate with 130 CTests passing, source manifest and executable hash matched, and refuses the original HF1 executable hash. Keep original GitHub checkpoint and native build unchanged. Requires Windows active desktop, pywinauto and Pillow; close CADWorkbench first. Each case uses a separate launched process and isolated application profile. Evidence includes saved scenes, CSV, readbacks, screenshots, diagnostics and reports. No historical suite reruns or formal approval promotion.

## Executable candidates

| ID | Delta coverage |
|---|---|
| D45_frame | Conveyor support frame and manufacturing receipts |
| D46_conveyor | Indexed conveyor, motion export and saved tracks, reopen |
| D47_composition | Independent assembly insertion, overlap rejection, remapped identities and reopen |
| D47_whole_pose | Whole-scene pose, coordinate persistence, undo/redo |
| D48_drilling | Neutral drill path, review and CSV |
| D49_facing | Facing path, review and CSV |
| D50_pocket | Pocket path, CSV, stale approval invalidation, through-depth rejection |
| D50_configuration | Nested configuration preview, parent review, apply and saved geometry parameters |
| D50_linked_pose | External absolute-link recipe, nested static pose review, saved coordinates and track invariance |

| D45_48_workspace_filters | Industrial ribbon selection, joint and track filters, no model mutation |
| D47_48_schedule_recipe | Coordinated retiming, recipe export and rejection of stale recipe |
| D48_component_sync | Reviewed component update, cancellation, overlap rollback, Undo/Redo |
| D48_50_drawing_batch | Stale sheet refresh, independent diagnostics, Undo/Redo and reopen |
| D49_absolute_tracks | Absolute-anchor compiled tracks and recipe export |

Dedicated GUI coverage is incomplete: witnessed-edge repair and ambiguous/GD&T rejection still require a UI fixture and oracle; the native S49 subcase tests these. Not every browser filter or invalid input is covered. No formal approval promotion. Existing machine generation is fixture setup, not a repeated acceptance suite.

## Window ownership

Use process-filtered Win32 EnumWindows, exact window captions and expected owner-chain HWND. Nested dialogs are selected relative to the actual parent dialog; separate top-level dialogs are not searched as if they were children of the main content window. Native file dialogs require class #32770. Same-caption ambiguity, unexpected owner chains or unobservable input/readbacks block the case, never permit a guessed click. Verify old handle closed before proceeding; collect native window traces, accessibility and screenshots. Four pure offline selector tests passed; actual Qt/Windows ownership patterns must be checked in Sprint 51. No coordinate-based fallback or assumption of input value.

## Offline plan only (safe now)

From source root: `python -B tools/s51_delta_ui/run_delta.py --plan-only`

## After Sprint 51 native build only

From fresh Sprint 51 source root on Windows (use the actual new build path):

```powershell
$ErrorActionPreference = 'Stop'
$python = "$env:USERPROFILE\Downloads\CADWorkbench_UI_Python313\Scripts\python.exe"
$build = "$env:USERPROFILE\Downloads\CADWorkbench_S51_NativeBuild"
$gate = Join-Path $build 'verification\gate.json'
$out = Join-Path "$env:USERPROFILE\Downloads\CADWorkbench_S51_Delta_Evidence" (Get-Date -Format 'yyyyMMdd_HHmmss')
& $python -B .\tools\s51_delta_ui\run_delta.py --gate $gate --output $out --allow-active-desktop --smoke
if ($LASTEXITCODE -ne 0) { throw 'Delta smoke incomplete; inspect evidence before continuing.' }
```

Omit `--smoke` for all executable candidates, or use `--only ID ...` for focused reruns, always with a new evidence directory. Do not run now against HF1 or assume the nine candidates cover all delta features. Use `--remaining` for the disjoint complement of the four smoke cases. Use RUN_S51_WINDOWS_GATE.ps1 for gated execution.
