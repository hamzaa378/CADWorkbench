#pragma once
// Native OCCT bridge for Sprint 29: no shape changes and no automatic repair.
// The caller is responsible for providing *independently transported* witness
// positions for each selected reference at every stage of the operation.
#include "MultiWitnessLineage29.h"
#include <BRepBuilderAPI_MakeShape.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <array>
#include <map>
#include <string>
#include <vector>
namespace cad::multi29 {
struct NativeReference {Reference description;TopoDS_Shape selected;};
struct NativeStage {
    std::string beforeToken,afterToken;
    TopoDS_Shape before,after;
    BRepBuilderAPI_MakeShape* operation=nullptr; // builder must remain alive
    std::map<std::string,std::array<gp_Pnt,3>> outputWitnesses;
};
struct NativeReview {
    Review lineage;
    std::map<std::string,TopoDS_Shape> resolved;
};
bool reviewNative(const std::vector<NativeReference>& selected,
                  const std::vector<NativeStage>& stages,
                  NativeReview* output,std::string* error=nullptr);
} // namespace cad::multi29
