#pragma once
// Sprint 25: track selected topological references across a succession of
// feature revisions. An OCC witness validator must verify each claimed match
// against real B-rep topology BEFORE accepting a stage. This ledger never
// guesses through a split, merge, lost edge, or duplicate occurrence.
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::topology_revision {
struct Mapping {std::string earlierSubshape,laterSubshape;};
struct Stage {
    std::string beforeGeometryToken,afterGeometryToken;
    // All entries validated independently by OpenCascade witness checks.
    std::vector<Mapping> matches;
    bool exactGeometricWitnessesVerified=false;
};
struct Trace {std::string originalId,currentId;std::vector<std::string> lineage;};
struct Result {std::vector<Trace> resolved;std::vector<std::string> changedTokens;};
inline bool resolveWitnessesAcrossRevisions(const std::vector<std::string>& selected,
    const std::vector<Stage>& stages,Result* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||selected.empty()||selected.size()>1024||stages.empty()||stages.size()>128)
        return fail("Witness ledger requires bounded selections and nonempty revision stages.");
    std::set<std::string> identifiers;
    Result pending;
    for(const auto& id:selected){
        if(id.empty()||id.size()>128||!identifiers.insert(id).second)
            return fail("Duplicate or invalid selected topology identity.");
        pending.resolved.push_back({id,id,{id}});
    }
    std::string prior;
    std::set<std::string> revisions;
    for(const auto& stage:stages){
        if(!stage.exactGeometricWitnessesVerified||stage.beforeGeometryToken.empty()||
           stage.afterGeometryToken.empty()||stage.beforeGeometryToken==stage.afterGeometryToken||
           stage.beforeGeometryToken.size()>256||stage.afterGeometryToken.size()>256||
           stage.matches.size()>8192||(!prior.empty()&&prior!=stage.beforeGeometryToken)||
           !revisions.insert(stage.beforeGeometryToken).second||
           revisions.contains(stage.afterGeometryToken))
            return fail("Invalid, unverified, cyclic or noncontiguous geometry revision stages.");
        std::map<std::string,std::string> forward;
        std::set<std::string> targets;
        for(const auto& match:stage.matches){
            if(match.earlierSubshape.empty()||match.laterSubshape.empty()||
               match.earlierSubshape.size()>128||match.laterSubshape.size()>128||
               !forward.emplace(match.earlierSubshape,match.laterSubshape).second||
               !targets.insert(match.laterSubshape).second)
                return fail("Ambiguous split, merge or duplicate topology witness detected.");
        }
        for(auto& witness:pending.resolved){
            const auto it=forward.find(witness.currentId);
            if(it==forward.end())return fail("Selected topology witness lost; manual re-selection required.");
            witness.currentId=it->second;
            witness.lineage.push_back(it->second);
        }
        pending.changedTokens.push_back(stage.afterGeometryToken);
        prior=stage.afterGeometryToken;
    }
    *output=std::move(pending);if(error)error->clear();
    return true;
}
} // namespace cad::topology_revision
