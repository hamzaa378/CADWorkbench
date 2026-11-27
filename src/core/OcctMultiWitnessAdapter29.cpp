#include "OcctMultiWitnessAdapter29.h"
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <cmath>
#include <algorithm>
#include <set>
#include <utility>
namespace cad::multi29 {
namespace {
bool belongs(const TopoDS_Shape& parent,const TopoDS_Shape& child){
    if(parent.IsNull()||child.IsNull())return false;
    TopTools_IndexedMapOfShape shapes;
    TopExp::MapShapes(parent,child.ShapeType(),shapes);
    for(int i=1;i<=shapes.Extent();++i)
        if(shapes.FindKey(i).IsSame(child))return true;
    return false;
}
bool measure(const gp_Pnt& position,const TopoDS_Shape& shape,double* distance){
    BRepExtrema_DistShapeShape check(BRepBuilderAPI_MakeVertex(position).Shape(),shape);
    check.Perform();
    if(!check.IsDone()||!std::isfinite(check.Value())||check.Value()<0)return false;
    *distance=check.Value();return true;
}
}
bool reviewNative(const std::vector<NativeReference>& selected,
                  const std::vector<NativeStage>& stages,
                  NativeReview* output,std::string* error){
    const auto fail=[&](const std::string& message){if(error)*error=message;return false;};
    if(!output||selected.empty()||selected.size()>256||stages.empty()||stages.size()>64)
        return fail("Invalid multi-witness lineage input.");
    try{
        std::vector<Reference> descriptors;
        std::map<std::string,TopoDS_Shape> tracked;
        for(const auto& entry:selected){
            const auto kind=entry.description.kind==Kind::Face?TopAbs_FACE:TopAbs_EDGE;
            if(entry.selected.IsNull()||entry.selected.ShapeType()!=kind||
               !belongs(stages.front().before,entry.selected)||
               !tracked.emplace(entry.description.id,entry.selected).second)
                return fail("Selected face/edge not present or duplicate stable ID.");
            descriptors.push_back(entry.description);
        }
        std::vector<Stage> evidence;
        for(std::size_t s=0;s<stages.size();++s){
            const auto& stage=stages[s];
            if(stage.before.IsNull()||stage.after.IsNull()||!stage.operation||
               stage.operation->Shape().IsNull()||
               !stage.operation->Shape().IsSame(stage.after)||
               !BRepCheck_Analyzer(stage.after,true).IsValid())
                return fail("Unverified or invalid OCCT operation output at stage "+std::to_string(s));
            Stage verified;verified.beforeToken=stage.beforeToken;verified.afterToken=stage.afterToken;
            std::map<std::string,TopoDS_Shape> localTargets;
            for(const auto& reference:descriptors){
                const auto& id=reference.id;
                const auto source=tracked.at(id);
                if(!belongs(stage.before,source))
                    return fail("A tracked ancestor is absent from the stage input: "+id);
                const auto points=stage.outputWitnesses.find(id);
                if(points==stage.outputWitnesses.end())
                    return fail("Three independently transported witness points are required: "+id);
                // Three coincident points are only one witness disguised as three.
                // Refuse the set before consulting kernel history.
                for(std::size_t a=0;a<3;++a){
                    for(std::size_t b=a+1;b<3;++b){
                        if(!std::isfinite(points->second[a].Distance(points->second[b]))||
                           points->second[a].Distance(points->second[b])<=1e-9)
                            return fail("Independently transported topology witnesses must be distinct: "+id);
                    }
                }
                std::vector<TopoDS_Shape> shapes;
                const auto add=[&](const TopoDS_Shape& shape){
                    if(shape.IsNull()||shape.ShapeType()!=source.ShapeType()||
                       !belongs(stage.after,shape))return;
                    for(const auto& existing:shapes)if(existing.IsSame(shape))return;
                    shapes.push_back(shape);
                };
                if(!stage.operation->IsDeleted(source))add(source);
                for(const auto& item:stage.operation->Modified(source))add(item);
                for(const auto& item:stage.operation->Generated(source))add(item);
                for(const auto& candidate:shapes){
                    std::string successor;
                    for(const auto& [key,existing]:localTargets){
                        if(existing.IsSame(candidate)){successor=key;break;}
                    }
                    if(successor.empty()){
                        successor="stage"+std::to_string(s)+"_candidate"+
                            std::to_string(localTargets.size()+1);
                        localTargets.emplace(successor,candidate);
                    }
                    Candidate item;item.source=s?evidence.back().afterToken+"::"+id:id;
                    // Stage-local tracking uses stable identity; remap below.
                    item.source=id;item.successor=successor;
                    item.kind=reference.kind;item.kernelHistory=true;item.inFinalBrep=true;
                    for(std::size_t k=0;k<3;++k)
                        if(!measure(points->second[k],candidate,&item.distancesMm[k]))
                            return fail("Could not measure OCCT witness distance for: "+id);
                    verified.candidates.push_back(std::move(item));
                }
            }
            // Evaluate this stage independently; do not carry forward a guess.
            // The portable reviewer expects previous stage successor IDs;
            // normalize these identity labels before the final review.
            std::vector<Reference> stageRefs=descriptors;
            Review temporary;
            if(!analyze(stageRefs,{verified},&temporary)){
                output->lineage=std::move(temporary);
                return fail("Split, merge or missing lineage at native stage "+std::to_string(s));
            }
            std::map<std::string,TopoDS_Shape> next;
            for(const auto& trace:temporary.traces)
                next.emplace(trace.original,localTargets.at(trace.current));
            tracked=std::move(next);
            evidence.push_back(std::move(verified));
        }
        // Link the stage-specific candidate names into a single trace.
        std::map<std::string,std::string> identity;
        for(const auto& ref:descriptors)identity[ref.id]=ref.id;
        for(auto& stage:evidence){
            std::map<std::string,std::string> newIdentity;
            for(auto& candidate:stage.candidates){
                const auto original=candidate.source;
                candidate.source=identity.at(original);
            }
            // The current verified stage has exactly one successor for each id.
            for(const auto& ref:descriptors){
                for(const auto& candidate:stage.candidates)
                    if(candidate.source==identity.at(ref.id)){
                        const auto pass=std::all_of(candidate.distancesMm.begin(),
                            candidate.distancesMm.end(),[&](double d){return d<=ref.toleranceMm;});
                        if(pass)newIdentity[ref.id]=candidate.successor;
                    }
            }
            identity=std::move(newIdentity);
        }
        Review full;
        if(!analyze(descriptors,evidence,&full)){
            output->lineage=std::move(full);
            return fail("Full native multi-stage lineage review rejected.");
        }
        NativeReview finished;finished.lineage=std::move(full);finished.resolved=std::move(tracked);
        *output=std::move(finished);
        if(error)error->clear();
        return true;
    }catch(const Standard_Failure&){return fail("OpenCascade threw during multi-witness mapping.");}
}
} // namespace cad::multi29
