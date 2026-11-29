#include "SceneDocument.h"
#include "RobotPoseIK39.h"
#include "RobotTrajectory74.h"

namespace cad {
bool SceneDocument::planIndustrialRobotPose39(const QString& selected,double x,double y,double z,double roll,double pitch,double yaw,
        const QVector<double>& seed,bool commit,QString* report,bool* overlapping,QString* error,int sampleCount){
    auto fail=[&](const QString& e){if(error)*error=e;return false;};
    if(!report||!overlapping||seed.size()!=6||sampleCount<9||sampleCount>33)return fail("Provide six seed angles, review outputs and 9–33 samples.");
    for(double v:{roll,pitch,yaw})if(!std::isfinite(v)||std::abs(v)>180)return fail("Orientation offsets must be within +/-180 degrees.");
    robot38::Dimensions d;QString label,rev,issue;if(!industrialRobotRecipe38(selected,&d,&label,&rev,&issue))return fail(issue);
    robot38::Layout plan;std::string why;if(!robot38::make(d,&plan,&why))return fail(QString::fromStdString(why));
    robot38::Angles start{};for(int j=0;j<6;++j)start[j]=seed[j];
    pose29::Rigid pose;pose.t={x,y,z};pose.r=robot39::targetOrientation(roll,pitch,yaw);robot39::PoseIK ik;
    if(!robot39::solve(plan,pose,start,&ik,&why))return fail(QString::fromStdString(why));
    QMap<QString,double> target;QStringList values;
    for(int j=0;j<6;++j){target.insert(parts_[static_cast<qsizetype>(plan.rotor[j])].id,ik.degrees[j]);values<<QString::number(ik.degrees[j],'f',5);}
    QString checked;bool overlap=false;
    if(!reviewAssemblyPoseChecked36(selected,target,commit,&checked,&overlap,&issue,sampleCount))return fail(issue);
    *report=QStringLiteral("Full-pose IK: J1-J6 (degrees) %1 | position residual %2 mm | orientation residual %3 deg. %4 discrete joint-space samples from generated home, not a certified path.\n%5").arg(values.join(", ")).arg(ik.positionMm,0,'f',6).arg(ik.orientationDeg,0,'f',6).arg(sampleCount).arg(checked);
    *overlapping=overlap;if(error)error->clear();return true;
}
bool SceneDocument::planRobotTrajectory74(const QString& selected,const QVector<QVector<double>>& waypoints,int samples,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& e){if(error)*error=e;return false;};
    if(!report||hasMotionLinks64()||waypoints.size()>6)return fail("Use an isolated generated-home robot without saved transmission links.");
    std::vector<trajectory74::Waypoint> points;
    for(const auto& row:waypoints){if(row.size()!=7)return fail("Each waypoint needs time, XYZ and RPY.");trajectory74::Waypoint p{};for(int j=0;j<7;++j)p[j]=row[j];points.push_back(p);}
    if(!trajectory74::valid(points,samples))return fail("Use 1–6 strictly increasing waypoints, within 0–3600 s, XYZ ±2000 mm, RPY ±180 degrees and 9–17 samples per segment.");
    robot38::Dimensions d;QString label,revision,issue;if(!industrialRobotRecipe38(selected,&d,&label,&revision,&issue))return fail(issue);
    robot38::Layout plan;std::string why;if(!robot38::make(d,&plan,&why))return fail(QString::fromStdString(why));
    SceneDocument staged;staged.parts_=parts_;robot38::Angles seed{};QMap<QString,QVector<JointMotionKeyframe>> tracks;
    for(int j=0;j<6;++j){const auto& body=parts_[static_cast<qsizetype>(plan.rotor[j])];tracks[body.id].append({0,body.jointAngleDegrees});seed[j]=body.jointAngleDegrees;}
    QStringList evidence;
    for(const auto& p:points){pose29::Rigid pose;pose.t={p[1],p[2],p[3]};pose.r=robot39::targetOrientation(p[4],p[5],p[6]);robot39::PoseIK ik;
        if(!robot39::solve(plan,pose,seed,&ik,&why))return fail(QString("Waypoint %1 s: %2").arg(p[0]).arg(QString::fromStdString(why)));
        QMap<QString,double> target;for(int j=0;j<6;++j){const auto id=parts_[static_cast<qsizetype>(plan.rotor[j])].id;target[id]=ik.degrees[j];tracks[id].append({p[0],ik.degrees[j]});}
        bool overlap=false;QString detail;
        if(!staged.reviewAssemblyPoseChecked36(selected,target,true,&detail,&overlap,&issue,samples)||overlap)return fail(QString("Waypoint %1 s rejected: %2").arg(p[0]).arg(issue));
        evidence<<QString("Waypoint %1 s: residual %2 mm / %3 deg; %4 sampled poses accepted.").arg(p[0]).arg(ik.positionMm).arg(ik.orientationDeg).arg(samples);seed=ik.degrees;
    }
    QString rates;if(!previewJointMotionKeyframesBatch(tracks,&rates,&issue))return fail(issue);
    const auto result=evidence.join('\n')+QStringLiteral("\nAll six tracks will replace the generated motion tracks in one undo. Current geometry remains at home. Linear joint-space interpolation, not Cartesian path control, speed certification or continuous collision proof. The generated revision receipt becomes stale; undo before dimensional regeneration.\n")+rates;
    if(commit&&!setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);
    *report=result;if(error)error->clear();return true;
}
} // namespace cad
