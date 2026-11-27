#pragma once
// Sprint 28. Multi-discipline change propagation over BEFORE/AFTER saved
// inventories. Read-only: no drawings are regenerated or approvals issued.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::cascade28 {
struct PartRecord {
    std::string id,geometryToken,partRevision,assemblyPath,definitionId;
    std::vector<std::string> dependsOn;
};
struct DrawingRecord {
    std::string id,revision,sourceGeometryToken;
    std::vector<std::string> sourceBodyIds;
};
struct Inventory {
    std::string designId;
    std::vector<PartRecord> parts;
    std::vector<DrawingRecord> drawings;
};
struct ChangedPart {
    std::string id,cause,oldToken,newToken,oldRevision,newRevision;
};
struct AffectedDrawing {
    std::string id,cause;
    std::vector<std::string> affectedParts;
    bool updatedRevision=false;
    bool sourceTokenCurrent=false;
};
struct Result {
    std::vector<ChangedPart> changedParts;
    std::vector<std::string> affectedAssemblies;
    std::vector<AffectedDrawing> affectedDrawings;
    std::vector<std::string> blockers;
    bool reviewRequired=false;
    bool readyForIndependentReview=false;
};
inline bool analyze(const Inventory& before,const Inventory& after,Result* output,
                    std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||before.designId.empty()||before.designId!=after.designId||
       before.parts.size()>8192||after.parts.size()>8192||
       before.drawings.size()>4096||after.drawings.size()>4096)
        return fail("Invalid paired engineering-document identity or inventory bounds.");
    auto indexParts=[&](const Inventory& inv,std::map<std::string,PartRecord>& dest){
        for(const auto& part:inv.parts){
            if(part.id.empty()||part.id.size()>128||part.geometryToken.empty()||
               part.geometryToken.size()>256||part.partRevision.size()>128||
               !dest.emplace(part.id,part).second)return false;
        }return true;
    };
    std::map<std::string,PartRecord> oldParts,newParts;
    if(!indexParts(before,oldParts)||!indexParts(after,newParts))return fail("Invalid or duplicate body identity.");
    auto indexDrawings=[&](const Inventory& inv,std::map<std::string,DrawingRecord>& dest){
        for(const auto& drawing:inv.drawings){
            if(drawing.id.empty()||drawing.id.size()>128||drawing.revision.size()>128||
               drawing.sourceBodyIds.empty()||drawing.sourceBodyIds.size()>8192||
               !dest.emplace(drawing.id,drawing).second)return false;
            std::set<std::string> sources;
            for(const auto& body:drawing.sourceBodyIds)
                if(body.empty()||!sources.insert(body).second)return false;
        }return true;
    };
    std::map<std::string,DrawingRecord> oldDraw,newDraw;
    if(!indexDrawings(before,oldDraw)||!indexDrawings(after,newDraw))return fail("Invalid or duplicate drawing identity.");
    Result next;
    std::set<std::string> changed;
    std::set<std::string> assemblies;
    auto registerChange=[&](const std::string& id,const std::string& kind,
                            const PartRecord* old,const PartRecord* now){
        const std::string oldToken=old?old->geometryToken:"";
        const std::string newToken=now?now->geometryToken:"";
        const std::string oldRevision=old?old->partRevision:"";
        const std::string newRevision=now?now->partRevision:"";
        next.changedParts.push_back({id,kind,oldToken,newToken,oldRevision,newRevision});
        changed.insert(id);
        if(old&&!old->assemblyPath.empty())assemblies.insert(old->assemblyPath);
        if(now&&!now->assemblyPath.empty())assemblies.insert(now->assemblyPath);
        if(old&&now&&old->geometryToken!=now->geometryToken&&old->partRevision==now->partRevision)
            next.blockers.push_back("Part "+id+" changed geometry without revision increment.");
    };
    for(const auto& [id,part]:oldParts){
        const auto now=newParts.find(id);
        if(now==newParts.end())registerChange(id,"REMOVED",&part,nullptr);
        else if(part.geometryToken!=now->second.geometryToken||
                part.partRevision!=now->second.partRevision||
                part.assemblyPath!=now->second.assemblyPath||
                part.definitionId!=now->second.definitionId)
            registerChange(id,"MODIFIED",&part,&now->second);
    }
    for(const auto& [id,part]:newParts)if(!oldParts.contains(id))
        registerChange(id,"ADDED",nullptr,&part);
    // Trace linked-body DAG edges from changed roots. A dependent retaining
    // the previous geometry token after an upstream change needs attention.
    std::map<std::string,std::set<std::string>> linkedChildren;
    for(const auto& [id,part]:newParts){
        std::set<std::string> unique;
        for(const auto& source:part.dependsOn){
            if(source.empty()||source==id||!unique.insert(source).second)
                return fail("Invalid or duplicate linked-body dependency.");
            if(!newParts.contains(source))
                next.blockers.push_back("Part "+id+" references missing source body "+source+".");
            linkedChildren[source].insert(id);
        }
    }
    std::set<std::string> frontier=changed;
    std::set<std::string> affected=changed;
    while(!frontier.empty()){
        const auto source=*frontier.begin();frontier.erase(frontier.begin());
        for(const auto& target:linkedChildren[source]){
            if(!affected.insert(target).second)continue;
            frontier.insert(target);
            if(!changed.contains(target)){
                const auto& body=newParts.at(target);
                registerChange(target,"DEPENDENT_REVIEW",oldParts.contains(target)?&oldParts.at(target):nullptr,&body);
                next.blockers.push_back("Linked body "+target+" requires verified recomputation after "+source+" changed.");
            }
        }
    }
    // Shared definition occurrences are all affected if any member changed.
    std::set<std::string> definitions;
    for(const auto& id:changed){
        if(oldParts.contains(id)&&!oldParts.at(id).definitionId.empty())
            definitions.insert(oldParts.at(id).definitionId);
        if(newParts.contains(id)&&!newParts.at(id).definitionId.empty())
            definitions.insert(newParts.at(id).definitionId);
    }
    for(const auto& [id,part]:oldParts)
        if(definitions.contains(part.definitionId)&&!part.definitionId.empty()&&
           !part.assemblyPath.empty())assemblies.insert(part.assemblyPath);
    for(const auto& [id,part]:newParts)
        if(definitions.contains(part.definitionId)&&!part.definitionId.empty()&&
           !part.assemblyPath.empty())assemblies.insert(part.assemblyPath);
    next.affectedAssemblies.assign(assemblies.begin(),assemblies.end());
    std::set<std::string> allSheets;
    for(const auto& [id,_]:oldDraw)allSheets.insert(id);
    for(const auto& [id,_]:newDraw)allSheets.insert(id);
    for(const auto& id:allSheets){
        const auto old=oldDraw.find(id),now=newDraw.find(id);
        const auto* current=now==newDraw.end()?nullptr:&now->second;
        const auto* prior=old==oldDraw.end()?nullptr:&old->second;
        std::set<std::string> sources;
        if(prior)sources.insert(prior->sourceBodyIds.begin(),prior->sourceBodyIds.end());
        if(current)sources.insert(current->sourceBodyIds.begin(),current->sourceBodyIds.end());
        std::vector<std::string> impacted;
        for(const auto& part:sources)if(changed.contains(part))impacted.push_back(part);
        const bool sourcesChanged=prior&&current&&
            (prior->sourceBodyIds!=current->sourceBodyIds||
             prior->sourceGeometryToken!=current->sourceGeometryToken);
        if(impacted.empty()&&!sourcesChanged&&prior&&current)continue;
        AffectedDrawing change;
        change.id=id;
        change.cause=!prior?"ADDED":!current?"REMOVED":sourcesChanged?"SOURCE_CHANGED":"PART_CHANGED";
        change.affectedParts=std::move(impacted);
        change.updatedRevision=prior&&current&&prior->revision!=current->revision;
        // A drawing with several source parts may have a combined geometry token
        // not individually equal to any part token. Only a strict unchanged
        // source list + old/new source fingerprint comparison is possible here.
        // The native SceneDocument adapter must verify the real source status.
        change.sourceTokenCurrent=current&&!current->sourceGeometryToken.empty()&&
            (!prior||current->sourceGeometryToken!=prior->sourceGeometryToken);
        if(!current)next.blockers.push_back("Drawing "+id+" removed: review required.");
        else if(prior&&!change.updatedRevision)
            next.blockers.push_back("Drawing "+id+" affected without an updated drawing revision.");
        if(!change.sourceTokenCurrent)
            next.blockers.push_back("Drawing "+id+" source geometry fingerprint is unchanged or absent; recapture required.");
        next.affectedDrawings.push_back(std::move(change));
    }
    next.reviewRequired=!next.changedParts.empty()||!next.affectedDrawings.empty();
    next.readyForIndependentReview=next.reviewRequired&&next.blockers.empty();
    *output=std::move(next);if(error)error->clear();return true;
}
} // namespace cad::cascade28
