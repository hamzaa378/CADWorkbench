#pragma once
#include "DrawingSheet.h"
#include "DimensionalInspection86.h"
#include <QJsonObject>
#include <QSet>
#include <QJsonArray>
#include <QJsonDocument>
#include <QCryptographicHash>
namespace cad::inspection86 {
inline bool makeWorksheet(const SceneDocument& doc,const QString& ownerId,QJsonObject* output,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    const auto* owner=doc.find(ownerId);
    if(!output||!owner||!owner->hasDrawingSettings)return fail("Select one saved drawing owner.");
    const auto status=doc.drawingSheetSourceStatus(ownerId);
    if(status.state!=DrawingSourceState::Current)return fail("Drawing source or annotation revision is stale or missing. Regenerate and review the drawing first.");
    const auto& settings=owner->drawingSettings;
    if(settings.sheetId.isEmpty()||settings.edgeDimensionAnnotations.isEmpty())return fail("A saved sheet with linked edge dimensions is required.");
    QVector<Part> sources;QSet<QString> seen;
    for(const auto& a:settings.edgeDimensionAnnotations){
        if(!status.sourceBodyIds.contains(a.sourceBodyId))return fail("Dimension source is outside the saved sheet source inventory.");
        if(seen.contains(a.sourceBodyId))continue;
        seen.insert(a.sourceBodyId);const auto* p=doc.find(a.sourceBodyId);if(!p)return fail("Missing dimension source.");sources.append(*p);
    }
    DrawingDimensionAudit audit;
    if(!auditDrawingDimensionLinks(sources,settings,&audit,error))return false;
    QJsonArray dims,measurements;
    for(const auto& a:audit.entries){
        if(a.status!="CURRENT"||!a.hasMeasurement)return fail("Every dimension must resolve uniquely and be current.");
        if(!std::isfinite(a.nominalMm)||!std::isfinite(a.minimumMm)||!std::isfinite(a.maximumMm)||a.minimumMm>a.nominalMm||a.maximumMm<a.nominalMm)return fail("Drawing nominal or tolerance interval is invalid.");
        const auto* p=doc.find(a.sourceId);
        if(!p)return fail("Dimension source disappeared.");
        const auto it=std::find_if(settings.edgeDimensionAnnotations.cbegin(),settings.edgeDimensionAnnotations.cend(),[&](const auto& x){return x.id==a.annotationId;});
        if(it==settings.edgeDimensionAnnotations.cend())return fail("Dimension annotation disappeared.");
        const auto& ann=*it;
        QJsonObject anchor,second;
        for(auto j=ann.edgeAnchor.cbegin();j!=ann.edgeAnchor.cend();++j)anchor.insert(j.key(),j.value());
        for(auto j=ann.secondEdgeAnchor.cbegin();j!=ann.secondEdgeAnchor.cend();++j)second.insert(j.key(),j.value());
        dims.append(QJsonObject{{"id",a.annotationId},{"source_id",a.sourceId},{"geometry_token",p->geometryToken},{"kind",a.kind},{"view",a.view},{"edge_index",ann.edgeIndex},{"edge_anchor",anchor},{"second_edge_index",ann.secondEdgeIndex},{"second_edge_anchor",second},{"nominal_mm",a.nominalMm},{"lower_mm",a.minimumMm},{"upper_mm",a.maximumMm}});
        measurements.append(QJsonObject{{"id",a.annotationId},{"measured_mm",QJsonValue(QJsonValue::Null)},{"uncertainty_mm",QJsonValue(QJsonValue::Null)}});
    }
    QJsonObject snapshot{{"sheet_id",settings.sheetId},{"owner_id",ownerId},{"drawing_number",settings.drawingNumber},{"revision",settings.revision},{"source_geometry_token",settings.sourceGeometryToken},{"source_data_token",settings.sourceDataToken},{"dimensions",dims}};
    *output=QJsonObject{{"schema","cadworkbench.dimensional-inspection.v1"},{"snapshot",snapshot},{"measurements",measurements}};
    if(error)error->clear();return true;
}
inline bool evaluateWorksheet(const SceneDocument& doc,const QString& ownerId,const QJsonObject& input,QJsonObject* output,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    QJsonObject fresh;if(!output)return fail("Missing report destination.");
    if(!makeWorksheet(doc,ownerId,&fresh,error))return false;
    if(input.value("schema")!=fresh.value("schema")||input.value("snapshot")!=fresh.value("snapshot"))return fail("Inspection snapshot differs from the current drawing. Create a new worksheet; never reuse measurements implicitly.");
    if(!input.value("measurements").isArray())return fail("Missing measurement array.");
    const auto measurements=input.value("measurements").toArray();
    const auto snapshot=fresh.value("snapshot").toObject();
    const auto dimensions=snapshot.value("dimensions").toArray();
    if(measurements.size()!=dimensions.size())return fail("Provide exactly one measurement per dimension.");
    std::vector<Requirement> requirements;std::vector<Measurement> readings;
    for(const auto& v:dimensions){const auto d=v.toObject();requirements.push_back({d.value("id").toString().toStdString(),d.value("nominal_mm").toDouble(),d.value("lower_mm").toDouble(),d.value("upper_mm").toDouble()});}
    for(const auto& v:measurements){
        if(!v.isObject())return fail("Invalid measurement row.");const auto m=v.toObject();
        if(!m.value("id").isString()||!m.value("measured_mm").isDouble()||!m.value("uncertainty_mm").isDouble())return fail("Every measurement requires an ID, numeric measured value and numeric uncertainty in mm.");
        readings.push_back({m.value("id").toString().toStdString(),m.value("measured_mm").toDouble(),m.value("uncertainty_mm").toDouble()});
    }
    Report result;std::string why;if(!evaluate(requirements,readings,&result,&why))return fail(QString::fromStdString(why));
    QJsonArray rows;
    for(const auto& f:result.rows)rows.append(QJsonObject{{"id",QString::fromStdString(f.requirement.id)},{"measured_mm",f.measurement.value},{"uncertainty_mm",f.measurement.uncertainty},{"measurement_low_mm",f.low},{"measurement_high_mm",f.high},{"nominal_mm",f.requirement.nominal},{"lower_mm",f.requirement.lower},{"upper_mm",f.requirement.upper},{"decision",QString::fromLatin1(label(f.decision))}});
    const auto fingerprint=QCryptographicHash::hash(QJsonDocument(snapshot).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex();
    const auto worksheetHash=QCryptographicHash::hash(QJsonDocument(input).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex();
    *output=QJsonObject{{"schema","cadworkbench.dimensional-inspection-result.v1"},{"worksheet",input},{"snapshot_sha256",QString::fromLatin1(fingerprint)},{"worksheet_sha256",QString::fromLatin1(worksheetHash)},{"rows",rows},{"passed",result.passed},{"failed",result.failed},{"review",result.review},{"all_within_guard_band",result.passed==static_cast<int>(result.rows.size())},{"formal_approval",false}};
    if(error)error->clear();return true;
}
}
