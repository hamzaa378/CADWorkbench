#pragma once
// Sprint 27 — stable authoring identities for editable constrained sketches.
// This is NOT an OCCT face/edge persistent-name resolver: ID and connectivity
// continuity only. Any split, merge, type change or lost authored entity
// requires independent topology review before a downstream B-rep reference
// can be reattached.
#include <map>
#include <set>
#include <string>
#include <vector>

namespace cad::sketch_topology {
struct Entity {
    std::string id;
    std::string kind; // point, segment, arc, spline, circle
    std::vector<std::string> anchors; // exact referenced point IDs
};
struct Ledger {
    std::vector<Entity> oldEntities;
    std::vector<Entity> newEntities;
    std::vector<std::string> oldBoundary;
    std::vector<std::string> newBoundary;
};
struct Resolution {
    std::vector<std::string> survivingSketchEntityIds;
    bool occtSubshapeWitnessesValidated=false; // NEVER inferred from sketch IDs
};
inline bool validate(const Ledger& input, Resolution* output, std::string* error=nullptr) {
    const auto fail=[&](const char* message) {
        if(error)*error=message;
        return false;
    };
    if(!output||input.oldEntities.empty()||input.oldEntities.size()>4096||
       input.newEntities.empty()||input.newEntities.size()>4096||
       input.oldBoundary.empty()||input.oldBoundary.size()>4096||
       input.newBoundary.size()>4096)
        return fail("Missing or oversized sketch topology ledger.");
    auto index=[&](const std::vector<Entity>& items,
                   std::map<std::string,Entity>* result)->bool {
        std::set<std::string> points;
        for(const auto& item:items){
            if(item.id.empty()||item.id.size()>128||item.anchors.size()>4||
               (item.kind!="point"&&item.kind!="segment"&&item.kind!="arc"&&
                item.kind!="spline"&&item.kind!="circle")||
               !result->emplace(item.id,item).second)return false;
            if(item.kind=="point") {
                if(!item.anchors.empty())return false;
                points.insert(item.id);
            }
        }
        for(const auto& item:items){
            const auto expected=item.kind=="point"?0U:item.kind=="segment"?2U:
                item.kind=="arc"?3U:item.kind=="spline"?4U:1U;
            if(item.anchors.size()!=expected)return false;
            std::set<std::string> unique;
            for(const auto& anchor:item.anchors)
                if(!points.contains(anchor)||!unique.insert(anchor).second)return false;
        }
        return true;
    };
    std::map<std::string,Entity> before,after;
    if(!index(input.oldEntities,&before)||!index(input.newEntities,&after))
        return fail("Duplicate IDs, dangling anchors or invalid sketch entity geometry.");
    // A topologically modified sketch cannot silently retain old references.
    if(before.size()!=after.size())return fail("Sketch entity split, merge, addition or deletion requires review.");
    for(const auto& [id,oldEntity]:before){
        const auto it=after.find(id);
        if(it==after.end()||it->second.kind!=oldEntity.kind||
           it->second.anchors!=oldEntity.anchors)
            return fail("Changed sketch entity type/connectivity or missing persistent ID.");
    }
    if(input.oldBoundary!=input.newBoundary)
        return fail("Boundary route changed: explicit topology reassociation required.");
    std::set<std::string> used;
    for(const auto& boundaryId:input.newBoundary){
        const auto it=after.find(boundaryId);
        if(it==after.end()||it->second.kind!="point"||!used.insert(boundaryId).second)
            return fail("Boundary uses missing or duplicate sketch point IDs.");
    }
    Resolution candidate;
    for(const auto& [id,entity]:before)candidate.survivingSketchEntityIds.push_back(id);
    *output=std::move(candidate);
    if(error)error->clear();
    return true;
}
} // namespace cad::sketch_topology
