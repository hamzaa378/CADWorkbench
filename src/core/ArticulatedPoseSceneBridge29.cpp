#include "ArticulatedPoseSceneBridge29.h"
#include "SceneDocument.h"
#include <BRepCheck_Analyzer.hxx>
#include <Standard_Failure.hxx>
#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
namespace cad {
namespace {
pose29::Rigid inverse(const pose29::Rigid& p){
    pose29::Rigid out;
    for(int i=0;i<3;++i)for(int j=0;j<3;++j)
        out.r[3*i+j]=p.r[3*j+i];
    out.t=pose29::apply(out,{-p.t.x,-p.t.y,-p.t.z});
    return out;
}
gp_Trsf toOcct(const pose29::Rigid& p){
    gp_Trsf out;
    out.SetValues(p.r[0],p.r[1],p.r[2],p.t.x,
                  p.r[3],p.r[4],p.r[5],p.t.y,
                  p.r[6],p.r[7],p.r[8],p.t.z);
    return out;
}
}
bool makeSavedJointPoseCallback29(const SceneDocument& saved,
    const std::vector<std::string>& bodyIds,const std::string& grounded,
    const pose29::Rigid& groundedPose,const std::vector<pose29::Joint>& joints,
    const QMap<QString,QString>& expectedGeometryTokens,
    double startSeconds,double endSeconds,
    bool sourceFrameAlignmentIndependentlyVerified,
    SavedJointPoseAt* callback,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!callback||!sourceFrameAlignmentIndependentlyVerified||bodyIds.size()<2||bodyIds.size()>32||
       expectedGeometryTokens.size()!=int(bodyIds.size())||
       saved.path().isEmpty()||saved.dirty()||
       !std::isfinite(startSeconds)||!std::isfinite(endSeconds)||
       endSeconds<=startSeconds)
        return fail("A clean saved assembly, 2-32 bodies, and a complete trajectory are required.");
    pose29::Replay initial;
    std::string reason;
    if(!pose29::plan(bodyIds,grounded,groundedPose,joints,
                     {startSeconds,endSeconds},&initial,&reason))
        return fail(QString::fromStdString(reason));
    for(const auto& id:bodyIds){
        const QString key=QString::fromStdString(id);
        const Part* part=saved.find(key);
        if(!part||part->shape.IsNull()||part->isSurfaceBody||
           part->geometryToken.isEmpty()||
           expectedGeometryTokens.value(key)!=part->geometryToken)
            return fail("Saved solid geometry token mismatch for component: "+key);
        try{
            if(!BRepCheck_Analyzer(part->shape,true).IsValid())
                return fail("Invalid saved OCCT solid for component: "+key);
        }catch(const Standard_Failure&){return fail("OCCT could not check component: "+key);}
    }
    const auto initialFrames=initial.samples.front().world;
    const auto previousFingerprint=saved.designGeometryFingerprint();
    const auto previousSerial=saved.documentRevisionSerial();
    // Reference to SceneDocument has the same lifetime requirement as the
    // existing exact-motion review. No scene writes occur inside the callback.
    SavedJointPoseAt staged=[&saved,bodyIds,grounded,groundedPose,joints,
                             initialFrames,previousFingerprint,previousSerial,
                             startSeconds,endSeconds](const QString& body,double time,
                                                        gp_Trsf* out,QString* issue){
        const auto failPose=[&](const QString& why){if(issue)*issue=why;return false;};
        if(!out||!std::isfinite(time)||time<startSeconds||time>endSeconds||
           saved.dirty()||saved.documentRevisionSerial()!=previousSerial||
           saved.designGeometryFingerprint()!=previousFingerprint)
            return failPose("Joint path invalidated by a changed document or time.");
        const auto id=body.toStdString();
        if(!initialFrames.contains(id))return failPose("Unknown articulated component.");
        std::vector<double> times={startSeconds,endSeconds};
        std::size_t requestedIndex=time==startSeconds?0:1;
        if(time>startSeconds&&time<endSeconds){
            times.insert(times.begin()+1,time);requestedIndex=1;
        }
        pose29::Replay replay;std::string reason;
        if(!pose29::plan(bodyIds,grounded,groundedPose,joints,times,&replay,&reason))
            return failPose("Joint solve failed: "+QString::fromStdString(reason));
        const auto delta=pose29::compose(replay.samples[requestedIndex].world.at(id),
                                          inverse(initialFrames.at(id)));
        if(!pose29::rigid(delta))return failPose("Non-rigid derived joint pose.");
        try{*out=toOcct(delta);}
        catch(const Standard_Failure&){return failPose("OCCT rejected the computed rigid pose.");}
        if(issue)issue->clear();
        return true;
    };
    *callback=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad
