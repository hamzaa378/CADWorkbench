# Mega C Pass 4 — C81

80% Mega C, 20% unfinished Mega A+B requirements (priority, not measured hours). Cumulative development candidate based on exact C80 source. Preserve the protected A+B HF2/HF3 executable. No C78–C81 Windows compilation or live UI acceptance is claimed.

## Persistent variable-radius fillet

Select a current straight edge on one editable body, then Edit > General feature tree for any body > Add feature > Variable-radius edge fillet. The operation captures the existing persistent straight-edge witness and appends at the end of the graph. Enter positive start and end radii. Start means the lower coordinate along the dominant component of the saved tangent, and end the higher coordinate. The kernel contour orientation is resolved using actual endpoints, so a traversal reversal cannot reverse the radius law. Requires one open, unambiguous single-edge straight contour with unchanged length and direction; rejects unsupported or ambiguous successors. Actual OCCT linear radius evolution, existing feature graph transaction, validation, undo/redo and persistence. Does not support curved or multi-edge variable radius contours, arbitrary orientation changes, or general G2 blends. Existing grouped constant-size and individually sized finishing paths remain unchanged.

## CAD-derived nominal bore path

Inspect > Recognize CAD bores and plan nominal drilling. Select one single solid and enter orthogonal stock X/Z directions and origin. Actual transformed B-rep is inspected using strict full-cylinder and complete rim geometry, then the lower-left top stock bounding datum is derived automatically. Select one tool diameter; full-envelope bores only, exact diameter match within 0.0001 mm, overlapping/stepped recognized bores rejected. Each selected bore receives an independent inset full-length cylindrical void Boolean check. Unrecognized cylinders and nonmatching/partial/ blind bores are excluded, reported, not assumed machinable. Actual peck path uses existing neutral move audit and stock envelope. Review then export nominal CSV compatible with the fixture review plus a separate text setup receipt containing source identity, world stock frame, tool diameter and excluded inventory. New output paths only. Two files are not jointly atomic; if CSV write fails the unissued receipt may remain. No tool-tip or breakthrough allowance, stock clamping verification, actual machine simulation, feeds certification, or G-code.

## Stock versus target difference geometry

Inspect > Compare machined stock to target solid. Select two valid single solids already aligned in a shared coordinate system. Explicitly choose target. Uses independent non-destructive exact B-rep common and both differences. Validate topology and reconcile both original solid volumes. Report missing target material and excess stock separately; equal mass/volume is not a geometry match. Save the separate difference regions as a new project: red missing material, amber excess. Source document is unchanged; empty differences report without writing an empty project. No automatic alignment, dimensional surface deviation or production tolerance approval.

## Connected surface trimming

Create > Trim connected surface regions by plane. Detached plane partition conserves area; transform each fragment to plane coordinates and use tight geometry bounds to determine side. Group via actual shared-edge identity on the same side, not arbitrary proximity. Reject uncertain/coplanar fragments and nonmanifold groups. Construct valid connected face/shell regions; retain a reviewed region as an independent new surface. Existing individual face trim remains unchanged. Not general associative trimming, G1/G2 construction, or gap healing. Native C80 split fixture corrected: x=4 cuts both adjoining Y strips (4 faces); y=2 cuts one (3 faces). Both independently confirmed.

## A+B closure

Persistent variable-radius feature uses stable edge references and unchanged straight-spine verification. Gear pitch-distance validation now requires agreement in both axis directions, rejecting a distant slightly tilted axis pair which would pass a one-direction-only test. No claim of tooth contact or general moving planar solver.

## Native gate

Native assertions added to existing selected-edge, orthographic drawing (bore and stock comparison), and surface-modeling test executables; 130 native registrations preserved. The new native assertions are unexecuted on Windows. Independent OCP probes test primitive geometry, not the C++ application. The next build should be isolated and re-run the inherited 44-case HF3 UI scope with the candidate executable and add direct UI acceptance for C78–C81 workflows. Do not treat a historical native receipt as proof for this package. Deferred sheet slots/reliefs, general unfold/refold topology remapping, G1/G2 creation, more CAM operations, GD&T and outstanding assembly gaps remain open.
