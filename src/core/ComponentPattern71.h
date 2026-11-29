#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <QVector>
#include <cmath>
#include "PatternLayout72.h"
namespace cad::pattern71 {
struct Receipt{QString source,sourceToken,outputToken;int index=0,count=0;QVector<double> spacing;};
inline bool validSpacing(const QVector<double>& v){if(v.size()!=3)return false;for(double x:v)if(!std::isfinite(x)||std::abs(x)>1e6)return false;return std::hypot(std::hypot(v[0],v[1]),v[2])>1e-6;}
inline bool validAxis(const QVector<double>& v){pattern72::Vec a;return v.size()==7&&pattern72::axisDirection({v[4],v[5],v[6]},&a);}
inline bool validLayout(int count,const QVector<double>& v){return count>=2&&count<=32&&(v.size()==3?validSpacing(v):((v.size()==4||v.size()==7)&&pattern72::validCircular(count,{v[0],v[1],v[2]},v[3])&&(v.size()==4||validAxis(v))));}
inline QJsonObject encode(const Receipt& r){QJsonArray a;for(double x:r.spacing)a.append(x);return {{"source",r.source},{"source_token",r.sourceToken},{"output_token",r.outputToken},{"index",r.index},{"count",r.count},{r.spacing.size()==7?QStringLiteral("circular_axis"):r.spacing.size()==4?QStringLiteral("circular_z"):QStringLiteral("spacing_mm"),a}};}
inline bool decode(const QJsonObject& o,const QString& owner,Receipt* out){
    if(!out||o.size()!=6)return false;Receipt r;
    const auto string=[&](const char* k,QString* s){const auto v=o.value(QLatin1String(k));if(!v.isString())return false;*s=v.toString();return !s->isEmpty()&&s->size()<=64;};
    if(!string("source",&r.source)||!string("source_token",&r.sourceToken)||!string("output_token",&r.outputToken)||r.source==owner)return false;
    const auto index=o.value("index"),count=o.value("count"),spacing=o.value(o.contains("circular_axis")?"circular_axis":o.contains("circular_z")?"circular_z":"spacing_mm");
    if(!index.isDouble()||!count.isDouble()||!spacing.isArray())return false;r.index=index.toInt(-1);r.count=count.toInt(-1);
    if(index.toDouble()!=r.index||count.toDouble()!=r.count||r.count<2||r.count>32||r.index<1||r.index>=r.count)return false;
    for(const auto& v:spacing.toArray()){if(!v.isDouble())return false;r.spacing.append(v.toDouble());}
    if((o.contains("circular_axis")?r.spacing.size()!=7:o.contains("circular_z")?r.spacing.size()!=4:r.spacing.size()!=3)||!validLayout(r.count,r.spacing))return false;*out=r;return true;
}
}
