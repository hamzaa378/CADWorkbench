#include "AssemblyTrajectorySceneAdapter.h"
#include "SceneDocument.h"
#include "AssemblyTrajectoryRisk.h"
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <Standard_Failure.hxx>
#include <QStringList>
#include <set>
#include <vector>
#include <string>
#include <cmath>

namespace cad {
namespace {
std::string utf8(const QString& str){
    const QByteArray bytes=str.toUtf8();
    return std::string(bytes.constData(),static_cast<std::size_t>(bytes.size()));
}
QString csvCell(QString v){
    if(!v.trimmed().isEmpty()&&QStringLiteral("=+-@\t\r\n").contains(v.trimmed().at(0)))
        v.prepend('\'');
    v.replace('"',QStringLiteral("\"\""));
    return QStringLiteral("\"")+v+QStringLiteral("\"");
}
bool collectBox(const SceneDocument& doc,const QString& id,
                proximity::BodyBox* output,QString* error){
    const Part* body=doc.find(id);
    if(!body||body->shape.IsNull()||body->isSurfaceBody){
        if(error)*error=QStringLiteral("Motion body %1 requires a saved solid in both snapshots.").arg(id);
        return false;
    }
    try{
        Bnd_Box box;
        BRepBndLib::Add(body->shape,box,false);
        if(box.IsVoid()){
            if(error)*error=QStringLiteral("Motion body %1 has no usable 3D bounding box.").arg(id);
            return false;
        }
        double x0,y0,z0,x1,y1,z1;
        box.Get(x0,y0,z0,x1,y1,z1);
        proximity::Bounds b{x0,y0,z0,x1,y1,z1};
        if(!proximity::detail::supported(b)){
            if(error)*error=QStringLiteral("Motion body %1 has invalid world bounds.").arg(id);
            return false;
        }
        *output={utf8(id),b};
        return true;
    }catch(const Standard_Failure&){
        if(error)*error=QStringLiteral("OpenCascade could not bound motion body %1.").arg(id);
        return false;
    }
}
}
bool buildSceneStraightLineMotionRiskCsv(const SceneDocument& start,
    const SceneDocument& end,const QStringList& bodyIds,
    const QMap<QString,double>& maxPositionDeviationMm,
    double travelSeconds,double requiredClearanceMm,
    bool pureTranslationConfirmed,QByteArray* csv,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!csv||!pureTranslationConfirmed||start.path().isEmpty()||end.path().isEmpty()||
       start.dirty()||end.dirty()||bodyIds.size()<2||bodyIds.size()>24||
       maxPositionDeviationMm.size()!=bodyIds.size()||
       !std::isfinite(travelSeconds)||travelSeconds<=0||travelSeconds>1e9)
        return fail("Save both scenes and explicitly confirm a pure-translation path for 2-24 bodies.");
    std::set<std::string> unique;
    proximity::MotionPose from,to;
    from.timeSeconds=0;to.timeSeconds=travelSeconds;
    std::vector<proximity::TrajectoryUncertainty> deviations;
    for(const QString& id:bodyIds){
        if(!unique.insert(utf8(id)).second||!maxPositionDeviationMm.contains(id))
            return fail("Duplicate body or missing independent uncertainty.");
        proximity::BodyBox a,b;
        QString reason;
        if(!collectBox(start,id,&a,&reason)||!collectBox(end,id,&b,&reason))
            return fail(reason);
        from.bodies.push_back(std::move(a));to.bodies.push_back(std::move(b));
        deviations.push_back({utf8(id),maxPositionDeviationMm.value(id)});
    }
    proximity::AssemblyTrajectoryRisk risk;
    std::string reason;
    if(!proximity::assessAssemblyTrajectoryRisk({from,to},deviations,
        requiredClearanceMm,{},&risk,&reason))return fail(QString::fromStdString(reason));
    QStringList rows{
        "first_body,second_body,minimum_guaranteed_aabb_gap_mm,time_at_minimum_s,"
        "first_clearance_breach_s,first_possible_aabb_contact_s,below_required_clearance,possible_contact"};
    for(const auto& pair:risk.pairs){
        const auto fmt=[](double x){return x<0?QString():QString::number(x,'g',17);};
        QStringList cols{
            csvCell(QString::fromStdString(pair.first)),csvCell(QString::fromStdString(pair.second)),
            fmt(pair.minimumConservativeGapMm),fmt(pair.timeAtClosestSeconds),
            fmt(pair.earliestClearanceBreachSeconds),fmt(pair.earliestAabbContactSeconds),
            pair.belowRequiredClearance?"TRUE":"FALSE",
            pair.possibleAabbContact?"TRUE":"FALSE"};
        rows<<cols.join(',');
    }
    *csv=(rows.join("\r\n")+"\r\n").toUtf8();
    if(error)error->clear();return true;
}
} // namespace cad
