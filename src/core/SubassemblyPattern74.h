#pragma once
// Explicit refresh receipts for local rigid subassembly trees. Not a live joint network.
#include "SceneDocument.h"
#include "SubassemblyLayout76.h"
#include <QJsonArray>
#include <QSet>
#include <cmath>
namespace cad::subpattern74 {
struct Receipt {QString root,member,parent,definition,sourceToken,outputToken;int ordinal=0,count=0;QVector<double> step;};
inline bool validLayout(int count,const QVector<double>& step){
    return subassembly76::valid(count,std::vector<double>(step.cbegin(),step.cend()));
}
inline QJsonObject encode(const Receipt& r){QJsonArray step;for(double v:r.step)step.append(v);return {{"root",r.root},{"member",r.member},{"parent",r.parent},{"definition",r.definition},{"source_token",r.sourceToken},{"output_token",r.outputToken},{"ordinal",r.ordinal},{"count",r.count},{"step",step}};}
inline bool decode(const QJsonObject& o,const QString& owner,Receipt* out){
    if(!out||o.size()!=9)return false;Receipt r;
    auto str=[&](const char* k,QString& v,bool empty=false){const auto x=o.value(QLatin1String(k));if(!x.isString())return false;v=x.toString();return v.size()<=64&&(empty||!v.isEmpty());};
    if(!str("root",r.root)||!str("member",r.member)||!str("parent",r.parent,true)||!str("definition",r.definition)||!str("source_token",r.sourceToken)||!str("output_token",r.outputToken)||owner==r.member||owner==r.root||(r.member==r.root)!=r.parent.isEmpty()||r.parent==r.member)return false;
    const auto index=o.value("ordinal"),count=o.value("count"),step=o.value("step");if(!index.isDouble()||!count.isDouble()||!step.isArray())return false;
    r.ordinal=index.toInt(-1);r.count=count.toInt(-1);if(index.toDouble()!=r.ordinal||count.toDouble()!=r.count||r.ordinal<1||r.ordinal>=r.count)return false;
    for(const auto& v:step.toArray()){if(!v.isDouble())return false;r.step<<v.toDouble();}if(!validLayout(r.count,r.step))return false;*out=std::move(r);return true;
}
inline bool validate(const QVector<Part>& parts,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    QMap<QString,const Part*> index;for(const auto& p:parts)index.insert(p.id,&p);
    QMap<QString,QMap<int,QMap<QString,QString>>> groups;QMap<QString,Receipt> settings;
    for(const auto& p:parts)if(!p.subassemblyPattern74.isEmpty()){
        Receipt r;if(!decode(p.subassemblyPattern74,p.id,&r)||!index.contains(r.root)||!index.contains(r.member)||(!r.parent.isEmpty()&&!index.contains(r.parent))||!index.value(r.root)->subassemblyPattern74.isEmpty()||!index.value(r.member)->subassemblyPattern74.isEmpty()||p.componentDefinitionId.isEmpty()||p.isSurfaceBody||!p.componentPattern71.isEmpty())return fail("Invalid subassembly pattern reference.");
        auto& slot=groups[r.root][r.ordinal];if(slot.contains(r.member))return fail("Duplicate subassembly member ordinal.");slot.insert(r.member,p.id);
        if(settings.contains(r.root)){const auto first=settings.value(r.root);if(first.count!=r.count||first.step!=r.step)return fail("Inconsistent subassembly pattern layout.");}else settings.insert(r.root,r);
    }
    for(auto g=groups.cbegin();g!=groups.cend();++g){const auto& instances=g.value();if(instances.size()!=settings.value(g.key()).count-1)return fail("Incomplete subassembly pattern instances.");
        const auto members=instances.first().keys();if(members.size()<2||members.size()>16||!members.contains(g.key()))return fail("Invalid subassembly pattern member inventory.");
        for(auto slot=instances.cbegin();slot!=instances.cend();++slot){if(slot.value().keys()!=members)return fail("Inconsistent subassembly pattern member inventory.");
            for(auto m=slot.value().cbegin();m!=slot.value().cend();++m){const auto* p=index.value(m.value());Receipt r;if(!decode(p->subassemblyPattern74,p->id,&r))return fail("Invalid subassembly member receipt.");
                if(r.parent.isEmpty()){if(!p->assemblyJointParentBodyId.isEmpty()||!p->assemblyJointType.isEmpty())return fail("Pattern copy root must be independent.");}
                else if(!slot.value().contains(r.parent)||p->assemblyJointParentBodyId!=slot.value().value(r.parent)||p->assemblyJointType!="Rigid")return fail("Pattern copy joint topology changed.");
            }
        }
    }if(error)error->clear();return true;
}
}
