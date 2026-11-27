#pragma once
// Sprint 27 — pure, testable review/commit contract for a live multi-sketch
// transaction. Exact acknowledgements are prerequisites, not approvals of
// manufacturing readiness or OCCT persistent subshape naming.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <cstdint>
namespace cad::sketch_batch {
struct Revision {std::string id,token;};
struct Permit {
    std::string design,proposalSha256,previewSha256;
    std::uint64_t documentRevision=0;
    std::vector<Revision> roots;
    std::vector<std::string> changedBodies,staleSheets,staleAnnotations,assemblyReview;
};
inline bool exactSet(const std::vector<std::string>& required,
                     const std::vector<std::string>& supplied){
    const std::set<std::string> lhs(required.begin(),required.end());
    const std::set<std::string> rhs(supplied.begin(),supplied.end());
    return lhs.size()==required.size()&&rhs.size()==supplied.size()&&lhs==rhs;
}
inline bool valid(const Permit& p,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    const auto sha=[](const std::string& s){return s.size()==64&&
        std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});};
    if(p.design.empty()||p.design.size()>512||!sha(p.proposalSha256)||
       !sha(p.previewSha256)||p.roots.empty()||p.roots.size()>16||
       p.changedBodies.empty()||p.changedBodies.size()>4096||
       p.staleSheets.size()>4096||p.staleAnnotations.size()>4096||p.assemblyReview.size()>4096)
        return fail("Missing, invalid or oversized sketch review identity.");
    std::set<std::string> roots;
    for(const auto& r:p.roots)if(r.id.empty()||r.id.size()>128||r.token.empty()||
       r.token.size()>256||!roots.insert(r.id).second)return fail("Invalid original sketch revision.");
    const auto idsValid=[](const std::vector<std::string>& ids){
        std::set<std::string> seen;
        for(const auto& id:ids)if(id.empty()||id.size()>512||!seen.insert(id).second)return false;
        return true;
    };
    if(!idsValid(p.changedBodies)||!idsValid(p.staleSheets)||
       !idsValid(p.staleAnnotations)||!idsValid(p.assemblyReview))
        return fail("Duplicate or malformed review impact.");
    const std::set<std::string> changed(p.changedBodies.begin(),p.changedBodies.end());
    for(const auto& root:p.roots)if(!changed.contains(root.id))
        return fail("Sketch root absent from actual changed-body report.");
    if(error){error->clear();}
    return true;
}
inline bool mayCommit(const Permit& p,const std::string& design,
    std::uint64_t documentRevision,const std::vector<Revision>& currentRoots,
    const std::string& proposal,const std::string& preview,
    const std::vector<std::string>& sheetAcknowledgements,
    const std::vector<std::string>& annotationAcknowledgements,
    const std::vector<std::string>& assemblyAcknowledgements,
    std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!valid(p,error))return false;
    if(design!=p.design||documentRevision!=p.documentRevision||
       proposal!=p.proposalSha256||preview!=p.previewSha256)
        return fail("Document or proposal changed after review.");
    std::map<std::string,std::string> expected,current;
    for(const auto& item:p.roots)expected.emplace(item.id,item.token);
    for(const auto& item:currentRoots)if(item.id.empty()||item.token.empty()||
       !current.emplace(item.id,item.token).second)return fail("Invalid current sketch roots.");
    if(expected!=current)return fail("Sketch geometry revisions changed after review.");
    if(!exactSet(p.staleSheets,sheetAcknowledgements)||
       !exactSet(p.staleAnnotations,annotationAcknowledgements)||
       !exactSet(p.assemblyReview,assemblyAcknowledgements))
        return fail("Drawing or assembly impact acknowledgements do not match the preview.");
    if(error){error->clear();}
    return true;
}
} // namespace cad::sketch_batch
