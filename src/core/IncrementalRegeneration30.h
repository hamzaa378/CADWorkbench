#pragma once
// Sprint 30: memory-budgeted incremental regeneration. This plan does not
// execute geometry or mutate a CAD document. A caller must stage/validate all
// artifacts before a single transaction; cancellation invalidates the plan.
#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::incremental30 {
struct Node {std::string id,revision;std::vector<std::string> parents;
             std::size_t estimatedBytes=0;bool cached=false;};
struct CacheEntry {std::string id,revision;std::size_t bytes=0;std::size_t lastUse=0;bool pinned=false;};
struct Plan {std::vector<std::string> rebuildOrder,keepCache,evictCache,diagnostics;
             std::size_t estimatedPeakBytes=0;bool ready=false;};
inline bool plan(const std::vector<Node>& nodes,const std::vector<std::string>& edited,
                 const std::vector<CacheEntry>& cache,std::size_t availableBytes,
                 const bool* cancelled,Plan* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||nodes.empty()||nodes.size()>16384||cache.size()>16384||
       edited.empty()||edited.size()>nodes.size()||availableBytes==0)
        return fail("Invalid graph, edit set or memory budget.");
    std::map<std::string,Node> graph;
    for(const auto& n:nodes){
        if(n.id.empty()||n.id.size()>128||n.revision.empty()||
           n.estimatedBytes==0||n.estimatedBytes>availableBytes||
           !graph.emplace(n.id,n).second)return fail("Invalid, duplicate or oversized feature.");
    }
    std::map<std::string,std::set<std::string>> children;
    std::map<std::string,std::size_t> indegree;
    for(const auto& [id,n]:graph){
        std::set<std::string> parents;
        for(const auto& parent:n.parents)
            if(parent==id||!graph.contains(parent)||!parents.insert(parent).second)
                return fail("Missing, repeated or self-referencing feature parent.");
        indegree[id]=parents.size();
        for(const auto& parent:parents)children[parent].insert(id);
    }
    std::set<std::string> ready;
    for(const auto& [id,count]:indegree)if(!count)ready.insert(id);
    std::vector<std::string> order;
    while(!ready.empty()){
        if(cancelled&&*cancelled)return fail("Incremental rebuild cancelled before staging.");
        const auto id=*ready.begin();ready.erase(ready.begin());order.push_back(id);
        for(const auto& child:children[id])if(!--indegree[child])ready.insert(child);
    }
    if(order.size()!=graph.size())return fail("Feature dependency cycle detected.");
    std::set<std::string> affected;
    for(const auto& id:edited){if(!graph.contains(id)||!affected.insert(id).second)
        return fail("Edited feature missing or repeated.");}
    for(const auto& id:order)
        for(const auto& parent:graph.at(id).parents)
            if(affected.contains(parent))affected.insert(id);
    std::set<std::string> seenCache;
    struct Evict {std::string id;std::size_t lastUse,bytes;};
    std::vector<Evict> candidates;
    std::size_t pinnedBytes=0,retainedBytes=0;
    Plan next;
    for(const auto& item:cache){
        if(item.id.empty()||!seenCache.insert(item.id).second||!graph.contains(item.id)||
           item.revision.empty()||item.bytes==0||item.bytes>availableBytes)
            return fail("Invalid or stale cache inventory.");
        const bool reusable=graph.at(item.id).revision==item.revision&&!affected.contains(item.id);
        if(!reusable){next.evictCache.push_back(item.id);continue;}
        if(item.pinned){
            if(item.bytes>availableBytes-pinnedBytes)return fail("Pinned cache exceeds budget.");
            pinnedBytes+=item.bytes;
        }else candidates.push_back({item.id,item.lastUse,item.bytes});
        next.keepCache.push_back(item.id);retainedBytes+=item.bytes;
    }
    std::size_t maxArtifact=0;
    for(const auto& id:order)if(affected.contains(id)){
        next.rebuildOrder.push_back(id);
        maxArtifact=std::max(maxArtifact,graph.at(id).estimatedBytes);
    }
    if(maxArtifact>availableBytes-pinnedBytes)return fail("Not enough memory for an atomic feature staging step.");
    std::sort(candidates.begin(),candidates.end(),[](const Evict& a,const Evict& b){
        return a.lastUse<b.lastUse||(a.lastUse==b.lastUse&&a.id<b.id);});
    while(retainedBytes>availableBytes-maxArtifact){
        if(candidates.empty())return fail("Pinned or in-use cache prevents bounded rebuild.");
        const auto item=candidates.front();candidates.erase(candidates.begin());
        next.evictCache.push_back(item.id);
        next.keepCache.erase(std::remove(next.keepCache.begin(),next.keepCache.end(),item.id),next.keepCache.end());
        retainedBytes-=item.bytes;
    }
    next.estimatedPeakBytes=retainedBytes+maxArtifact;
    next.ready=true;
    if(cancelled&&*cancelled)return fail("Incremental rebuild cancelled before plan publication.");
    *output=std::move(next);if(error)error->clear();return true;
}
} // namespace cad::incremental30
