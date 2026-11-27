#include "ArticulatedMotionSceneAdapter.h"
#include "ArticulatedMotionSafetyGate.h"
#include "SceneDocument.h"
#include <BRepBndLib.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <Bnd_Box.hxx>
#include <Standard_Failure.hxx>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cmath>
#include <set>

namespace cad {
namespace {
std::string toUtf8(const QString& s){const auto b=s.toUtf8();return {b.constData(),std::size_t(b.size())};}
bool exactEndpointInterference(const TopoDS_Shape& a,const TopoDS_Shape& b,
    double* distanceMm,double* overlapMm3){
    if(a.IsNull()||b.IsNull())return false;
    try{
        BRepExtrema_DistShapeShape proximity(a,b);
        proximity.Perform();
        if(!proximity.IsDone())return false;
        BRepAlgoAPI_Common common(a,b);
        common.Build();
        if(!common.IsDone())return false;
        GProp_GProps mass;
        if(!common.Shape().IsNull())BRepGProp::VolumeProperties(common.Shape(),mass);
        *distanceMm=proximity.Value();
        *overlapMm3=mass.Mass();
        return std::isfinite(*distanceMm)&&*distanceMm>=0&&
               std::isfinite(*overlapMm3)&&*overlapMm3>=-1e-8;
    }catch(const Standard_Failure&){return false;}
}
bool centerRadius(const Part& part,std::array<double,3>* center,double* radius){
    if(part.shape.IsNull()||part.isSurfaceBody)return false;
    try{
        Bnd_Box box;BRepBndLib::Add(part.shape,box,false);
        if(box.IsVoid())return false;
        double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);
        *center={(x0+x1)/2,(y0+y1)/2,(z0+z1)/2};
        *radius=0.5*std::hypot(x1-x0,y1-y0,z1-z0);
        return std::isfinite(*radius)&&*radius>=0&&
               std::all_of(center->begin(),center->end(),[](double n){return std::isfinite(n);});
    }catch(const Standard_Failure&){return false;}
}
}
bool buildSavedArticulatedMotionReview(
    const SceneDocument& start,const SceneDocument& end,
    const QStringList& bodyIds,
    const QMap<QString,double>& certifiedBodyRadiusMm,
    const QMap<QString,double>& maxPositionErrorMm,
    const QMap<QString,double>& maxRootSpeedMmPerSecond,
    const QMap<QString,double>& jointSpeedDegreesOrMmPerSecond,
    const QMap<QString,double>& certifiedJointReachMm,
    double travelSeconds,double requiredClearanceMm,
    bool boundAssumptionsIndependentlyConfirmed,
    QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson||!boundAssumptionsIndependentlyConfirmed||start.path().isEmpty()||
       end.path().isEmpty()||start.dirty()||end.dirty()||
       bodyIds.size()<2||bodyIds.size()>32||
       !std::isfinite(travelSeconds)||travelSeconds<=0||travelSeconds>1e8||
       certifiedBodyRadiusMm.size()!=bodyIds.size()||
       maxPositionErrorMm.size()!=bodyIds.size()||
       maxRootSpeedMmPerSecond.size()!=bodyIds.size())
        return fail("Save both scenes, provide certified body envelopes and confirm authored motion bounds.");
    proximity::ArticulatedInterval interval;interval.endSeconds=travelSeconds;
    std::map<std::string,proximity::JointSpeedBound> drives;
    std::set<std::string> seen;
    for(const QString& id:bodyIds){
        if(!seen.insert(toUtf8(id)).second||!certifiedBodyRadiusMm.contains(id)||
           !maxPositionErrorMm.contains(id)||!maxRootSpeedMmPerSecond.contains(id))
            return fail("Body identity or independent bounds missing.");
        const auto* before=start.find(id);const auto* after=end.find(id);
        if(!before||!after)return fail("Missing joint-driven body in saved motion snapshots.");
        proximity::ArticulatedBodyBound body;
        body.id=toUtf8(id);
        double initialRadius=0,finalRadius=0;
        if(!centerRadius(*before,&body.centerStartMm,&initialRadius)||
           !centerRadius(*after,&body.centerEndMm,&finalRadius))
            return fail("OpenCascade could not bound the saved rigid bodies.");
        body.boundingRadiusMm=certifiedBodyRadiusMm.value(id);
        body.maximumCenterDeviationMm=maxPositionErrorMm.value(id);
        body.maximumRootSpeedMmPerS=maxRootSpeedMmPerSecond.value(id);
        if(!std::isfinite(body.boundingRadiusMm)||
           body.boundingRadiusMm<std::max(initialRadius,finalRadius)-1e-7)
            return fail("Certified intermediate motion radius is smaller than saved geometry.");
        const Part* cursor=after;
        std::set<QString> ancestry;
        while(cursor&&!cursor->assemblyJointType.isEmpty()){
            if(!ancestry.insert(cursor->id).second||ancestry.size()>32)
                return fail("Assembly joint parent cycle or chain limit exceeded.");
            const Part* initial=start.find(cursor->id);
            if(!initial||initial->assemblyJointType!=cursor->assemblyJointType||
               initial->assemblyJointParentBodyId!=cursor->assemblyJointParentBodyId)
                return fail("Joint hierarchy was edited between motion snapshots.");
            if(cursor->assemblyJointType==QStringLiteral("Revolute")||
               cursor->assemblyJointType==QStringLiteral("Prismatic")){
                const QString jointId=cursor->id;
                if(!jointSpeedDegreesOrMmPerSecond.contains(jointId)||
                   !certifiedJointReachMm.contains(jointId))
                    return fail("Missing independently authored joint speed or reach envelope.");
                const auto kind=cursor->assemblyJointType==QStringLiteral("Revolute")?
                    proximity::DriveKind::Revolute:proximity::DriveKind::Prismatic;
                double speed=jointSpeedDegreesOrMmPerSecond.value(jointId);
                const double displacement=kind==proximity::DriveKind::Revolute?
                    std::abs(cursor->jointAngleDegrees-initial->jointAngleDegrees):
                    std::abs(cursor->jointTranslationMm-initial->jointTranslationMm);
                // Also validate intermediate authored drive keyframes, since a
                // short fast motion can otherwise hide between two endpoints.
                double requiredSpeed=displacement/travelSeconds;
                for(int k=1;k<cursor->jointMotionKeyframes.size();++k){
                    const auto& a=cursor->jointMotionKeyframes[k-1];
                    const auto& b=cursor->jointMotionKeyframes[k];
                    if(!std::isfinite(a.timeSeconds)||!std::isfinite(b.timeSeconds)||
                       !std::isfinite(a.value)||!std::isfinite(b.value)||
                       b.timeSeconds<=a.timeSeconds)
                        return fail("Invalid authored joint drive keyframes.");
                    requiredSpeed=std::max(requiredSpeed,
                        std::abs(b.value-a.value)/(b.timeSeconds-a.timeSeconds));
                }
                if(!std::isfinite(speed)||speed<requiredSpeed-1e-8)
                    return fail("Joint motion exceeds its authored maximum speed.");
                if(kind==proximity::DriveKind::Revolute)speed*=3.14159265358979323846/180.;
                const proximity::JointSpeedBound item{toUtf8(jointId),kind,
                    speed,certifiedJointReachMm.value(jointId)};
                if(!drives.emplace(item.id,item).second&&
                   (drives.at(item.id).maximumSpeedPerSecond!=item.maximumSpeedPerSecond||
                    drives.at(item.id).maximumReachMm!=item.maximumReachMm))
                    return fail("Inconsistent maximum speed/reach for common joint.");
                body.influencingJointIds.push_back(item.id);
            }else if(cursor->assemblyJointType!=QStringLiteral("Rigid"))
                return fail("Unsupported assembly joint type.");
            cursor=end.find(cursor->assemblyJointParentBodyId);
            if(!cursor)return fail("Missing saved assembly joint parent body.");
        }
        interval.bodies.push_back(std::move(body));
    }
    std::vector<proximity::JointSpeedBound> bounds;
    for(const auto& [id,item]:drives)bounds.push_back(item);
    proximity::ArticulatedMotionSafetyReport findings;
    std::string reason;
    if(!proximity::assessArticulatedMotionSafety({interval},bounds,
        requiredClearanceMm,&findings,&reason))return fail(QString::fromStdString(reason));
    QJsonObject report;
    report.insert("schema","cad-s22-articulated-broadphase-v1");
    report.insert("status",findings.broadPhaseClear?
        "CONSERVATIVE_BROADPHASE_CLEAR":"EXACT_CONTACT_REVIEW_REQUIRED");
    report.insert("exact_occt_collision_verified",false);
    report.insert("exact_occt_endpoint_checks_on_flagged_pairs",true);
    report.insert("paths_require_authored_joint_speed_reach",true);
    report.insert("unresolved_pairs",int(findings.flaggedPairs));
    QJsonArray pairs;
    for(const auto& x:findings.findings){
        QJsonObject row;row.insert("first",QString::fromStdString(x.first));
        row.insert("second",QString::fromStdString(x.second));
        row.insert("conservative_lower_gap_mm",x.conservativeGapLowerBoundMm);
        row.insert("narrow_phase_required",x.requiresExactNarrowPhase);
        if(x.requiresExactNarrowPhase){
            const QString first=QString::fromStdString(x.first);
            const QString second=QString::fromStdString(x.second);
            const Part* a0=start.find(first);const Part* b0=start.find(second);
            const Part* a1=end.find(first);const Part* b1=end.find(second);
            if(!a0||!b0||!a1||!b1)
                return fail("Narrow-phase saved part identity disappeared.");
            double d0=0,v0=0,d1=0,v1=0;
            if(!exactEndpointInterference(a0->shape,b0->shape,&d0,&v0)||
               !exactEndpointInterference(a1->shape,b1->shape,&d1,&v1))
                return fail("OpenCascade endpoint narrow-phase examination failed.");
            row.insert("exact_endpoint_start_gap_mm",d0);
            row.insert("exact_endpoint_end_gap_mm",d1);
            row.insert("exact_endpoint_start_overlap_mm3",std::max(0.,v0));
            row.insert("exact_endpoint_end_overlap_mm3",std::max(0.,v1));
            row.insert("intermediate_contact_still_requires_review",true);
        }
        pairs.append(row);
    }
    report.insert("pairs",pairs);
    *reportJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
} // namespace cad
