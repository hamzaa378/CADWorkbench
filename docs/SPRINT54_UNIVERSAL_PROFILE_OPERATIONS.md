# Sprint 54 — shared profile operations and model library revision review
Source candidate only, derived from Sprint 53 and protected verified Sprint 51 HF2.

## Universal profile workflow
The Face solids ribbon group and Create menu share a `ProfileSolidRequest54` and
`buildProfileSolid54` / `commitProfileSolid54` transaction. S53 extrusion and loft
retain their existing geometric builders but now enter a common result dialog.
New independent body, Join as separate copy, Cut as separate copy and Intersect
as separate copy are supported for every operation. Boolean targets must be one
valid solid; a result must be one valid positive-volume closed solid. Empty,
disconnected and ineffective Join/Cut results are rejected. Source and target
identities, geometry, feature histories, joints and visibility remain unchanged;
this is deliberately NOT an in-place associative feature. Hide the originals
if needed. Commit rechecks source/target geometry tokens and the reviewed
revision, rebuilds the shape, and appends one body with one Undo checkpoint.

Revolve selected planar face: select a planar face in face mode, enter axis
origin, direction and signed angle (up to 360 degrees). An axis must lie in the
profile plane; profiles crossing that axis are rejected using an axis-local
bounding range. The default axis is offset outside the selected profile's
bounding radius. The kernel supports trimmed planar boundaries where a valid
solid is constructed. No automatic history or reference recovery yet.

Sweep: select one planar face, use Capture sweep profile face, then switch to
Select > Edges, select path edges and use Sweep captured profile along edges.
The captured face is revision-checked; new/open/recent-open clears capture.
Drag 1–64 edges into traversal order, optionally reverse the first edge. The
open chain must connect within 1e-6 mm, have no duplicate edges or revisited
vertices, and be tangent-continuous at joins. Start must lie in the profile
plane with a tangent normal to it. Curved edges are supported, but sharp
corners, closed paths, singular end tangents and more general orientation laws
are not. MakeWire uses detached edge copies. MakePipe uses a detached face.
No automatic associative rebuilding, guide rails or corner transitions.

## Shared model library
Import trusted package into library: choose an existing .cadmodel, verify its
checksum, inspect metadata and explicitly authorize detached scene loading.
Choose a destination library folder. Write the exact original package bytes
with new-only semantics; reject same filename. Rename the source file before
import to keep a second revision with the same filename. No current model
mutation; library preference is updated after success.
Compare model package revisions: choose two packages. Check integrity, compare
exact self-declared name and author labels, version labels, scene bytes and
same-version reuse terms. Detect same-version payload conflicts, duplicate
revision bytes and conflicting terms. This is not geometric equivalence,
authentication, version ordering, automatic update or a live component link.
CLI: `python tools/model_package53.py first.cadmodel --compare second.cadmodel`.
The envelope and scene format remain unchanged. Use trusted packages only.

## Migration and verification
`UNIVERSAL_FEATURE_MIGRATION.csv` maintains 14 workstreams. U03 and U04 now
have source foundations. All legacy commands remain; no removal until actual
native equivalence, persistence, Undo/Redo and UI acceptance. The independent
OCP replay script covers eleven reference solids with analytical volume
expectations. It does not execute the C++ application or its validation guards.
Native profileSolids54 subcase is included in the existing articulated scene
suite; 130 CTest registrations retained. See SPRINT54_DELTA_UI.md for future
native test specifications. No Windows build or UI run performed here.
