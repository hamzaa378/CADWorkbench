#include "ManufacturingReleaseSceneAdapter.h"
#include "RevisionEvidenceBinding.h"
#include "ProductionChangeSceneAdapter.h"
#include "SceneDocument.h"
namespace cad {
bool createRevisionBoundUnissuedHandoff(
    const SceneDocument& saved,const production::WorkOrderEvidence& sourceEvidence,
    const std::vector<production::MeasurementProvenance>& provenance,
    const std::vector<production::IndependentReview>& reviewers,
    const QString& outputParent,ManufacturingHandoffResult* out,QString* error){
    const auto fail=[&](const QString& reason){if(error)*error=reason;return false;};
    if(!out)return fail("Missing engineering handoff destination.");
    std::vector<production::BodyRecord> liveBodies;
    std::vector<production::SheetRecord> liveSheets;
    if(!collectProductionRevisionInventories(saved,&liveBodies,&liveSheets,error))return false;
    if(!production::sameRevisionInventory(liveBodies,sourceEvidence.current)||
       !production::sameRevisionInventory(liveSheets,sourceEvidence.currentSheets))
        return fail("Evidence inventory differs from the currently saved CAD model/drawings.");
    production::ReleaseReviewPackage review;
    std::string issue;
    if(!production::prepareUnissuedReleaseReview(sourceEvidence,provenance,reviewers,&review,&issue))
        return fail(QString::fromStdString(issue));
    if(!review.reviewComplete)return fail("Engineering review has unresolved checks or missing provenance.");
    return createManufacturingHandoffWithReview(saved,outputParent,
        QByteArray::fromStdString(review.unissuedManifestJson),out,error);
}
} // namespace cad
