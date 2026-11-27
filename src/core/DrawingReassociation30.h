#pragma once
// Cross-sheet drawing revision and annotation recovery review. Manual
// reassociation is explicit, unique and geometry-witness gated; this is not
// an automatic approval of an altered drawing or GD&T feature.
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::drawing30 {
struct Annotation {std::string id,sourceBody,oldReference,newReference;
                   bool kernelWitnessVerified=false,independentlyApproved=false;};
struct Sheet {std::string id,revision,sourceRevision;
              bool savedSourceCurrent=false;bool geometryVerified=false;
              std::vector<Annotation> annotations;};
struct Result {std::vector<std::string> blockers,reattachedAnnotations;
               bool readyForUnissuedReview=false;};
inline bool inspect(const std::vector<Sheet>& sheets,Result* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||sheets.empty()||sheets.size()>256)return fail("Invalid drawing inventory.");
    std::set<std::string> ids;Result next;
    for(const auto& sheet:sheets){
        if(sheet.id.empty()||!ids.insert(sheet.id).second||sheet.revision.empty()||
           sheet.sourceRevision.empty()||sheet.annotations.size()>4096)
            return fail("Invalid or repeated drawing sheet.");
        if(!sheet.savedSourceCurrent||!sheet.geometryVerified||
           sheet.revision!=sheet.sourceRevision)
            next.blockers.push_back(sheet.id+": saved source or revision stale.");
        std::set<std::string> annotationIds,targets;
        for(const auto& a:sheet.annotations){
            if(a.id.empty()||a.sourceBody.empty()||a.oldReference.empty()||
               !annotationIds.insert(a.id).second)
                return fail("Invalid or duplicate saved drawing annotation.");
            if(a.oldReference==a.newReference){
                if(!a.kernelWitnessVerified)
                    next.blockers.push_back(sheet.id+"/"+a.id+": unchanged reference not verified.");
            }else if(a.newReference.empty()||!a.kernelWitnessVerified||!a.independentlyApproved){
                next.blockers.push_back(sheet.id+"/"+a.id+": ambiguous or unapproved reference replacement.");
            }else if(!targets.insert(a.sourceBody+"/"+a.newReference).second){
                next.blockers.push_back(sheet.id+"/"+a.id+": multiple annotations reattached to one reference.");
            }else next.reattachedAnnotations.push_back(sheet.id+"/"+a.id);
        }
    }
    next.readyForUnissuedReview=next.blockers.empty();
    *output=std::move(next);if(error)error->clear();return true;
}
} // namespace cad::drawing30
