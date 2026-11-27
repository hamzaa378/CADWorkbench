#pragma once
// Sprint 28. Native witness/OCCT history bridge. A candidate is accepted only
// when present in the actual final B-rep and supported by fresh kernel history.
// This adapter never modifies SceneDocument or updates a feature reference.
#include "TopologyLineageReview.h"
#include <BRepBuilderAPI_MakeShape.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <map>
#include <string>
#include <vector>
namespace cad::lineage28 {
struct NativeReference {
    std::string stableId;
    TopoDS_Shape selected;
    gp_Pnt witness; // output-pose witness (for EACH stage)
    double toleranceMm=1e-5;
};
struct NativeStage {
    std::string beforeToken,afterToken;
    TopoDS_Shape before,after;
    BRepBuilderAPI_MakeShape* operation=nullptr; // must outlive this call
    // Keyed by stable identity. For stages after first, witness points MUST be
    // transported independently into each stage's post-operation coordinate frame.
    std::map<std::string,gp_Pnt> afterWitnesses;
};
struct NativeResult {
    Result reviewed;
    std::map<std::string,TopoDS_Shape> finalShapes;
};
bool reviewOcctLineage(const std::vector<NativeReference>& references,
                       const std::vector<NativeStage>& stages,
                       NativeResult* result,std::string* error=nullptr);
} // namespace cad::lineage28
