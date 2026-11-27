#pragma once
// Sprint 26: revision-bound, two-phase multi-body feature-edit approval policy.
// Preview does NOT authorize future edits: both previews and exact parameter
// fingerprints must match before one existing SceneDocument batch transaction.
#include "ReviewedFeatureCommitPolicy.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::edit_session {
struct BodyRevision {std::string id,geometryToken;};
struct Permit {
    std::string designFingerprint,proposalDigest,previewDigest;
    std::vector<BodyRevision> roots;
    reviewed_edit::Preview impact;
};
inline bool validateBodyRevisions(const std::vector<BodyRevision>& roots,
                                 std::string* error=nullptr){
    const auto fail=[&](const char* msg){if(error)*error=msg;return false;};
    if(roots.empty()||roots.size()>128)return fail("Expected one to 128 edited bodies.");
    std::set<std::string> ids;
    for(const auto& b:roots){
        if(b.id.empty()||b.id.size()>128||b.geometryToken.empty()||
           b.geometryToken.size()>256||!ids.insert(b.id).second)
            return fail("Missing, duplicated or malformed body revision.");
    }
    if(error)error->clear();
    return true;
}
inline bool validatePermit(const Permit& permit,std::string* error=nullptr){
    const auto fail=[&](const char* msg){if(error)*error=msg;return false;};
    if(!validateBodyRevisions(permit.roots,error))return false;
    const auto sha=[](const std::string& s){return s.size()==64&&
      std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});};
    if(permit.designFingerprint.empty()||permit.designFingerprint.size()>512||
       !sha(permit.proposalDigest)||!sha(permit.previewDigest)||
       permit.impact.roots!=permit.roots.size()||
       permit.impact.changedBodies.empty()||permit.impact.changedBodies.size()>4096||
       permit.impact.changed!=permit.impact.changedBodies.size())
        return fail("Permit missing valid design, proposal, impact or SHA-256 identities.");
    std::set<std::string> changed(permit.impact.changedBodies.begin(),permit.impact.changedBodies.end());
    if(changed.size()!=permit.impact.changedBodies.size())return fail("Repeated changed body.");
    if(std::set<std::string>(permit.impact.staleSheets.begin(),permit.impact.staleSheets.end()).size()!=permit.impact.staleSheets.size()||
       std::set<std::string>(permit.impact.staleAnnotations.begin(),permit.impact.staleAnnotations.end()).size()!=permit.impact.staleAnnotations.size())
        return fail("Duplicate impacted drawing record.");
    for(const auto& root:permit.roots)
        if(!changed.contains(root.id))return fail("Edited root absent from impact preview.");
    if(error)error->clear();
    return true;
}
inline bool mayCommit(const Permit& permit,const std::string& currentDesign,
    const std::vector<BodyRevision>& currentRoots,const std::string& proposedDigest,
    const std::string& previewDigest,
    const std::vector<std::string>& acknowledgedSheets,
    const std::vector<std::string>& acknowledgedAnnotations,
    std::string* error=nullptr){
    const auto fail=[&](const char* msg){if(error)*error=msg;return false;};
    if(!validatePermit(permit,error))return false;
    if(currentDesign!=permit.designFingerprint||proposedDigest!=permit.proposalDigest||
       previewDigest!=permit.previewDigest)
        return fail("Design, proposal or preview changed after engineering review.");
    if(!validateBodyRevisions(currentRoots,error))return false;
    std::map<std::string,std::string> expected,actual;
    for(const auto& b:permit.roots)expected.emplace(b.id,b.geometryToken);
    for(const auto& b:currentRoots)actual.emplace(b.id,b.geometryToken);
    if(actual!=expected)return fail("Edited body geometry revision changed after review.");
    return reviewed_edit::requireExactDrawingAcknowledgement(permit.impact,
        acknowledgedSheets,acknowledgedAnnotations,error);
}
} // namespace cad::edit_session
