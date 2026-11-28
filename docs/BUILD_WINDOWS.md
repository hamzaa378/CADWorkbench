> Sprint 62 is source-only; next native gate is Sprint 65. Preserve the verified Sprint 51 HF2 build and do not use its build directory for this candidate. The instructions below are for a later, separately authorized fresh build.

# Windows build from source

## Prerequisites

Windows 10/11 x64; Visual Studio with Desktop development with C++ (MSVC, Windows SDK, CMake tools); Git for Windows; CMake >= 3.24 with support for the chosen Visual Studio generator; Python 3.12 or 3.13 recommended; a bootstrapped vcpkg checkout. The application CMake requests Qt 6.5 or newer (Core, Gui, Widgets, Concurrent, Svg, PrintSupport) and OpenCASCADE 8.0.1 or a compatible version accepted by its CMake package. The manifest contains `qtbase`, `qtsvg`, `opencascade` but no builtin baseline, so a fresh dependency resolution is not a byte-for-byte reproduction of the historical dependency set.

Use a PowerShell session with `cmake.exe`, `ctest.exe`, `python.exe` and `git.exe` available (e.g. Visual Studio Developer PowerShell if necessary). Check `cmake --help` for available generators. Existing verified dependency directories must not be modified or deleted.

## A. Build with the existing verified dependency prefix (original developer machine)

From the repository root:

```powershell
$env:VCPKG_ROOT = 'C:\vcpkg'
$dep = Join-Path $env:USERPROFILE 'Downloads\CADWorkbench_Sprint16_New_Test_20261118_151507\CADWorkbench\build\vcpkg_installed\x64-windows'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\BUILD_WINDOWS.ps1 -ExistingDependencyPrefix $dep
```

The default generator is `Visual Studio 18 2026`, matching the original HF1 gate. `-Generator 'Visual Studio 17 2022'` is an alternative only if that installed compiler/dependency combination works. The wrapper configures a new build tree, uses the existing prefix without manifest installation, and does not rebuild the protected S41 build.

## B. Clean developer machine

Install prerequisites first. If no vcpkg checkout exists, choose a fresh directory (do not overwrite an existing one):

```powershell
Set-Location $env:USERPROFILE
git clone https://github.com/microsoft/vcpkg.git vcpkg
& .\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = Join-Path $env:USERPROFILE 'vcpkg'
```

Return to the CADWorkbench repository root, then run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\BUILD_WINDOWS.ps1
```

The manifest installs dependencies for x64-windows. First build may require substantial disk space and compilation time. A current vcpkg checkout can resolve different versions; if configuration fails on OCCT or Qt, obtain a compatible dependency set instead of weakening version requirements. Exact historical vcpkg commit/port versions were not supplied, so a deterministic fresh dependency build is not established. The clean-build wrapper has not been executed on Windows during packaging.

## C. Verify and launch

The script verifies current candidate integrity and historical manifest provenance, runs CMake configure/build, checks exactly 130 registered tests and runs CTest with failure output. It writes `build/verification/` with logs and `gate.json` and creates the executable `build/Release/CADWorkbench.exe`. The default is serial build to reduce concurrent dependency-copy errors; `-Jobs 4` is optional. A failure stops execution and does not create a PASS gate. An existing build directory is refused; use a new `-BuildRoot` outside the repository rather than deleting a prior verified build.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\LAUNCH_WINDOWS.ps1
```

For a custom build directory pass the same `-BuildRoot` to both scripts. The launch wrapper verifies the newly built executable against its local gate and sets the recorded Qt runtime/plugin paths. A different binary hash from the original HF1 is normal; the private S43/S44 suites pin the historical executable and would require deliberate requalification for a fresh build. A fresh native PASS does not imply fresh GUI acceptance.

## Portable checks

From the repository root, `python -B tools/preflight_major_build.py --root .` and `python -B tools/verify_130_tests.py` verify source and registrations. Portable CI at the repository root uses Python, OCP reference geometry and GCC/Clang; it does not build the Windows GUI.
