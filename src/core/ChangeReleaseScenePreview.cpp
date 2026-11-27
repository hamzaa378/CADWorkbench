#include "ChangeReleaseScenePreview.h"
#include "ChangeReleasePreflight.h"
#include "ProductionChangeSceneAdapter.h"
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace cad {
namespace {
QJsonArray array(const std::vector<std::string>& items){
    QJsonArray out;
    for(const auto& item:items)out.append(QString::fromStdString(item));
    return out;
}
}
bool previewChangeReviewedUnissuedHandoff(
     const SceneDocument& previous,const SceneDocument& current,
     const production::WorkOrderEvidence& currentEvidence,
     const std::vector<production::MeasurementProvenance>& measurements,
     const std::vector<production::IndependentReview>& reviewers,
     const QStringList& acknowledgedAffectedDrawingIds,
     QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson)return fail("Missing handoff preview JSON destination.");
    std::vector<production::BodyRecord> oldBodies,newBodies;
    std::vector<production::SheetRecord> oldSheets,newSheets;
    if(!collectProductionRevisionInventories(previous,&oldBodies,&oldSheets,error)||
       !collectProductionRevisionInventories(current,&newBodies,&newSheets,error))return false;
    std::vector<std::string> acknowledged;
    for(const QString& id:acknowledgedAffectedDrawingIds)
        acknowledged.push_back(id.toStdString());
    production::ChangeReleasePreflightResult preflight;
    std::string issue;
    if(!production::assessChangeReleasePreflight(oldBodies,newBodies,oldSheets,newSheets,
       currentEvidence,measurements,reviewers,acknowledged,&preflight,&issue))
        return fail(QString::fromStdString(issue));
    QJsonObject object;
    object.insert("schema","cad-sprint24-change-release-preflight-v1");
    object.insert("status",preflight.readyForUnissuedHandoff?"READY_FOR_UNISSUED_HANDOFF":
        "BLOCKED_FOR_ENGINEERING_REVIEW");
    object.insert("manufacturing_approval_issued",false);
    object.insert("report_is_read_only",true);
    object.insert("source_snapshot",QString::fromStdString(preflight.sourceSnapshot));
    object.insert("affected_parts",array(preflight.affectedParts));
    object.insert("affected_drawings",array(preflight.affectedDrawings));
    object.insert("affected_assemblies",array(preflight.affectedAssemblies));
    object.insert("blockers",array(preflight.blockers));
    *reportJson=QJsonDocument(object).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
} // namespace cad
