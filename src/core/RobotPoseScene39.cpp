#include "SceneDocument.h"
#include "RobotPoseIK39.h"

namespace cad {
bool SceneDocument::planIndustrialRobotPose39(const QString& selected,double x,double y,double z,double roll,double pitch,double yaw,
        const QVector<double>& seed,bool commit,QString* report,bool* overlapping,QString* error){
    auto fail=[&](const QString& e){if(error)*error=e;return false;};
    if(!report||!overlapping||seed.size()!=6)return fail("Provide six seed angles and review outputs.");
    for(double v:{roll,pitch,yaw})if(!std::isfinite(v)||std::abs(v)>180)return fail("Orientation offsets must be within +/-180 degrees.");
    robot38::Dimensions d;QString label,rev,issue;if(!industrialRobotRecipe38(selected,&d,&label,&rev,&issue))return fail(issue);
    robot38::Layout plan;std::string why;if(!robot38::make(d,&plan,&why))return fail(QString::fromStdString(why));
    robot38::Angles start{};for(int j=0;j<6;++j)start[j]=seed[j];
    pose29::Rigid pose;pose.t={x,y,z};pose.r=robot39::targetOrientation(roll,pitch,yaw);robot39::PoseIK ik;
    if(!robot39::solve(plan,pose,start,&ik,&why))return fail(QString::fromStdString(why));
    QMap<QString,double> target;QStringList values;
    for(int j=0;j<6;++j){target.insert(parts_[static_cast<qsizetype>(plan.rotor[j])].id,ik.degrees[j]);values<<QString::number(ik.degrees[j],'f',5);}
    QString checked;bool overlap=false;
    if(!reviewAssemblyPoseChecked36(selected,target,commit,&checked,&overlap,&issue,9))return fail(issue);
    *report=QStringLiteral("Full-pose IK: J1-J6 (degrees) %1 | position residual %2 mm | orientation residual %3 deg. 9 discrete joint-space samples from generated home, not a certified path.\n%4").arg(values.join(", ")).arg(ik.positionMm,0,'f',6).arg(ik.orientationDeg,0,'f',6).arg(checked);
    *overlapping=overlap;if(error)error->clear();return true;
}
} // namespace cad
