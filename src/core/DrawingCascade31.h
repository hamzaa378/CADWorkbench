#pragma once
// Sprint 31: prevent a geometry-edit review from being interpreted as a
// drawing approval. Report per-sheet and per-annotation obligations precisely.
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::drawing31 {
struct Annotation {std::string id,sourceId,oldToken,currentToken;bool geometryWitnessVerified=false;
                   bool engineerApproved=false;};
struct Sheet {std::string id,revision,sourceToken,currentSourceToken;
              std::vector<Annotation> annotations;bool revisionAdvanced=false;};
struct Audit {std::vector<std::string> staleSheets,staleAnnotations,repairableAnnotations,
                 blockedAnnotations,diagnostics;bool readyForReview=false;};
inline bool evaluate(const std::vector<Sheet>& sheets,Audit* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& message){if(error)*error=message;return false;};
    if(!output||sheets.empty()||sheets.size()>512)return fail("Invalid drawing cascade inventory.");
    Audit next;std::set<std::string> ids;
    std::size_t count=0;
    for(const auto& sheet:sheets){
        if(sheet.id.empty()||sheet.revision.empty()||sheet.sourceToken.empty()||
           sheet.currentSourceToken.empty()||!ids.insert(sheet.id).second)
            return fail("Missing or duplicate drawing identity or revision.");
        const bool stale=sheet.sourceToken!=sheet.currentSourceToken;
        if(stale)next.staleSheets.push_back(sheet.id);
        if(stale&&!sheet.revisionAdvanced)
            next.diagnostics.push_back(sheet.id+": sheet revision must be advanced after source change.");
        std::set<std::string> local;
        for(const auto& mark:sheet.annotations){
            if(++count>16384||mark.id.empty()||mark.sourceId.empty()||mark.oldToken.empty()||
               mark.currentToken.empty()||!local.insert(mark.id).second)
                return fail("Invalid, duplicated, or excessive drawing annotations.");
            if(mark.oldToken==mark.currentToken)continue;
            const auto key=sheet.id+"/"+mark.id;
            next.staleAnnotations.push_back(key);
            if(mark.geometryWitnessVerified&&mark.engineerApproved&&sheet.revisionAdvanced)
                next.repairableAnnotations.push_back(key);
            else{
                next.blockedAnnotations.push_back(key);
                next.diagnostics.push_back(key+": new witness, approval and drawing revision are required.");
            }
        }
    }
    next.readyForReview=next.staleSheets.empty()&&next.staleAnnotations.empty();
    *output=std::move(next);if(error)error->clear();
    return true;
}
} // namespace cad::drawing31
