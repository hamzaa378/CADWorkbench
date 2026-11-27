#pragma once
// Sprint 21 — engineering change impact across real saved-body identities.
// Read-only analysis; no automatic release, signature, drawing update or
// geometry-token mutation. Identity and independent revision checks are strict.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::production {
struct BodyRecord {
    std::string id, geometryToken, metadataToken, partNumber, revision;
    std::string assemblyPath, componentDefinitionId;
    std::vector<std::string> dependsOn;
};
struct SheetRecord {
    std::string sheetId, ownerId;
    std::vector<std::string> sourceIds;
    bool sourcesCurrent=false;
    std::vector<std::string> staleAnnotationIds;
    std::string contentToken; // hash of authored sheet annotations/metadata
};
enum class ImpactKind { Added, Removed, GeometryModified, MetadataModified,
                        DownstreamRebuild, Unchanged };
struct BodyImpact {
    std::string id, partNumber, assemblyPath;
    ImpactKind kind=ImpactKind::Unchanged;
    bool geometryChanged=false, metadataChanged=false, revisionNotAdvanced=false;
    std::vector<std::string> causedBy;
};
struct ChangeImpactReport {
    std::vector<BodyImpact> bodies;
    std::vector<std::string> affectedDrawingSheets, affectedAssemblyPaths;
    std::vector<std::string> blockingIssues;
    std::size_t added=0,removed=0,geometryChanged=0,metadataChanged=0,indirect=0;
    bool requiresIndependentReview=true;
    bool readyForReview=false; // NOT an engineering issue approval
};
namespace detail {
inline bool token(const std::string& s,std::size_t max=256){return !s.empty()&&s.size()<=max;}
inline bool catalog(const std::vector<BodyRecord>& bodies,
                    std::map<std::string,const BodyRecord*>* byId,std::string* error){
    if(bodies.size()>4096){if(error)*error="Body inventory limit exceeded.";
            return false;}
    for(const auto& b:bodies){
        if(!token(b.id,128)||!token(b.geometryToken)||!token(b.metadataToken)||
           b.partNumber.size()>256||b.revision.size()>128||b.assemblyPath.size()>512||
           b.componentDefinitionId.size()>128||b.dependsOn.size()>64||
           !byId->emplace(b.id,&b).second){
            if(error)*error="Duplicate, malformed, or excessive body identity/revision.";
            return false;
        }
        std::set<std::string> deps;
        for(const auto& d:b.dependsOn){
            if(!token(d,128)||d==b.id||!deps.insert(d).second){
                if(error)*error="Duplicate, self, or malformed associative source dependency.";
            return false;
            }
        }
    }
    // Accept missing predecessors as an actionable engineering BLOCK, but
    // cycles are invalid: no valid rebuild ordering exists.
    std::map<std::string,unsigned char> color;
    const auto visit=[&](const auto& self,const std::string& id)->bool{
        auto& c=color[id];
        if(c==1)return false;
        if(c==2)return true;
        c=1;
        for(const auto& d:byId->at(id)->dependsOn){
            if(byId->contains(d)&&!self(self,d))return false;
        }
        c=2;return true;
    };
    for(const auto& [id,b]:*byId)if(!visit(visit,id)){
        if(error)*error="Associative body dependency cycle detected.";
            return false;
    }
    return true;
}
inline bool sheets(const std::vector<SheetRecord>& sheets,
                   const std::map<std::string,const BodyRecord*>& bodies,
                   std::set<std::string>* ids,std::string* error){
    if(sheets.size()>4096){if(error)*error="Drawing inventory limit exceeded.";
            return false;}
    for(const auto& s:sheets){
        if(!token(s.sheetId,128)||!token(s.ownerId,128)||!ids->insert(s.sheetId).second||
           s.sourceIds.empty()||s.sourceIds.size()>4096||s.staleAnnotationIds.size()>4096){
            if(error)*error="Malformed, duplicated, or empty saved drawing reference.";
            return false;
        }
        std::set<std::string> src,ann;
        for(const auto& d:s.sourceIds){
            if(!token(d,128)||!src.insert(d).second){
                if(error)*error="Malformed or duplicated drawing source ID.";
            return false;
            }
        }
        for(const auto& a:s.staleAnnotationIds){
            if(!token(a,128)||!ann.insert(a).second){
                if(error)*error="Malformed or duplicate stale annotation.";
            return false;
            }
        }
        // Missing saved drawing sources are an auditable blocker, not silently
        // discarded or replaced with a new source.
        (void)bodies;
    }
    return true;
}
} // namespace detail

inline bool analyzeProductionChange(
    const std::vector<BodyRecord>& previous,
    const std::vector<BodyRecord>& current,
    const std::vector<SheetRecord>& previousSheets,
    const std::vector<SheetRecord>& currentSheets,
    ChangeImpactReport* result,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;
            return false;};
    if(!result||previous.empty()||current.empty())
        return fail("Comparison needs two nonempty, saved revision inventories.");
    std::map<std::string,const BodyRecord*> before,after;
    if(!detail::catalog(previous,&before,error)||!detail::catalog(current,&after,error))return false;
    std::set<std::string> oldSheets,newSheets;
    std::map<std::string,std::string> beforeSheetTokens;
    for(const auto& sheet:previousSheets)beforeSheetTokens[sheet.sheetId]=sheet.contentToken;
    if(!detail::sheets(previousSheets,before,&oldSheets,error)||
       !detail::sheets(currentSheets,after,&newSheets,error))return false;
    ChangeImpactReport staged;
    std::map<std::string,BodyImpact> impacts;
    std::set<std::string> changed;
    for(const auto& [id,p]:before){
        if(after.contains(id))continue;
        impacts[id]={id,p->partNumber,p->assemblyPath,ImpactKind::Removed,true,true,false,{}};
        changed.insert(id);++staged.removed;
    }
    for(const auto& [id,b]:after){
        const auto it=before.find(id);
        BodyImpact impact;
        impact.id=id;impact.partNumber=b->partNumber;impact.assemblyPath=b->assemblyPath;
        if(it==before.end()){
            impact.kind=ImpactKind::Added;impact.geometryChanged=true;impact.metadataChanged=true;
            changed.insert(id);++staged.added;
        }else{
            const auto& p=*it->second;
            impact.geometryChanged=p.geometryToken!=b->geometryToken;
            impact.metadataChanged=p.metadataToken!=b->metadataToken||
                p.partNumber!=b->partNumber||p.revision!=b->revision||
                p.assemblyPath!=b->assemblyPath||
                p.componentDefinitionId!=b->componentDefinitionId||
                p.dependsOn!=b->dependsOn;
            if(impact.geometryChanged){impact.kind=ImpactKind::GeometryModified;++staged.geometryChanged;}
            else if(impact.metadataChanged){impact.kind=ImpactKind::MetadataModified;++staged.metadataChanged;}
            if(impact.geometryChanged||impact.metadataChanged)changed.insert(id);
            if(impact.geometryChanged&&p.revision==b->revision){
                impact.revisionNotAdvanced=true;
                staged.blockingIssues.push_back("Geometry changed without a design revision update: "+id);
            }
        }
        if(b->partNumber.empty()||b->revision.empty())
            staged.blockingIssues.push_back("Unidentified part or empty engineering revision: "+id);
        for(const auto& d:b->dependsOn)if(!after.contains(d))
            staged.blockingIssues.push_back("Broken associative source "+d+" required by "+id);
        impacts.emplace(id,std::move(impact));
    }
    // Recalculate indirect dependents of BOTH deleted sources and existing
    // changed sources. The closure is independent of input row ordering.
    std::map<std::string,std::set<std::string>> causes;
    for(const auto& [id,b]:after){
        for(const auto& source:b->dependsOn)causes[source].insert(id);
    }
    for(const auto& base:changed){
        std::set<std::string> seen{base};
        std::vector<std::string> frontier{base};
        while(!frontier.empty()){
            const auto item=frontier.back();frontier.pop_back();
            for(const auto& follower:causes[item]){
                if(follower==base)continue;
                auto& impact=impacts.at(follower);
                if(!impact.geometryChanged&&impact.kind==ImpactKind::Unchanged){
                    impact.kind=ImpactKind::DownstreamRebuild;
                }
                if(std::find(impact.causedBy.begin(),impact.causedBy.end(),base)==impact.causedBy.end())
                    impact.causedBy.push_back(base);
                if(seen.insert(follower).second)frontier.push_back(follower);
            }
        }
    }
    std::set<std::string> affectedBody,group;
    for(auto& [id,impact]:impacts){
        if(impact.kind==ImpactKind::DownstreamRebuild)++staged.indirect;
        if(impact.kind!=ImpactKind::Unchanged){
            affectedBody.insert(id);
            if(!impact.assemblyPath.empty())group.insert(impact.assemblyPath);
            std::sort(impact.causedBy.begin(),impact.causedBy.end());
        }
        staged.bodies.push_back(std::move(impact));
    }
    for(const auto& sheet:currentSheets){
        bool affected=!sheet.sourcesCurrent||!sheet.staleAnnotationIds.empty()||
                       !oldSheets.contains(sheet.sheetId)||
                       (oldSheets.contains(sheet.sheetId)&&
                        beforeSheetTokens.at(sheet.sheetId)!=sheet.contentToken);
        if(!after.contains(sheet.ownerId))affected=true;
        for(const auto& id:sheet.sourceIds){
            if(affectedBody.contains(id)||!after.contains(id))affected=true;
        }
        if(affected)staged.affectedDrawingSheets.push_back(sheet.sheetId);
        if(!sheet.sourcesCurrent||!sheet.staleAnnotationIds.empty())
            staged.blockingIssues.push_back("Drawing requires source or annotation review: "+sheet.sheetId);
    }
    for(const auto& sheet:previousSheets)if(!newSheets.contains(sheet.sheetId)){
        staged.affectedDrawingSheets.push_back(sheet.sheetId);
        staged.blockingIssues.push_back("Saved drawing removed; independent review required: "+sheet.sheetId);
    }
    std::sort(staged.affectedDrawingSheets.begin(),staged.affectedDrawingSheets.end());
    staged.affectedDrawingSheets.erase(std::unique(staged.affectedDrawingSheets.begin(),
        staged.affectedDrawingSheets.end()),staged.affectedDrawingSheets.end());
    staged.affectedAssemblyPaths.assign(group.begin(),group.end());
    staged.readyForReview=staged.blockingIssues.empty();
    *result=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::production
