#pragma once
// External, exact-revision recipe. Does not establish automatic topology recovery
// or in-document history. Geometry always re-evaluated before any new commit.
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <cmath>
#include <utility>
namespace cad::profile60 {
inline QJsonObject encode(const ProfileSolidRequest54& r){
 QJsonArray sections,path,loops;for(const auto& f:r.sections)sections.append(QJsonObject{{"body",f.partId},{"token",f.geometryToken},{"index",f.faceIndex}});for(const auto& e:r.path)path.append(QJsonObject{{"body",e.partId},{"token",e.geometryToken},{"index",e.edgeIndex}});for(const auto& row:r.innerLoopOrder){QJsonArray a;for(int i:row)a.append(i);loops.append(a);}
 return {{"schema","cad-profile-recipe-60-v1"},{"operation",static_cast<int>(r.operation)},{"result",static_cast<int>(r.resultMode)},{"sections",sections},{"path",path},{"loops",loops},{"parameters",QJsonArray{r.x,r.y,r.z,r.axisX,r.axisY,r.axisZ,r.degrees}},{"reverse",r.reverseFirstEdge},{"closed",r.allowClosedPath},{"replace",r.replaceTarget},{"target",r.targetId},{"targetToken",r.targetToken}};
}
inline bool decode(const QJsonObject& obj,ProfileSolidRequest54* out,QString* error=nullptr){
 auto fail=[&](const QString& why){if(error)*error=why;return false;};
 auto integer=[](const QJsonValue& v,int lo,int hi){return v.isDouble()&&std::isfinite(v.toDouble())&&v.toDouble()>=lo&&v.toDouble()<=hi&&std::floor(v.toDouble())==v.toDouble();};
 auto field=[](const QJsonValue& v,bool required){return v.isString()&&v.toString().size()<=128&&(!required||!v.toString().isEmpty());};
 if(!out||obj.size()!=12||obj.value("schema").toString()!="cad-profile-recipe-60-v1"||!integer(obj.value("operation"),0,3)||!integer(obj.value("result"),0,3)||!obj.value("sections").isArray()||!obj.value("path").isArray()||!obj.value("loops").isArray()||!obj.value("parameters").isArray()||!obj.value("reverse").isBool()||!obj.value("closed").isBool()||!obj.value("replace").isBool()||!field(obj.value("target"),false)||!field(obj.value("targetToken"),false))return fail("Invalid profile recipe schema.");
 ProfileSolidRequest54 r;r.operation=static_cast<ProfileOperation54>(obj.value("operation").toInt());r.resultMode=static_cast<ProfileResult54>(obj.value("result").toInt());r.reverseFirstEdge=obj.value("reverse").toBool();r.allowClosedPath=obj.value("closed").toBool();r.replaceTarget=obj.value("replace").toBool();r.targetId=obj.value("target").toString();r.targetToken=obj.value("targetToken").toString();
 const auto sections=obj.value("sections").toArray(),path=obj.value("path").toArray(),loops=obj.value("loops").toArray(),params=obj.value("parameters").toArray();
 if((r.operation==ProfileOperation54::Loft?(sections.size()<2||sections.size()>8):sections.size()!=1)||(r.operation==ProfileOperation54::Sweep?(path.isEmpty()||path.size()>64):!path.isEmpty())||(!loops.isEmpty()&&(r.operation!=ProfileOperation54::Loft||loops.size()!=sections.size()))||params.size()!=7||(r.resultMode==ProfileResult54::NewBody?(!r.targetId.isEmpty()||!r.targetToken.isEmpty()||r.replaceTarget):(r.targetId.isEmpty()||r.targetToken.isEmpty())))return fail("Invalid profile recipe cardinality or result target.");
 auto ref=[&](const QJsonValue& val){const auto o=val.toObject();return o.size()==3&&field(o.value("body"),true)&&field(o.value("token"),true)&&integer(o.value("index"),1,10000000);};
 QSet<QString> seen;for(const auto& val:sections){if(!ref(val))return fail("Invalid section reference.");const auto o=val.toObject();const auto id=o.value("body").toString(),token=o.value("token").toString();const int index=o.value("index").toInt();const auto key=id+QChar(0x1f)+QString::number(index);if(seen.contains(key))return fail("Duplicate section reference.");seen.insert(key);r.sections.append({id,token,index});}
 seen.clear();for(const auto& val:path){if(!ref(val))return fail("Invalid path reference.");const auto o=val.toObject();const auto id=o.value("body").toString(),token=o.value("token").toString();const int index=o.value("index").toInt();const auto key=id+QChar(0x1f)+QString::number(index);if(seen.contains(key))return fail("Duplicate path reference.");seen.insert(key);r.path.append({id,token,index});}
 for(const auto& val:loops){if(!val.isArray()||val.toArray().size()>8)return fail("Invalid inner-loop order.");const auto a=val.toArray();QVector<int> row;QSet<int> used;for(const auto& v:a){if(!integer(v,1,static_cast<int>(a.size()))||used.contains(v.toInt()))return fail("Invalid inner-loop permutation.");used.insert(v.toInt());row.append(v.toInt());}r.innerLoopOrder.append(row);}
 for(const auto& v:params)if(!v.isDouble()||!std::isfinite(v.toDouble())||std::abs(v.toDouble())>1e6)return fail("Invalid recipe parameters.");r.x=params[0].toDouble();r.y=params[1].toDouble();r.z=params[2].toDouble();r.axisX=params[3].toDouble();r.axisY=params[4].toDouble();r.axisZ=params[5].toDouble();r.degrees=params[6].toDouble();*out=std::move(r);if(error)error->clear();return true;
}
}
