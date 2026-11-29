# Sprint 65 isolated native and delta acceptance gate

Candidate only. Production `src/` and CMake registrations are byte-identical to Sprint 64. The only C++ change is optional native regression fixture export, enabled by the gate during CTest. Preserve S51 HF2 and all old evidence. No native run was performed in the development container.

## Windows execution

Use the existing Visual Studio 18 2026, vcpkg dependency prefix, and UI Python environment from S51. Extract the verified source ZIP into a new `Downloads\CADWorkbench_S65_Source` directory. Close CADWorkbench; keep the interactive desktop unlocked, do not use mouse or keyboard while tests run. From the extracted root:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
& .\RUN_S65_WINDOWS_GATE.ps1 -AllowActiveDesktop -Jobs 4
```

The runner verifies source and offline automation contracts, creates `Downloads\CADWorkbench_S65_NativeBuild`, configures and compiles Release, executes all 130 native CTests, checks the exact discovery and JUnit inventory, and validates three native-generated geometry fixture pairs. The executable and source manifest hashes are pinned. Only then does it run four smoke UI cases, followed by 27 remaining cases. A failed smoke batch stops progression. Never overwrite an existing build. Dependency paths and Python may be overridden through runner arguments; no automatic dependency installation.

Native-only: `& .\RUN_S65_WINDOWS_GATE.ps1 -NativeOnly -Jobs 4`. Once the native gate passes, run all UI cases with `-UiOnly -AllowActiveDesktop`, or only smoke with `-UiOnly -AllowActiveDesktop -Phase Smoke`, or remaining with `-UiOnly -AllowActiveDesktop -Phase Remaining`. Focused retry: `& .\RUN_S65_WINDOWS_GATE.ps1 -UiOnly -AllowActiveDesktop -Only D64_boundary_patch,D63_fasteners`. Use the same BuildRoot if customized. Do not rerun native or passing cases merely to diagnose a UI blocker. If native compilation fails, retain the build and evidence for a reviewed fix; the initial gate does not authorize incremental resume.

Upload `Downloads\S65_Native_Evidence_*.zip` and the actual `Downloads\CADWorkbench_S65_Delta_Evidence\S65_*.zip` files printed by the runner. Evidence includes native logs, JUnit, fixture hashes, UI results, screenshots, saved scenes and diagnostics where available. Failure and uncertain UI selection never count as a pass. An interruption before report creation may leave only an evidence directory; preserve it.

## Scope and limits

See `SPRINT65_UI_COVERAGE.csv` for 31 executable scoped scenarios, not an exhaustive acceptance of every operation/edge case. Existing basic commands are used to create isolated fixtures, not to repeat historical UI acceptance. Native-generated hollow loft, closed sweep and two-bore loft fixtures exercise the actual application's recipe loading and preview workflow; they do not test manual selection of those advanced boundaries. Direct selection depends on the actual viewport and Qt accessibility behaviour; first Windows execution may expose blockers. The 60 formal engineering cases remain unapproved. No legacy removals or parity claims. S51 HF2 remains the protected executable until S65 evidence is accepted. Historical S51 build scripts and specifications are retained for provenance, not for current execution.

Development checks: six focused portable suites passed under GCC and Clang (380,857 assertions per compiler); full unittest suite 1,268 passed, three skipped; static audit and 130 registrations retained. Offline UI contracts are not desktop execution. No new independent kernel reference replay in this pass.
