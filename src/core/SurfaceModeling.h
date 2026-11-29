#pragma once

#include <QString>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax1.hxx>
#include <gp_Pln.hxx>
#include <gp_Vec.hxx>

#include <vector>

namespace cad {

// Fit one G0 surface to a unique closed edge loop (selection order independent); rejects gaps and invalid results.
bool makeBoundaryPatch64(const std::vector<TopoDS_Edge>& edges,TopoDS_Face* result,QString* error=nullptr);

// Explicit face-boundary route avoids ambiguous projected edge picking. A valid
// planar single-loop face is deep-copied exactly (including circular boundaries).
// Nonplanar single-loop faces use the existing bounded G0 filling operation.
// Inner loops are rejected rather than silently filled; output is transactional.
bool makeFaceBoundaryPatch66(const TopoDS_Face& source,TopoDS_Face* result,QString* error=nullptr);

// Builds a single ruled surface patch between two valid boundary edges.
// The output is assigned only after OCCT reports a valid, non-zero-area face.
bool makeRuledSurface(const TopoDS_Edge& firstBoundary,const TopoDS_Edge& secondBoundary,
                      TopoDS_Face* result,QString* error = nullptr);

// Builds a ruled shell between two wires. When edge counts differ, uses the
// OCCT compatible-section ruled loft instead of requiring matched topology.
// The result is an open surface shell, not a capped solid.
bool makeRuledSurfaceShell(const TopoDS_Wire& firstBoundary,const TopoDS_Wire& secondBoundary,
                           TopoDS_Shell* result,QString* error = nullptr);

// Creates a smooth, open loft shell through two or more ordered section wires.
// Sections must be valid non-degenerate wires; OCCT compatible-section
// matching handles differing edge counts when the kernel can form a valid shell.
// The result has no end caps and is not a solid.
bool makeLoftedSurfaceShell(const std::vector<TopoDS_Wire>& sectionWires,
                            TopoDS_Shell* result,QString* error = nullptr);

// Sweeps one valid edge along a finite translation vector to form a surface face.
bool makeExtrudedSurface(const TopoDS_Edge& profile,const gp_Vec& translation,
                         TopoDS_Face* result,QString* error = nullptr);

// Revolves one valid edge through an angle in radians (0, 2π] around an axis.
bool makeRevolvedSurface(const TopoDS_Edge& profile,const gp_Ax1& axis,double angleRadians,
                         TopoDS_Face* result,QString* error = nullptr);

// Offsets a bounded face. OCCT may return a face or shell depending on the
// source topology; zero offsets and invalid/self-intersecting results are rejected.
bool makeOffsetSurface(const TopoDS_Face& source,double offsetMm,double toleranceMm,
                       TopoDS_Shape* result,QString* error = nullptr);

// Extends selected U/V bounds of one face by a positive model-space distance.
// At least one side must be selected; the result is assigned only when valid.
bool extendSurfaceFace(const TopoDS_Face& source,double extensionMm,
                       bool extendUMin,bool extendUMax,bool extendVMin,bool extendVMax,
                       TopoDS_Face* result,QString* error = nullptr);

// Detached sewing and sampled tangent-plane continuity. Source shapes are deep-copied.
// A successful review is not a proof of continuous G1 or watertightness.
bool reviewSewnSurface78(const std::vector<TopoDS_Shape>& sources,double sewTolerance,
                         double gapLimit,double angleLimit,int sampleCount,
                         TopoDS_Shell* output,QString* report,QString* error=nullptr);

// Split a detached single face by an arbitrary plane; output only when every
// fragment is valid and the sum of their areas agrees with the source.
bool splitSurfaceAtPlane78(const TopoDS_Face& source,const gp_Pln& plane,
                           std::vector<TopoDS_Face>* fragments,QString* report,QString* error=nullptr);

// Split an open surface shell or face as a detached partition; return individual
// face fragments, not connected trimmed shell groups. Area is conserved.
bool splitSurfaceAtPlane80(const TopoDS_Shape& source,const gp_Pln& plane,
                           std::vector<TopoDS_Face>* fragments,QString* report,QString* error=nullptr);
// Group same-side fragments by actual shared-edge topology. Reject ambiguous
// side bounds, coplanar faces and nonmanifold groups; no inferred sewing.
bool splitSurfaceRegions81(const TopoDS_Shape& source,const gp_Pln& plane,
    std::vector<TopoDS_Shape>* regions,QString* report,QString* error=nullptr);
} // namespace cad
