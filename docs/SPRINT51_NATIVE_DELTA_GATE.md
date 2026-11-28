# Sprint 51 consolidated native and delta UI gate

Cumulative S45–50 application code, no further C++ features in S51. Preserve original HF1 and GitHub checkpoint. Use a fresh build tree and existing known-good dependencies.

From the extracted flat source directory in fresh Windows PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
& .\RUN_S51_WINDOWS_GATE.ps1 -AllowActiveDesktop -Jobs 4
```

Verifies source, runs nine offline gate/window tests, builds Release with known dependency prefix and executes all 130 native CTests. JUnit must show 130 distinct completed cases and summary and exit must agree. Source manifest and executable rechecked before PASS. Native logs and gate archived separately, even on build failure if logs exist. GUI phase runs only after native gate, on unlocked desktop, using existing Python 3.13 UI environment. Each scenario starts its own CAD process and profile. Four smoke cases disjoint from ten remaining cases. No S43/S44 historical suite rerun. Do not interact with mouse/keyboard during UI execution.

For native only pass `-NativeOnly`. After successful native gate use `-UiOnly -AllowActiveDesktop` to skip compilation. Focused retry: `-UiOnly -AllowActiveDesktop -Only @('D50_linked_pose')`. Same BuildRoot for retries; choose a fresh BuildRoot for a failed native build, never delete old verified build. Default Downloads/CADWorkbench_S51_NativeBuild, existing Sprint16 dependency prefix and C:/vcpkg. Override explicit paths if different. `LAUNCH_WINDOWS.ps1 -BuildRoot <path>` requires PASS gate.

Upload `S51_Native_Evidence_*.zip` in Downloads and smoke/remaining evidence ZIPs in Downloads/CADWorkbench_S51_Delta_Evidence. If build fails before logs, paste console. A UI blocker is not an application defect without evidence. No formal approval.

14 candidate UI workflows, four smoke and ten remaining. See tools/s51_delta_ui/README.md for IDs. Native S45–50 regression additions remain in 130 registered CTests. Direct witnessed edge repair, stale GD&T and ambiguous annotation rollback do not yet have a dedicated UI test; native S49 subcase covers these. Native compilation, actual Windows window ownership, Qt accessibility and all 14 UI cases remain pending. C++ application and native test sources byte-identical to S50. Offline tests synthetic, not real UI runs.
