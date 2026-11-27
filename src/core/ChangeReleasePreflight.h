#pragma once
// Sprint 24: read-only, revision-bound manufacturing release preflight.
// Combines EXACT old/current scene inventory binding, full change closure,
// drawing acknowledgement, work requirement, instrument provenance and
// independent reviewer checks. This gate cannot authorize manufacturing.
#include "RevisionEvidenceBinding.h"
#include "ChangeHandoffGate.h"
#include "ManufacturingReleaseReview.h"
#include <string>
#include <vector>
namespace cad::production {
struct ChangeReleasePreflightResult {
    std::string status="UNISSUED_REVIEW_ONLY";
    bool readyForUnissuedHandoff=false;
    std::string sourceSnapshot;
    std::vector<std::string> affectedParts,affectedDrawings,affectedAssemblies;
    std::vector<std::string> blockers;
};
inline bool assessChangeReleasePreflight(
     const std::vector<BodyRecord>& actualPrevious,
     const std::vector<BodyRecord>& actualCurrent,
     const std::vector<SheetRecord>& actualPreviousSheets,
     const std::vector<SheetRecord>& actualCurrentSheets,
     const WorkOrderEvidence& job,
     const std::vector<MeasurementProvenance>& measurements,
     const std::vector<IndependentReview>& reviewers,
     const std::vector<std::string>& acknowledgedDrawings,
     ChangeReleasePreflightResult* out,std::string* error=nullptr){
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!out)return fail("Change release preflight needs an output.");
    // Earlier implementation only checked the CURRENT scene: evidence for an
    // unrelated, stale or manipulated previous design could pass the change
    // history gate. Check both source snapshots before evaluating the job.
    if(!sameRevisionInventory(actualPrevious,job.baseline)||
       !sameRevisionInventory(actualCurrent,job.current)||
       !sameRevisionInventory(actualPreviousSheets,job.oldSheets)||
       !sameRevisionInventory(actualCurrentSheets,job.currentSheets))
        return fail("Work order old/current inventories differ from saved CAD revisions.");
    ChangeHandoffDecision changes;
    if(!assessChangeHandoff(actualPrevious,actualCurrent,
         actualPreviousSheets,actualCurrentSheets,acknowledgedDrawings,&changes,error))return false;
    ReleaseReviewPackage review;
    if(!prepareUnissuedReleaseReview(job,measurements,reviewers,&review,error))return false;
    ChangeReleasePreflightResult staged;
    staged.sourceSnapshot=review.sourceSnapshot;
    staged.affectedParts=changes.affectedBodyIds;
    staged.affectedDrawings=changes.reviewedDrawingIds;
    staged.affectedAssemblies=changes.affectedAssemblies;
    staged.blockers=changes.blockers;
    staged.blockers.insert(staged.blockers.end(),review.blockers.begin(),review.blockers.end());
    staged.readyForUnissuedHandoff=changes.readyForUnissuedPackage&&review.reviewComplete&&
        staged.blockers.empty();
    *out=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::production
