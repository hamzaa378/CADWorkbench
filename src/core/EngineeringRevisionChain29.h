#pragma once
// Sprint 29: a deliberately READ-ONLY, fail-closed audit of successive saved
// engineering revisions. An approval is never issued here; all topology,
// rebuild and acknowledgement evidence is independently supplied per hop.
#include "EngineeringRevisionCascade.h"
#include "EngineeringChangeGate.h"
#include <set>
#include <string>
#include <vector>
namespace cad::history29 {
struct Snapshot {
    std::size_t sequence=0; // contiguous engineering-history index (not a UI undo serial)
    std::string savedFingerprint;
    cascade28::Inventory inventory;
};
struct Hop {
    review28::Request evidence;
};
struct Result {
    bool eligibleForIndependentReview=false;
    std::size_t reviewedTransitions=0;
    std::vector<std::string> blockers;
    std::vector<std::string> changedBodyIds;
    std::vector<std::string> affectedDrawings;
    std::vector<std::string> affectedAssemblies;
};
inline bool review(const std::vector<Snapshot>& revisions,
                   const std::vector<Hop>& transitions,Result* output,
                   std::string* error=nullptr){
    const auto fail=[&](const char* reason){if(error)*error=reason;return false;};
    if(!output||revisions.size()<2||revisions.size()>128||
       revisions.size()!=transitions.size()+1)
        return fail("Invalid engineering history length or evidence count.");
    std::set<std::string> fingerprints;
    for(std::size_t i=0;i<revisions.size();++i){
        const auto& revision=revisions[i];
        if(revision.savedFingerprint.empty()||revision.savedFingerprint.size()>256||
           revision.inventory.designId.empty()||
           revision.inventory.designId!=revisions.front().inventory.designId||
           !fingerprints.insert(revision.savedFingerprint).second||
           (i&&revision.sequence!=revisions[i-1].sequence+1))
            return fail("Discontinuous or repeated saved engineering revision.");
    }
    Result staged;
    std::set<std::string> changed,drawings,assemblies;
    for(std::size_t i=0;i<transitions.size();++i){
        cascade28::Result cascade;
        std::string reason;
        if(!cascade28::analyze(revisions[i].inventory,revisions[i+1].inventory,
                               &cascade,&reason))
            return fail("Malformed saved revision inventory or graph.");
        review28::Result evidence;
        if(!review28::assess(cascade,transitions[i].evidence,&evidence))
            return fail("Duplicated or malformed independent engineering evidence.");
        if(!evidence.readyForUnissuedReview){
            for(const auto& blocker:evidence.blockers)
                staged.blockers.push_back("Revision "+std::to_string(i+1)+": "+blocker);
        }
        for(const auto& part:cascade.changedParts)changed.insert(part.id);
        for(const auto& sheet:cascade.affectedDrawings)drawings.insert(sheet.id);
        for(const auto& group:cascade.affectedAssemblies)assemblies.insert(group);
        ++staged.reviewedTransitions;
    }
    staged.changedBodyIds.assign(changed.begin(),changed.end());
    staged.affectedDrawings.assign(drawings.begin(),drawings.end());
    staged.affectedAssemblies.assign(assemblies.begin(),assemblies.end());
    staged.eligibleForIndependentReview=staged.blockers.empty()&&
        staged.reviewedTransitions==transitions.size();
    *output=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::history29
