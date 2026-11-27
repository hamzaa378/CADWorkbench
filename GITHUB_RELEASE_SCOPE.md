# CADWorkbench Sprint 25 engineering development source (no UI automation)

**Not a Windows-native verified application release.** Source is cumulative
through Sprint 25 and inherits the last UI-updated Sprint 18 Qt code exactly.
No compiled executable or private GUI automation scripts are included.

Newly added native adapters for exact articulated motion poses, saved drawing
inspection, and saved-document SHA-256 recovery have **not** been compiled or
run against Windows Qt/MSVC/OpenCascade. Portable tests only validate the
kernel-independent logic and source contracts. All 130 native CTest registrations
remain in the CMake project but have not been run for these new sprints.

Read `SPRINT25_CONTINUE_HERE.md` for the change inventory, regression commands,
feature limitations, and `docs/SPRINT25_FRONTEND_REDESIGN_PLAN.md` for the planned
future UI changes. Do not confuse historical Sprint 18 UI acceptance with new
Sprint 25 feature acceptance. No manufacturing authorization is issued.

Before a public GitHub push, review ownership, third-party licenses, and
security-sensitive sample content. This ZIP intentionally excludes UI automation
and prior evidence but does not independently establish redistribution rights.
