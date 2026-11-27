#include "OcctTopologyLineageAdapter.h"
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <cmath>
#include <map>
#include <set>
#include <utility>
namespace cad::lineage28 {
namespace {
bool hasSubshape(const TopoDS_Shape& owner,const TopoDS_Shape& sub){
    if(owner.IsNull()||sub.IsNull())return false;
    TopTools_IndexedMapOfShape all;
    TopExp::MapShapes(owner,sub.ShapeType(),all);
    for(int i=1;i<=all.Extent();++i)if(all.FindKey(i).IsSame(sub))return true;
    return false;
}
bool distanceTo(const gp_Pnt& point,const TopoDS_Shape& shape,double* value){
    BRepExtrema_DistShapeShape measure(BRepBuilderAPI_MakeVertex(point).Shape(),shape);
    measure.Perform();
    if(!measure.IsDone()||!std::isfinite(measure.Value()))return false;
    *value=measure.Value();return true;
}
}
bool reviewOcctLineage(const std::vector<NativeReference>& references,
                       const std::vector<NativeStage>& stages,
                       NativeResult* result,std::string* error){
    const auto fail=[&](const std::string& reason){if(error)*error=reason;return false;};
    if(!result||references.empty()||references.size()>256||stages.empty()||stages.size()>64)
        return fail("Invalid native topology review size or destination.");
    try{
        std::map<std::string,TopoDS_Shape> tracked;
        std::map<std::string,double> tolerances;
        std::vector<std::string> ids;
        for(const auto& ref:references){
            if(ref.stableId.empty()||ref.selected.IsNull()||
               !hasSubshape(stages.front().before,ref.selected)||
               (ref.selected.ShapeType()!=TopAbs_FACE&&ref.selected.ShapeType()!=TopAbs_EDGE)||
               !std::isfinite(ref.toleranceMm)||ref.toleranceMm<=0||ref.toleranceMm>1.0||
               !tracked.emplace(ref.stableId,ref.selected).second)
                return fail("Selected face/edge absent from source or duplicate reference.");
            ids.push_back(ref.stableId);tolerances[ref.stableId]=ref.toleranceMm;
        }
        std::vector<Stage> policies;
        std::vector<std::map<std::string,TopoDS_Shape>> stageShapes;
        policies.reserve(stages.size());stageShapes.reserve(stages.size());
        for(std::size_t stageIndex=0;stageIndex<stages.size();++stageIndex){
            const auto& operation=stages[stageIndex];
            if(operation.before.IsNull()||operation.after.IsNull()||!operation.operation||
               operation.operation->Shape().IsNull()||
               !operation.operation->Shape().IsSame(operation.after)||
               !BRepCheck_Analyzer(operation.after,true).IsValid())
                return fail("Native geometry stage has no matching, valid OCCT operation output.");
            Stage candidate;
            candidate.beforeToken=operation.beforeToken;
            candidate.afterToken=operation.afterToken;
            std::map<std::string,TopoDS_Shape> outputs;
            int stageOrdinal=0;
            for(const auto& id:ids){
                const auto source=tracked.at(id);
                if(!hasSubshape(operation.before,source))
                    return fail("Tracked subshape does not belong to this stage's source B-rep.");
                const auto witness=operation.afterWitnesses.find(id);
                if(witness==operation.afterWitnesses.end())
                    return fail("Missing explicit, output-pose witness for intermediate stage.");
                candidate.witnesses.push_back({id,tolerances.at(id)});
                std::vector<TopoDS_Shape> possible;
                const auto gather=[&](const TopoDS_Shape& shape){
                    if(shape.IsNull()||shape.ShapeType()!=source.ShapeType()||
                       !hasSubshape(operation.after,shape))return;
                    for(const auto& existing:possible)if(existing.IsSame(shape))return;
                    possible.push_back(shape);
                };
                gather(source); // same physical TShape retained
                for(const auto& shape:operation.operation->Modified(source))gather(shape);
                for(const auto& shape:operation.operation->Generated(source))gather(shape);
                for(const auto& shape:possible){
                    double distance=0;
                    if(!distanceTo(witness->second,shape,&distance))
                        return fail("Cannot measure actual witness-to-descendant distance.");
                    // A merged successor gets ONE target identity even when
                    // it appears in multiple original histories.
                    std::string successor;
                    for(const auto& [existingId,existingShape]:outputs)
                        if(existingShape.IsSame(shape)){successor=existingId;break;}
                    if(successor.empty()){
                        successor="s"+std::to_string(stageIndex)+"_"+
                            std::to_string(++stageOrdinal);
                        outputs.emplace(successor,shape);
                    }
                    candidate.candidates.push_back({id,successor,distance,true,true});
                }
            }
            Result evaluated;
            // The stage policy can be checked independently; full stages below
            // use the SAME immutable candidate evidence and witness tolerances.
            policies.push_back(std::move(candidate));
            stageShapes.push_back(std::move(outputs));
            // Remap for the next stage ONLY if every selected witness is unique.
            const auto& current=policies.back();
            std::map<std::string,TopoDS_Shape> remapped;
            for(const auto& id:ids){
                std::vector<std::string> matched;
                for(const auto& c:current.candidates)
                    if(c.source==id&&c.distanceMm<=tolerances.at(id))matched.push_back(c.successor);
                if(matched.size()!=1){
                    // Record failure through the policy; never fabricate a map.
                    Result partial;
                    review(ids,{current},&partial);
                    result->reviewed=std::move(partial);
                    return fail("Ambiguous or missing OCCT successor at stage "+std::to_string(stageIndex));
                }
                remapped.emplace(id,stageShapes.back().at(matched.front()));
            }
            std::vector<std::string> successors;
            for(const auto& [id,shape]:remapped){
                for(const auto& other:successors)if(remapped.at(other).IsSame(shape)){
                    Result partial;review(ids,{current},&partial);
                    result->reviewed=std::move(partial);
                    return fail("Merged selected ancestors require manual re-selection at stage "+
                        std::to_string(stageIndex));
                }
                successors.push_back(id);
            }
            tracked=std::move(remapped);
        }
        // Normalize stage-local stable reference identities: native OCC stages
        // keep original stable IDs; the portable engine needs resulting IDs to
        // become predecessor keys for each successive stage.
        std::vector<Stage> chained;
        chained.reserve(policies.size());
        std::map<std::string,std::string> running;
        for(const auto& id:ids)running[id]=id;
        for(auto stage:policies){
            for(auto& c:stage.candidates)c.source=running.at(c.source);
            std::map<std::string,std::string> next;
            for(const auto& id:ids){
                for(const auto& c:stage.candidates)
                    if(c.source==running.at(id)&&c.distanceMm<=tolerances.at(id))next[id]=c.successor;
            }
            running=std::move(next);
            chained.push_back(std::move(stage));
        }
        Result reviewed;
        if(!review(ids,chained,&reviewed)){
            result->reviewed=std::move(reviewed);
            return fail("Kernel history/geometry witness lineage failed conservative review.");
        }
        NativeResult completed;
        completed.reviewed=std::move(reviewed);
        completed.finalShapes=std::move(tracked);
        *result=std::move(completed);
        if(error)error->clear();return true;
    }catch(const Standard_Failure&){return fail("OpenCascade threw during reference lineage review.");}
}
} // namespace cad::lineage28
