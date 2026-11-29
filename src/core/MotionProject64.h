#pragma once
// Persisted, reviewed relationship definitions; not an always-active constraint solver.
#include "SceneDocument.h"
#include "MotionRelations49.h"
#include "EngineeringReuse52.h"
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>
namespace cad::motion64 {
inline QJsonArray inventory(const QVector<Part>& parts){
    QMap<QString,QJsonObject> ordered;
    for(const auto& p:parts){const bool rotary=p.assemblyJointType=="Revolute";
        if(!rotary&&p.assemblyJointType!="Prismatic")continue;
        ordered.insert(p.id,QJsonObject{{"id",p.id},{"occurrence",p.occurrenceId},{"parent",p.assemblyJointParentBodyId},{"type",p.assemblyJointType},{"minimum",rotary?p.jointMinimumDegrees:p.jointMinimumMm},{"maximum",rotary?p.jointMaximumDegrees:p.jointMaximumMm}});
    }QJsonArray result;for(const auto& row:ordered)result.append(row);return result;
}
inline bool decode(const QJsonObject& obj,QVector<SceneDocument::TrackRatio47>* output,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!output||obj.size()!=3||obj.value("schema").toString()!="cad-project-motion-64-v1"||!obj.value("inventory").isArray()||!obj.value("links").isArray())return fail("Invalid saved motion definition schema.");
    const auto rows=obj.value("inventory").toArray(),links=obj.value("links").toArray();
    if(rows.size()<2||rows.size()>128||links.isEmpty()||links.size()>=rows.size())return fail("Invalid saved motion inventory size.");
    std::vector<relations49::Joint> joints;std::vector<relations49::Link> graph;QVector<SceneDocument::TrackRatio47> parsed;
    auto identity=[](const QJsonValue& v){return v.isString()&&!v.toString().isEmpty()&&v.toString().size()<=128;};
    for(const auto& row:rows){const auto j=row.toObject();const auto lo=j.value("minimum"),hi=j.value("maximum");const auto type=j.value("type").toString();
        if(j.size()!=6||!identity(j.value("id"))||!identity(j.value("occurrence"))||!identity(j.value("parent"))||(type!="Revolute"&&type!="Prismatic")||!lo.isDouble()||!hi.isDouble()||!std::isfinite(lo.toDouble())||!std::isfinite(hi.toDouble())||lo.toDouble()>=hi.toDouble())return fail("Invalid saved joint identity or bounds.");
        joints.push_back({j.value("id").toString().toStdString(),std::clamp(0.0,lo.toDouble(),hi.toDouble()),lo.toDouble(),hi.toDouble()});}
    for(const auto& row:links){const auto l=row.toObject();const auto a=l.value("leader_anchor"),b=l.value("follower_anchor"),r=l.value("ratio");if((l.size()!=5&&l.size()!=6)||!identity(l.value("leader"))||!identity(l.value("follower"))||!a.isDouble()||!b.isDouble()||!r.isDouble())return fail("Invalid saved motion link.");
        const auto leader=l.value("leader").toString(),follower=l.value("follower").toString();graph.push_back({leader.toStdString(),follower.toStdString(),{a.toDouble(),b.toDouble(),r.toDouble()}});QJsonObject nominal;
        if(l.size()==6){const auto raw=l.value("nominal_geometry_74");if(!raw.isObject())return fail("Invalid nominal geometry record.");nominal=raw.toObject();const auto kind=nominal.value("kind").toString();
            const auto n=nominal.value("teeth"),m=nominal.value("module"),t=nominal.value("tolerance");
            auto teeth=[](const QJsonValue& v){return v.isDouble()&&std::isfinite(v.toDouble())&&v.toDouble()>=8&&v.toDouble()<=1000&&v.toDouble()==v.toInt();};
            if(!teeth(n)||!m.isDouble()||!t.isDouble()||!std::isfinite(m.toDouble())||m.toDouble()<=0||m.toDouble()>1000||!std::isfinite(t.toDouble())||t.toDouble()<0||t.toDouble()>m.toDouble()/4||nominal.size()!=5)return fail("Invalid nominal transmission parameters.");
            if(kind=="external_gear"){if(!teeth(nominal.value("follower_teeth")))return fail("Invalid follower teeth.");}
            else if(kind=="rack_pinion"){const auto point=nominal.value("pitch_point").toArray();if(point.size()!=3)return fail("Invalid rack pitch point.");for(const auto& v:point)if(!v.isDouble()||!std::isfinite(v.toDouble())||std::abs(v.toDouble())>1e9)return fail("Invalid rack pitch point.");}
            else return fail("Unknown nominal transmission type.");}
        parsed.append({leader,follower,r.toDouble(),true,a.toDouble(),b.toDouble(),nominal});}
    std::map<std::string,reuse52::Range> ranges;std::string why;if(!reuse52::rootRanges(joints,graph,&ranges,&why))return fail(QString::fromStdString(why));
    *output=std::move(parsed);if(error)error->clear();return true;
}
inline QJsonObject encode(const QVector<Part>& parts,const QVector<SceneDocument::TrackRatio47>& links){QJsonArray rows;for(const auto& l:links){QJsonObject row{{"leader",l.leader},{"follower",l.follower},{"ratio",l.ratio},{"leader_anchor",l.leaderAnchor},{"follower_anchor",l.followerAnchor}};if(!l.nominalGeometry74.isEmpty())row.insert("nominal_geometry_74",l.nominalGeometry74);rows.append(row);}return {{"schema","cad-project-motion-64-v1"},{"inventory",inventory(parts)},{"links",rows}};}
}
