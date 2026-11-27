#include "ChangeHandoffSceneAdapter.h"
#include "ChangeReleasePreflight.h"
#include "ProductionChangeSceneAdapter.h"
#include "SceneDocument.h"
namespace cad {
bool createChangeReviewedUnissuedHandoff(
    const SceneDocument& previous,const SceneDocument& current,
    const production::WorkOrderEvidence& currentEvidence,
    const std::vector<production::MeasurementProvenance>& measurements,
    const std::vector<production::IndependentReview>& reviewers,
    const QStringList& acknowledgedAffectedDrawingIds,
    const QString& outputParent,ManufacturingHandoffResult* out,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!out)return fail("Missing output for an unissued change-controlled package.");
    std::vector<production::BodyRecord> beforeBodies,afterBodies;
    std::vector<production::SheetRecord> beforeSheets,afterSheets;
    if(!collectProductionRevisionInventories(previous,&beforeBodies,&beforeSheets,error)||
       !collectProductionRevisionInventories(current,&afterBodies,&afterSheets,error))return false;
    std::vector<std::string> acknowledgements;
    for(const auto& sheet:acknowledgedAffectedDrawingIds)
        acknowledgements.push_back(sheet.toStdString());
    production::ChangeReleasePreflightResult review;
    std::string reason;
    if(!production::assessChangeReleasePreflight(beforeBodies,afterBodies,
        beforeSheets,afterSheets,currentEvidence,measurements,reviewers,
        acknowledgements,&review,&reason))
        return fail(QString::fromStdString(reason));
    if(!review.readyForUnissuedHandoff){
        QStringList blockers;
        for(const auto& b:review.blockers)blockers.append(QString::fromStdString(b));
        return fail("Unresolved revision-bound manufacturing checks: "+blockers.join("; "));
    }
    // This routine performs a SECOND independent inventory equality check
    // against the current document, and validates the job requirements,
    // provenance/review identities and export transaction atomically.
    return createRevisionBoundUnissuedHandoff(current,currentEvidence,
          measurements,reviewers,outputParent,out,error);
}
} // namespace cad
