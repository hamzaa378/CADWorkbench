# CADWorkbench — last Windows-observed UI source (Sprint 18)

This is the last UI-updated **source** archive, sanitized for GitHub.
All `src/ui/` source files are the same bytes found in the cumulative Sprint 22
source. GUI automation runners, pywinauto scripts, scenarios and their related
launcher/test-only patchers have deliberately been omitted.

Verification provenance (NOT included as executable tests): the user's
existing protected CADWorkbench Windows executable passed 160/160 UI
scenarios across the original and corrected Sprint 18 scenario revisions,
with an accepted mixed-revision audit. Those run results certify the
executed binary/scenarios, NOT a fresh compile from this sanitized archive.
Native recompilation from this archive, 130 CTests, and the separate 60
manual engineering acceptance cases are NOT claimed here.

This ZIP does not contain Sprint 19–23 candidate backend integrations.
It contains no executable, app build output, UI automation scripts, or
collected user scene/evidence files. SHA256 manifests have been regenerated
for this sanitized set of files; the new manifest digest intentionally differs
from the historical unsanitized source snapshot.

Open the CMake project in a configured Windows MSVC/Qt/OpenCascade/vcpkg
environment when you decide to build later. Publishing is source-only.
Review repository licensing and proprietary material before public posting.
