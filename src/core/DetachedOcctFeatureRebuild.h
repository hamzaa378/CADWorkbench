#pragma once
// Sprint 22: native OpenCascade execution boundary for independently staged
// dependency DAGs. Output is a detached candidate, NEVER a SceneDocument write.
#include "DetachedFeatureArtifactBuild.h"
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace cad::dependency {
enum class WitnessDimension { Edge, Face };
struct BrepWitness {
    std::string stableId;
    WitnessDimension dimension=WitnessDimension::Edge;
    gp_Pnt point;                 // witness on intended edge or face
    double resolutionMm=1e-5;    // explicit user tolerance; no silent remapping
};
struct OcctRebuildCandidate {
    DetachedArtifactBatch<TopoDS_Shape> staged;
    std::map<std::string,std::vector<BrepWitness>> acceptedWitnesses;
};
using OcctGeometryOperation=std::function<bool(const FeatureRecord&,
    const std::vector<TopoDS_Shape>&,TopoDS_Shape*,std::string*,std::string*)>;
// Validates unique point-to-subshape membership. If a witness could refer to
// multiple surfaces/edges after a split/merge, return false and request review.
bool validateUniqueBrepWitnesses(const TopoDS_Shape& shape,
    const std::vector<BrepWitness>& witnesses,std::string* error=nullptr);
// Every input is deep-copied into scratch OCCT topology. No return is allowed
// until BRepCheck passes for every output and all preserved witnesses resolve.
// Candidates must be integrated with the existing SceneDocument's own undo,
// revision and transactional commit logic by a later, separately tested adapter.
bool stageDetachedOcctFeatures(
    const std::vector<FeatureRecord>& previous,
    const std::vector<FeatureRecord>& proposed,
    const std::vector<FeatureArtifact<TopoDS_Shape>>& previousShapes,
    const std::string& previousBaseRevision,const std::string& newBaseRevision,
    const TopoDS_Shape& newBaseShape,
    const std::vector<SourceRevision>& previousSources,
    const std::vector<SourceRevision>& newSources,
    const std::map<std::string,TopoDS_Shape>& namedSources,
    const std::map<std::string,std::vector<BrepWitness>>& preservedWitnesses,
    const OcctGeometryOperation& operation,const WaveCancel& cancelled,
    OcctRebuildCandidate* result,std::string* error=nullptr);
} // namespace cad::dependency
