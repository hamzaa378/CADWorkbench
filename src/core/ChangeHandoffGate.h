#pragma once
// Sprint 23: all-body engineering change closure before building a new UNISSUED
// manufacturing travel pack. This does not authenticate human approvals.
#include "ProductionChangeImpact.h"
#include <algorithm>
#include <set>
#include <string>
#include <vector>
namespace cad::production {
struct ChangeHandoffDecision {
    std::vector<std::string> affectedBodyIds,reviewedDrawingIds,affectedAssemblies;
    std::vector<std::string> blockers;
    bool readyForUnissuedPackage=false;
    std::string status="UNISSUED_REVIEW_ONLY";
};
inline bool assessChangeHandoff(
    const std::vector<BodyRecord>& prior,const std::vector<BodyRecord>& current,
    const std::vector<SheetRecord>& priorSheets,const std::vector<SheetRecord>& currentSheets,
    const std::vector<std::string>& independentlyAcknowledgedDrawingIds,
    ChangeHandoffDecision* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& msg){if(error)*error=msg;return false;};
    if(!output)return fail("Missing change handoff output.");
    ChangeImpactReport changes;
    if(!analyzeProductionChange(prior,current,priorSheets,currentSheets,&changes,error))return false;
    ChangeHandoffDecision review;
    review.affectedAssemblies=changes.affectedAssemblyPaths;
    review.reviewedDrawingIds=changes.affectedDrawingSheets;
    review.blockers=changes.blockingIssues;
    for(const auto& b:changes.bodies)
        if(b.kind!=ImpactKind::Unchanged)review.affectedBodyIds.push_back(b.id);
    // Independent acknowledgement is not equivalent to a released/approved
    // drawing. Every sheet flagged by the analyzer must be acknowledged,
    // even a removed sheet. Reject stray/duplicate acknowledgements.
    std::set<std::string> received,expected(changes.affectedDrawingSheets.begin(),
                                          changes.affectedDrawingSheets.end());
    for(const auto& id:independentlyAcknowledgedDrawingIds){
        if(id.empty()||id.size()>128||!received.insert(id).second)
            return fail("Invalid or duplicate drawing acknowledgement.");
    }
    if(received!=expected)review.blockers.push_back(
        "Changed/removed drawings lack an exact independent acknowledgement set.");
    // A source revision with no differences is not a new manufacturing change.
    if(review.affectedBodyIds.empty()&&changes.affectedDrawingSheets.empty())
        review.blockers.push_back("No engineering changes to hand off.");
    review.readyForUnissuedPackage=review.blockers.empty();
    *output=std::move(review);
    if(error)error->clear();return true;
}
} // namespace cad::production
