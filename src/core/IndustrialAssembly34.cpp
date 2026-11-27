#include "SceneDocument.h"
#include "RobotArmLayout34.h"
#include "JointKeyframeRateAudit.h"
#include <QSet>
#include <algorithm>
#include <cmath>
namespace cad {
bool SceneDocument::createRobotArm34(const robot34::Dimensions& dimensions,QString* error){
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!parts_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())
        return fail("Start an empty design before creating the robotic arm starter.");
    robot34::Layout layout;std::string why;
    if(!robot34::make(dimensions,&layout,&why))return fail(QString::fromStdString(why));
    SceneDocument staged;QStringList ids;QString issue;
    for(std::size_t i=0;i<layout.bodies.size();++i){
        const auto& b=layout.bodies[i];const auto name=QString::fromStdString(b.name);
        if(i==7){ // A second occurrence of the actual shared jaw definition.
            if(!staged.insertComponentOccurrence(ids[6],b.origin.x,b.origin.y,b.origin.z,&issue))return fail(issue);
        }else{
            QVector<double> size;for(double value:b.size)size.append(value);
            if(!staged.addPrimitive(b.cylinder?Primitive::Cylinder:Primitive::Box,size,&issue))return fail(issue);
            const auto id=staged.parts().last().id;
            if(!staged.makeComponent(id,i==6?QStringLiteral("Gripper jaw"):name,&issue)||
               !staged.translate(id,b.origin.x,b.origin.y,b.origin.z,&issue))return fail(issue);
        }
        const auto id=staged.parts().last().id;
        if(!staged.rename(id,name,&issue)||
           !staged.setPartMetadata(id,QString::fromStdString(b.number),
              i>=6?QStringLiteral("Concept gripper jaw"):QStringLiteral("Concept %1").arg(name),
              "A",QStringLiteral("Robot arm/")+QString::fromStdString(b.group),&issue))return fail(issue);
        // Visual grouping only; no material properties are implied.
        const QString color=i<2?"#697783":i==2?"#437d91":i<5?"#d59a45":"#7897ae";
        if(!staged.setColor(id,color,&issue))return fail(issue);
        ids.append(id);
    }
    QMap<QString,QVector<JointMotionKeyframe>> tracks;
    using T=pose29::JointType;
    for(const auto& l:layout.links){
        const auto& parent=ids[static_cast<qsizetype>(l.parent)];
        const auto& child=ids[static_cast<qsizetype>(l.child)];
        bool ok=false;
        if(l.type==T::Fixed)ok=staged.addRigidJoint(parent,child,&issue);
        else if(l.type==T::Revolute)ok=staged.addRevoluteJoint(parent,child,l.pivot.x,l.pivot.y,l.pivot.z,l.axis.x,l.axis.y,l.axis.z,l.low,l.high,&issue);
        else ok=staged.addPrismaticJoint(parent,child,l.axis.x,l.axis.y,l.axis.z,l.low,l.high,&issue);
        if(!ok)return fail(issue);
        if(l.type!=T::Fixed)tracks.insert(child,QVector<JointMotionKeyframe>{{0,0},{2,l.work},{4,0}});
    }
    if(!staged.setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);
    checkpoint();parts_=std::move(staged.parts_);if(error)error->clear();return true;
}

bool SceneDocument::assemblyPoseScope34(const QString& selected,QStringList* ids,QString* error) const {
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!ids||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Use the dedicated live mate/mechanism editor for scenes containing live networks.");
    const Part* root=find(selected);QSet<QString> seen;
    if(!root||root->componentDefinitionId.isEmpty())return fail("Select a component occurrence in the intended assembly.");
    while(!root->assemblyJointParentBodyId.isEmpty()){
        if(seen.contains(root->id))return fail("Assembly joint cycle.");
        seen.insert(root->id);root=find(root->assemblyJointParentBodyId);
        if(!root||root->componentDefinitionId.isEmpty())return fail("Missing assembly parent.");
    }
    QStringList all{root->id}, movable;
    for(qsizetype i=0;i<all.size();++i){
        for(const auto& p:parts_)if(p.assemblyJointParentBodyId==all[i]){
            if(all.contains(p.id)||p.componentDefinitionId.isEmpty())return fail("Invalid assembly hierarchy.");
            if(p.assemblyJointType=="Revolute"||p.assemblyJointType=="Prismatic")movable.append(p.id);
            else if(p.assemblyJointType!="Rigid")return fail("Unsupported joint type.");
            all.append(p.id);
            if(all.size()>128||movable.size()>64)return fail("Pose workspace supports up to 128 bodies and 64 movable joints.");
        }
    }
    if(movable.isEmpty())return fail("This assembly has no movable joints.");
    *ids=std::move(movable);if(error)error->clear();return true;
}

bool SceneDocument::sampleAssemblyTracks34(const QString& selected,double timeSeconds,
    QMap<QString,double>* targets,QString* error) const {
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!targets||!std::isfinite(timeSeconds)||timeSeconds<0||timeSeconds>3600)return fail("Provide a finite motion sample time from 0 to 3600 seconds.");
    QStringList ids;QString issue;if(!assemblyPoseScope34(selected,&ids,&issue))return fail(issue);
    QMap<QString,double> candidate;
    for(const auto& id:ids){
        const auto* part=find(id);const bool rev=part->assemblyJointType=="Revolute";
        const auto& keys=part->jointMotionKeyframes;std::vector<motion::RateKeyframe> frames;
        for(const auto& k:keys)frames.push_back({k.timeSeconds,k.value});
        motion::RateAudit audit;std::string why;
        if(!motion::auditKeyframeRates(frames,rev?part->jointMinimumDegrees:part->jointMinimumMm,
           rev?part->jointMaximumDegrees:part->jointMaximumMm,&audit,&why))
            return fail(QStringLiteral("%1: %2").arg(part->name,QString::fromStdString(why)));
        if(timeSeconds<keys.first().timeSeconds||timeSeconds>keys.last().timeSeconds)
            return fail(QStringLiteral("The saved track for %1 does not cover this time. No extrapolation.").arg(part->name));
        double value=keys.first().value;
        for(qsizetype i=1;i<keys.size();++i)if(timeSeconds<=keys[i].timeSeconds){
            const auto& a=keys[i-1];const auto& b=keys[i];
            value=a.value+(b.value-a.value)*(timeSeconds-a.timeSeconds)/(b.timeSeconds-a.timeSeconds);break;
        }
        candidate.insert(id,value);
    }
    *targets=std::move(candidate);if(error)error->clear();return true;
}

bool SceneDocument::reviewAssemblyPose34(const QString& selected,const QMap<QString,double>& targets,
    bool commit,QString* report,QString* error){
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    QStringList ids;QString issue;
    if(!report)return fail("Missing pose review output.");
    if(!assemblyPoseScope34(selected,&ids,&issue))return fail(issue);
    if(targets.size()!=ids.size())return fail("Provide one target per movable joint in the selected assembly.");
    for(const auto& id:ids)if(!targets.contains(id)||!std::isfinite(targets.value(id)))return fail("Missing or invalid target coordinate.");
    // The legacy tree solver rigidly moves B-reps, not editable feature frames.
    // Fail closed if this pose would move history-bearing geometry or leave an
    // external associative feature stale. A stationary base may retain history.
    QStringList moving;
    for(const auto& id:ids){const auto* p=find(id);
        const double current=p->assemblyJointType=="Revolute"?p->jointAngleDegrees:p->jointTranslationMm;
        if(targets.value(id)!=current&&!moving.contains(id))moving.append(id);
    }
    for(qsizetype i=0;i<moving.size();++i)for(const auto& p:parts_)
        if(p.assemblyJointParentBodyId==moving[i]&&!moving.contains(p.id))moving.append(p.id);
    for(const auto& id:moving){
        const auto* p=find(id);
        if(p->hasParametricDefinition||p->hasConstrainedPolygonDefinition||p->hasShapeFeatureTree||p->hasInterleavedHistory||
           p->hasFoldedSheetMetalDefinition||p->hasLinkedBoolean||p->hasLinkedSketchExtrusion||p->hasInPlaceSketchFeature||
           !p->linkedFoldedFlatSourceId.isEmpty())return fail(QStringLiteral("%1 has editable/linked geometry. This pose workspace currently supports rigid occurrence geometry only.").arg(p->name));
        QStringList impacts;if(!linkedBodyImpact(id,&impacts,&issue))return fail(issue);
        for(const auto& dependent:impacts)if(dependent!=id)return fail(QStringLiteral("%1 has linked dependents; moving it requires a dedicated associative rebuild workflow.").arg(p->name));
    }
    SceneDocument staged;staged.parts_=parts_;
    if(!staged.solveAssemblyPose(targets,&issue))return fail(issue);
    QStringList notes{QStringLiteral("Nominal pose only: no collision, load or manufacturing approval.")};
    bool changed=false;
    for(const auto& id:ids){
        const auto* before=find(id);const auto* after=staged.find(id);
        changed=changed||before->jointAngleDegrees!=after->jointAngleDegrees||before->jointTranslationMm!=after->jointTranslationMm;
        notes<<QStringLiteral("%1: %2 %3; occurrence origin (%4, %5, %6) mm")
            .arg(after->name).arg(targets.value(id),0,'g',10).arg(after->assemblyJointType=="Revolute"?"deg":"mm")
            .arg(after->placementX,0,'f',3).arg(after->placementY,0,'f',3).arg(after->placementZ,0,'f',3);
    }
    if(commit&&changed){checkpoint();parts_=std::move(staged.parts_);}
    *report=notes.join('\n');if(error)error->clear();return true;
}
} // namespace cad
