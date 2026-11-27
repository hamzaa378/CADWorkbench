#include "SceneDocument.h"
#include "EngineeringEquation39.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QCryptographicHash>

namespace cad {
namespace {
QString worksheetFingerprint39(const SceneDocument& doc,const QVector<EngineeringEquationRow39>& rows){
    QJsonArray bindings;
    for(const auto& r:rows)bindings.append(QJsonObject{{"alias",r.alias},{"body",r.bodyId},{"parameter",r.parameter},{"expression",r.expression}});
    const auto bytes=QJsonDocument(QJsonObject{{"geometry",doc.designGeometryFingerprint()},{"worksheet",bindings}}).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
}
bool resolve39(const SceneDocument& doc,const QVector<EngineeringEquationRow39>& rows,
               QMap<QString,QMap<QString,double>>* changes,QStringList* lines,QString* error){
    auto fail=[&](const QString& e){if(error)*error=e;return false;};
    if(rows.isEmpty()||rows.size()>256)return fail("Choose 1-256 independent dimension bindings.");
    std::vector<equation39::Row> input;
    for(const auto& r:rows){
        const Part* part=doc.find(r.bodyId);
        if(!part||!doc.parametricDefinitionCurrent(r.bodyId)||!part->namedParameters.contains(r.parameter)||part->parameterLinks.contains(r.parameter)||part->namedParameterFormulas.contains(r.parameter))
            return fail(QStringLiteral("Missing, stale or already driven dimension: %1 / %2").arg(r.bodyId,r.parameter));
        input.push_back({r.alias.toStdString(),r.bodyId.toStdString(),r.parameter.toStdString(),r.expression.trimmed().toStdString(),part->namedParameters.value(r.parameter)});
    }
    equation39::Plan result;std::string issue;
    if(!equation39::plan(input,&result,&issue))return fail(QString::fromStdString(issue));
    for(const auto& [body,params]:result.changes)for(const auto& [key,value]:params)
        (*changes)[QString::fromStdString(body)].insert(QString::fromStdString(key),value);
    for(const auto& r:rows)if(!r.expression.trimmed().isEmpty()){
        const Part* part=doc.find(r.bodyId);const auto v=result.values.at(r.alias.toStdString()).value;
        *lines<<QStringLiteral("%1 | %2.%3: %4 -> %5 %6 | %7").arg(r.alias,part->name,r.parameter)
            .arg(part->namedParameters.value(r.parameter),0,'g',14).arg(v,0,'g',14)
            .arg(r.parameter=="hole_pattern_count"?QStringLiteral("count"):QStringLiteral("mm"),r.expression);
    }
    if(error)error->clear();return true;
}
}
bool SceneDocument::previewEngineeringEquations39(const QVector<EngineeringEquationRow39>& rows,QString* report,QString* fingerprint,QString* error) const{
    if(!report||!fingerprint){if(error)*error="Provide preview and revision outputs.";return false;}
    QMap<QString,QMap<QString,double>> changes;QStringList lines{"MULTI-BODY EQUATION WORKSHEET | explicit design revision"};
    if(!resolve39(*this,rows,&changes,&lines,error))return false;
    QString geometry;
    if(!changes.isEmpty()&&!previewNamedParameterBatch(changes,&geometry,error))return false;
    lines<< (changes.isEmpty()?QStringLiteral("No numeric change; no undo checkpoint will be created."):geometry);
    lines<<"Only independent named dimensions are bound. Existing local formulas and links are retained. This is not a live cross-body formula graph. Review assembly mates, clearance and drawings separately.";
    *report=lines.join('\n');*fingerprint=worksheetFingerprint39(*this,rows);if(error)error->clear();return true;
}
bool SceneDocument::applyEngineeringEquations39(const QVector<EngineeringEquationRow39>& rows,const QString& fingerprint,QString* error){
    if(fingerprint.isEmpty()||fingerprint!=worksheetFingerprint39(*this,rows)){if(error)*error="Design or worksheet changed after review. Preview again.";return false;}
    QMap<QString,QMap<QString,double>> changes;QStringList lines;
    if(!resolve39(*this,rows,&changes,&lines,error))return false;
    if(changes.isEmpty()){if(error)error->clear();return true;}
    return setNamedParameterBatch(changes,error);
}
} // namespace cad
