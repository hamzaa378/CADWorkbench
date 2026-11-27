#include "DetachedOcctFeatureRebuild.h"
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <cmath>
#include <set>

namespace cad::dependency {
namespace {
TopoDS_Shape detachedCopy(const TopoDS_Shape& shape){
    BRepBuilderAPI_Copy copy(shape,true,true);
    return copy.Shape();
}
bool validSolidOrShell(const TopoDS_Shape& shape,std::string* reason){
    if(shape.IsNull()){if(reason)*reason="Null OpenCascade B-rep";return false;}
    try{
        BRepCheck_Analyzer analyzer(shape,true);
        if(!analyzer.IsValid()){
            if(reason)*reason="OpenCascade topology failed BRepCheck";
            return false;
        }
        return true;
    }catch(const Standard_Failure&){
        if(reason)*reason="OpenCascade topology validation threw";
        return false;
    }
}
}
bool validateUniqueBrepWitnesses(const TopoDS_Shape& shape,
    const std::vector<BrepWitness>& witnesses,std::string* error){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(shape.IsNull()||witnesses.size()>2048)return fail("Invalid B-rep or too many witnesses.");
    std::set<std::string> ids;
    for(const auto& witness:witnesses){
        if(witness.stableId.empty()||witness.stableId.size()>128||
           !ids.insert(witness.stableId).second||
           !std::isfinite(witness.resolutionMm)||witness.resolutionMm<=0||
           witness.resolutionMm>0.1||
           !std::isfinite(witness.point.X())||
           !std::isfinite(witness.point.Y())||
           !std::isfinite(witness.point.Z()))
            return fail("Malformed, duplicate or over-broad topology witness.");
        try{
            const TopoDS_Shape vertex=BRepBuilderAPI_MakeVertex(witness.point).Shape();
            const TopAbs_ShapeEnum kind=witness.dimension==WitnessDimension::Edge?
                TopAbs_EDGE:TopAbs_FACE;
            std::size_t matches=0;
            for(TopExp_Explorer walk(shape,kind);walk.More();walk.Next()){
                BRepExtrema_DistShapeShape distance(vertex,walk.Current());
                distance.Perform();
                if(!distance.IsDone())return fail("Could not evaluate geometric witness distance.");
                if(distance.Value()<=witness.resolutionMm)++matches;
                if(matches>1)return fail("Topology split/merge created ambiguous witness successors.");
            }
            if(matches!=1)return fail("Topology witness deleted or not on surviving subshape.");
        }catch(const Standard_Failure&){return fail("OpenCascade witness matching failed.");}
    }
    if(error)error->clear();
    return true;
}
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
    OcctRebuildCandidate* result,std::string* error){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!result||!operation)return fail("Missing native geometry operation or output.");
    std::set<std::string> proposedIds;
    for(const auto& node:proposed)proposedIds.insert(node.id);
    for(const auto& [id,items]:preservedWitnesses)
        if(!proposedIds.contains(id)||items.size()>2048)
            return fail("Witness inventory refers to an absent feature.");
    try{
        const TopoDS_Shape scratchBase=detachedCopy(newBaseShape);
        std::map<std::string,TopoDS_Shape> scratchSources;
        for(const auto& [name,shape]:namedSources)
            scratchSources.emplace(name,detachedCopy(shape));
        std::vector<FeatureArtifact<TopoDS_Shape>> scratchCache;
        for(const auto& row:previousShapes){
            scratchCache.push_back({row.featureId,row.token,
                row.token.empty()?TopoDS_Shape{}:detachedCopy(row.artifact)});
        }
        const ArtifactBuilder<TopoDS_Shape> builder=[&](const FeatureRecord& node,
            const std::vector<std::reference_wrapper<const TopoDS_Shape>>& inputs,
            TopoDS_Shape* output,std::string* token,std::string* reason){
            std::vector<TopoDS_Shape> scratch;
            for(const auto& item:inputs)scratch.push_back(detachedCopy(item.get()));
            TopoDS_Shape shape;
            if(!operation(node,scratch,&shape,token,reason))return false;
            if(!validSolidOrShell(shape,reason))return false;
            const auto it=preservedWitnesses.find(node.id);
            if(it!=preservedWitnesses.end()&&
               !validateUniqueBrepWitnesses(shape,it->second,reason))return false;
            *output=detachedCopy(shape);
            return true;
        };
        const ArtifactInspector<TopoDS_Shape> inspector=validSolidOrShell;
        DetachedArtifactBatch<TopoDS_Shape> batch;
        if(!stageDetachedFeatureArtifacts<TopoDS_Shape>(previous,proposed,scratchCache,
            previousBaseRevision,newBaseRevision,scratchBase,previousSources,newSources,
            scratchSources,builder,inspector,cancelled,&batch,error))return false;
        for(const auto& artifact:batch.outputs){
            const auto it=preservedWitnesses.find(artifact.featureId);
            if(it!=preservedWitnesses.end()){
                std::string why;
                if(!validateUniqueBrepWitnesses(artifact.artifact,it->second,&why))
                    return fail("Cached/rebuilt witness verification failed: "+why);
            }
        }
        OcctRebuildCandidate candidate;
        candidate.staged=std::move(batch);
        candidate.acceptedWitnesses=preservedWitnesses;
        *result=std::move(candidate);
        if(error)error->clear();return true;
    }catch(const Standard_Failure&){return fail("OpenCascade detached rebuild threw; nothing committed.");}
}
} // namespace cad::dependency
