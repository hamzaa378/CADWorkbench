#pragma once
// Sprint 28: combined revision gate. A green mechanical regeneration alone
// cannot clear drawing, assembly and topology obligations. Review only:
// no approval, manufacturing issue, or saved SceneDocument mutation.
#include "EngineeringRevisionCascade.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::review28 {
struct BodyEvidence {
    std::string bodyId,previousGeometryToken,currentGeometryToken;
    bool exactKernelLineageVerified=false;
    bool dependentRebuildVerified=false;
};
struct Request {
    std::vector<BodyEvidence> bodies;
    // These are exact IDs from the change report, not free-form approvals.
    std::vector<std::string> acknowledgedDrawings,acknowledgedAssemblies;
};
struct Result {
    std::vector<std::string> blockers;
    std::vector<std::string> verifiedChangedBodies;
    bool readyForUnissuedReview=false;
};
inline bool assess(const cascade28::Result& changes,const Request& request,Result* output){
    if(!output||request.bodies.size()>8192||request.acknowledgedDrawings.size()>4096||
       request.acknowledgedAssemblies.size()>8192)return false;
    Result next;
    next.blockers=changes.blockers;
    std::map<std::string,BodyEvidence> evidence;
    for(const auto& item:request.bodies){
        if(item.bodyId.empty()||item.bodyId.size()>128||item.currentGeometryToken.empty()||
           item.currentGeometryToken.size()>256||!evidence.emplace(item.bodyId,item).second)return false;
    }
    for(const auto& part:changes.changedParts){
        if(part.cause=="REMOVED"){
            next.blockers.push_back("Removed body "+part.id+" requires independent engineering review.");
            continue;
        }
        if(part.oldToken==part.newToken&&part.cause=="MODIFIED"){
            // Revision-only change: no geometry topology mapping needed.
            continue;
        }
        const auto it=evidence.find(part.id);
        if(it==evidence.end()){
            next.blockers.push_back("Missing rebuild/lineage evidence for "+part.id+".");continue;
        }
        const auto& check=it->second;
        if(check.previousGeometryToken!=part.oldToken||
           check.currentGeometryToken!=part.newToken){
            next.blockers.push_back("Evidence geometry revision mismatch for "+part.id+".");continue;
        }
        if(!check.dependentRebuildVerified){
            next.blockers.push_back("Dependent rebuild not verified for "+part.id+".");continue;
        }
        // ADDED bodies may not have an ancestral topology to map.
        if(part.cause!="ADDED"&&!check.exactKernelLineageVerified){
            next.blockers.push_back("Exact topology lineage not verified for "+part.id+".");continue;
        }
        next.verifiedChangedBodies.push_back(part.id);
    }
    auto exact=[&](const std::vector<std::string>& accepted,
                   const std::vector<std::string>& required){
        const std::set<std::string> found(accepted.begin(),accepted.end());
        const std::set<std::string> wanted(required.begin(),required.end());
        return found.size()==accepted.size()&&wanted==found;
    };
    std::vector<std::string> sheets;
    for(const auto& row:changes.affectedDrawings)sheets.push_back(row.id);
    if(!exact(request.acknowledgedDrawings,sheets))
        next.blockers.push_back("Affected drawing acknowledgements are missing, duplicated or stale.");
    if(!exact(request.acknowledgedAssemblies,changes.affectedAssemblies))
        next.blockers.push_back("Affected assembly acknowledgements are missing, duplicated or stale.");
    next.readyForUnissuedReview=changes.reviewRequired&&next.blockers.empty();
    *output=std::move(next);return true;
}
} // namespace cad::review28
