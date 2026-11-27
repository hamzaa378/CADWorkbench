#include "DrawingFabricationSceneAdapter.h"
#include "ProductionChangeSceneAdapter.h"
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
namespace cad {
bool inspectDrawingFabricationContinuity(const SceneDocument& previous,
    const SceneDocument& current,
    const std::vector<production::DrawingInspectionEvidence>& inspections,
    const QStringList& acknowledgedAffectedDrawingIds,
    QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& reason){if(error)*error=reason;return false;};
    if(!reportJson||previous.path().isEmpty()||current.path().isEmpty()||
       previous.dirty()||current.dirty())
        return fail("Drawing continuity requires two saved, clean scene documents.");
    std::vector<production::BodyRecord> oldBodies,newBodies;
    std::vector<production::SheetRecord> oldSheets,newSheets;
    if(!collectProductionRevisionInventories(previous,&oldBodies,&oldSheets,error)||
       !collectProductionRevisionInventories(current,&newBodies,&newSheets,error))return false;
    std::vector<std::string> acknowledgement;
    for(const QString& id:acknowledgedAffectedDrawingIds)
        acknowledgement.push_back(id.toStdString());
    production::FabricationTraceResult result;
    std::string why;
    if(!production::reviewDrawingToFabricationTrace(oldBodies,newBodies,oldSheets,
        newSheets,inspections,acknowledgement,&result,&why))
        return fail(QString::fromStdString(why));
    const auto array=[](const std::vector<std::string>& ids){
        QJsonArray values;for(const auto& id:ids)values.append(QString::fromStdString(id));return values;
    };
    QJsonObject json;
    json.insert("schema","cad-sprint25-drawing-fabrication-trace-v1");
    json.insert("status",result.readyForUnissuedReview?
        "READY_FOR_UNISSUED_REVIEW":"BLOCKED_FOR_ENGINEERING_REVIEW");
    json.insert("affected_bodies",array(result.affectedBodies));
    json.insert("affected_sheets",array(result.affectedSheets));
    json.insert("blockers",array(result.blockers));
    json.insert("production_approval_issued",false);
    *reportJson=QJsonDocument(json).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
}
