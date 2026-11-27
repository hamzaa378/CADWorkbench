#pragma once
// Sprint 25: end-to-end drawing/inspection handoff trace on actual saved
// body and sheet inventories. Gate remains READ_ONLY/UNISSUED. A body geometry
// edit never silently inherits a drawing or inspection result from its parent.
#include "ProductionChangeImpact.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::production {
struct DrawingInspectionEvidence {
    std::string evidenceId,bodyId,geometryToken;
    std::string sheetId,sheetContentToken;
    std::string instrumentId,inspectorId;
};
struct FabricationTraceResult {
    std::vector<std::string> affectedBodies,affectedSheets,blockers;
    bool readyForUnissuedReview=false;
};
inline bool reviewDrawingToFabricationTrace(
    const std::vector<BodyRecord>& before,const std::vector<BodyRecord>& after,
    const std::vector<SheetRecord>& priorSheets,const std::vector<SheetRecord>& currentSheets,
    const std::vector<DrawingInspectionEvidence>& inspection,
    const std::vector<std::string>& acknowledgedSheetIds,
    FabricationTraceResult* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||inspection.size()>4096||acknowledgedSheetIds.size()>4096)
        return fail("Invalid drawing-fabrication evidence budget.");
    ChangeImpactReport impact;
    if(!analyzeProductionChange(before,after,priorSheets,currentSheets,&impact,error))return false;
    FabricationTraceResult pending;
    std::map<std::string,BodyRecord> byId;
    for(const auto& body:after)byId.emplace(body.id,body);
    std::map<std::string,SheetRecord> sheets,oldDrawingMap;
    for(const auto& s:currentSheets)sheets.emplace(s.sheetId,s);
    for(const auto& s:priorSheets)oldDrawingMap.emplace(s.sheetId,s);
    std::set<std::string> affected,affectedSheets,acknowledged,inspected,seenIds;
    for(const auto& body:impact.bodies)
        if(body.geometryChanged||body.metadataChanged||body.kind==ImpactKind::DownstreamRebuild)
            if(byId.contains(body.id))affected.insert(body.id);
    for(const auto& id:impact.affectedDrawingSheets)affectedSheets.insert(id);
    for(const auto& id:acknowledgedSheetIds){
        if(id.empty()||!acknowledged.insert(id).second)
            return fail("Duplicate or invalid drawing review acknowledgement.");
    }
    if(acknowledged!=affectedSheets)
        pending.blockers.push_back("Drawing acknowledgement set differs from exact affected drawing set.");
    for(const auto& id:affected){
        bool hasSheet=false;
        for(const auto& [sid,s]:sheets)if(std::find(s.sourceIds.begin(),s.sourceIds.end(),id)!=s.sourceIds.end()){
            hasSheet=true;
            if(!s.sourcesCurrent||s.contentToken.empty()||!s.staleAnnotationIds.empty())
                pending.blockers.push_back("Stale drawing source or annotation for affected body: "+sid);
            if(oldDrawingMap.contains(sid)&&oldDrawingMap.at(sid).contentToken==s.contentToken)
                pending.blockers.push_back("Changed body still uses its previous drawing revision: "+sid);
        }
        if(!hasSheet)pending.blockers.push_back("Affected part has no saved drawing: "+id);
    }
    for(const auto& sample:inspection){
        if(sample.evidenceId.empty()||sample.evidenceId.size()>128||
           sample.instrumentId.empty()||sample.inspectorId.empty()||
           sample.sheetId.empty()||sample.bodyId.empty()||
           !seenIds.insert(sample.evidenceId).second)
            return fail("Missing, oversized or duplicated inspection provenance identity.");
        if(!affected.contains(sample.bodyId)||!byId.contains(sample.bodyId)||
           !sheets.contains(sample.sheetId))
            return fail("Inspection evidence does not reference an affected saved part and drawing.");
        const auto& body=byId.at(sample.bodyId);
        const auto& sheet=sheets.at(sample.sheetId);
        if(body.geometryToken!=sample.geometryToken||sheet.contentToken!=sample.sheetContentToken||
           std::find(sheet.sourceIds.begin(),sheet.sourceIds.end(),body.id)==sheet.sourceIds.end())
            return fail("Inspection evidence is stale or refers to a different drawing source.");
        inspected.insert(sample.bodyId);
    }
    for(const auto& id:affected)if(!inspected.contains(id))
        pending.blockers.push_back("Missing inspection evidence for changed part: "+id);
    pending.blockers.insert(pending.blockers.end(),impact.blockingIssues.begin(),impact.blockingIssues.end());
    pending.affectedBodies.assign(affected.begin(),affected.end());
    pending.affectedSheets.assign(affectedSheets.begin(),affectedSheets.end());
    pending.readyForUnissuedReview=pending.blockers.empty();
    *output=std::move(pending);if(error)error->clear();
    return true;
}
} // namespace cad::production
