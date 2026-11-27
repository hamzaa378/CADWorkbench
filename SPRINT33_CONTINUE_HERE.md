# CADWorkbench Sprint 33 — Windows native integration & start of UI acceptance

**Status as delivered on 2026-11-22:** Source implementation and source-only portable regression. **Windows native MSVC/Qt/OpenCascade compile has NOT run in the authoring environment; 130 CTests and GUI smoke remain NOT RUN until verified on the owner's Windows machine.** Protected Sprint16 compiled baseline remains untouched.

## Base and compatibility

Cumulative source based on Sprint32 full GitHub source. Prior Sprint19–32 engine sources retained. The 13-file UI baseline is intentionally changed in `src/ui/MainWindow.cpp` and `src/ui/MainWindow.h` for Sprint33 diagnostic controls. All other 11 UI source files remain byte-identical to Sprint32. There are no UI automation runners in this GitHub ZIP and no Windows binaries.

## New user-facing functionality (native compilation pending)

- `File > Sprint 33 engineering UI test readiness...`: read-only dialog showing active document revision/dirty state, model body and assembly group counts, native project audit finding counts, opt-in recovery timer state, and each saved drawing sheet's source currency, stale linked annotations, missing bodies.
- Diagnostic JSON export through `QSaveFile` atomic output, with schema `cadworkbench-s33-ui-diagnostic-v1`. It explicitly says `engineering_approval:false` and `native_test_verification:NOT_RECORDED_BY_THIS_DIALOG`; requires an ordinary `.json` path that is not the active CAD document or a symbolic link.
- Readiness dialog opens actual existing project audit and verified recovery browser, or selects an affected drawing source owner for manual inspection. Selecting affects UI selection, not geometry or document revision.
- Stable Qt object names support a deterministic, testable UI acceptance matrix (new IDs: `S33UiTestReadinessAction`, `S33UiTestReadinessDialog`, `S33UiTestDrawingTable`, `S33UiTestReadinessSummary`, `S33ExportDiagnosticJsonButton`, `S33SelectDrawingOwnerButton`, `S33OpenDocumentAuditButton`, `S33OpenRecoveryBrowserButton`).
- `tools/verify_s33_ui_contract.py` and `tests/test_sprint33_ui_contract.py` enforce source-level safety and declared names. They are NOT a substitute for native compilation.

## Windows build and gate

1. Install Sprint33 source via `CREATE_CADWORKBENCH_S33_FRESH_SOURCE_FOLDER_20261122.ps1` (a separate downloadable installer) into `Downloads\CADWorkbench_Sprint33_SourceOnly_20261122`.
2. Run `RUN_S33_WINDOWS_NATIVE_BUILD_AND_TEST.ps1` from the source ZIP or `RUN_S33_WINDOWS_NATIVE_BUILD_AND_TEST_20261122.ps1` separately using Visual Studio 2022, CMake, Qt6 >= 6.5, OpenCASCADE >= 8.0.1 and optional vcpkg toolchain. **This is an actual native build command intended to be executed on Windows; it has not been executed here.**
3. Build script will refuse existing build roots and protect old baselines. Preflight, CMake configure, Release compilation, native CTest discovery (>=130), all CTests, optional `windeployqt` deployment, and JSON status are separate evidence stages. All 130 historic tests are expected; no test skip is silently accepted.
4. If compilation fails, share the actual `S33_EVIDENCE/S33_02_BUILD.log` and `S33_WINDOWS_NATIVE_GATE.json`. **Do not report Sprint33 native PASS until true MSVC and native CTest evidence is available.**
5. Open the new executable and run 92 new UI cases using the separate **Sprint33 UI Test Pack**. It is separate from this public source archive to respect the no-UI-automation distribution rule. Run 21 Sprint17 and 160 Sprint18 historical scenarios against the new executable, plus 60 formal manual engineering acceptance cases; earlier PASS evidence is not transferable.

## Important boundaries

- No engineering manufacturing approvals are created by the readiness panel.
- The saved drawing list is read-only; manual selection is separate from sheet revision approval.
- Build/CTest are required before UI acceptance. GUI automation cannot substitute for actual save/reopen, geometry and collision engineering acceptance.
- The Sprint32 opt-in autosave and recovery operations remain unchanged and should receive full UI acceptance on Windows.
- Do not run the old Downloads cleanup until a new native release passes required gates.

## Next after first MSVC run

Triage by type: missing dependencies/Qt runtime; C++ compiler errors from uncompiled Sprint19–32 adapters; CTest regressions; GUI launch; required workflow acceptance. Fix one category at a time, preserve the last verified build, and rerun affected tests followed by all native CTests.
