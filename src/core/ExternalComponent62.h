#pragma once
#include "SceneDocument.h"
#include "ComponentRevision62.h"
#include "ModelPackage53.h"
#include <QJsonArray>
#include <QMap>
namespace cad::external62 {
inline QString family(const package53::Metadata& m){return QString::fromLatin1(package53::hash(QJsonDocument(QJsonArray{m.name,m.author}).toJson(QJsonDocument::Compact)));}
inline QString digest(const QByteArray& bytes){return QString::fromLatin1(package53::hash(bytes));}
inline QJsonObject record(const Part& p,const QString& f,const QString& d,const QString& version){return {{"schema",1},{"owner",p.id},{"definition",p.componentDefinitionId},{"family",f},{"digest",d},{"version",version},{"token",p.geometryToken}};}
inline bool decode(const Part& p,revision62::Binding* out,QString* error){
    const auto r=p.externalComponent62;
    auto fail=[&]{return package53::fail(error,"Malformed external component binding: "+p.name);};
    if(r.size()!=7||r.value("schema").toDouble(-1)!=1||p.isSurfaceBody||p.componentDefinitionId.isEmpty()||p.occurrenceId.isEmpty())return fail();
    for(const auto* key:{"owner","definition","family","digest","version","token"})if(!r.value(key).isString())return fail();
    revision62::Binding b{r.value("owner").toString().toStdString(),r.value("definition").toString().toStdString(),r.value("family").toString().toStdString(),r.value("digest").toString().toStdString(),r.value("version").toString().toStdString()};
    if(!revision62::valid(b)||r.value("owner").toString()!=p.id||r.value("definition").toString()!=p.componentDefinitionId||!package53::field(r.value("version").toString(),40,true)||!package53::field(r.value("token").toString(),64,true))return fail();
    if(out)*out=std::move(b);return true;
}
// A stale token is intentionally retained. Re-adoption requires the original
// exact package and a geometric comparison; it is not a currentness claim.
inline bool validate(const QVector<Part>& parts,QString* error){
    QMap<QString,std::vector<revision62::Binding>> groups;
    QMap<QString,QString> families;
    for(const auto& p:parts)if(!p.externalComponent62.isEmpty()){
        revision62::Binding b;if(!decode(p,&b,error))return false;
        const auto f=QString::fromStdString(b.family);
        if(families.contains(f)&&families.value(f)!=p.componentDefinitionId)return package53::fail(error,"External model family has multiple local definitions.");
        families.insert(f,p.componentDefinitionId);groups[p.componentDefinitionId].push_back(std::move(b));
    }
    for(const auto& p:parts)if(groups.contains(p.componentDefinitionId)&&p.externalComponent62.isEmpty())return package53::fail(error,"External component definition contains an unbound occurrence: "+p.name);
    for(auto it=groups.cbegin();it!=groups.cend();++it)if(!revision62::inventory(it.value()))return package53::fail(error,"Inconsistent external component revision inventory.");
    return true;
}
}
