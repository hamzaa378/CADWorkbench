#pragma once
// Sprint 31: execute the Sprint 30 dependency plan with bounded staging and
// all-or-nothing publication. Kernel-specific adapters own OCCT artifacts.
// No partially rebuilt artifact or cache change escapes a failed evaluation.
#include "IncrementalRegeneration30.h"
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::atomic31 {
struct Artifact {std::string id,revision,provenance;std::size_t bytes=0;
                 bool operator==(const Artifact&) const = default;};
struct Receipt {std::vector<std::string> rebuilt,reused,evicted;std::size_t stagedBytes=0,retainedBytes=0;bool committed=false;};
using Builder=std::function<bool(const incremental30::Node&,const std::map<std::string,Artifact>&,
                                 Artifact*,std::string*)>;
// On failure cache, output receipt and every caller-visible artifact remain untouched.
// Builder must not mutate external state: OCCT callers must construct detached shapes.
inline bool execute(const std::vector<incremental30::Node>& nodes,
                    const std::vector<std::string>& edited,
                    const std::vector<incremental30::CacheEntry>& inventory,
                    const std::map<std::string,Artifact>& available,
                    std::size_t budgetBytes,const bool* cancelled,
                    const Builder& builder,std::map<std::string,Artifact>* committed,
                    Receipt* result,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!committed||!result||!builder)return fail("Missing transaction output or builder.");
    incremental30::Plan planned;std::string detail;
    if(!incremental30::plan(nodes,edited,inventory,budgetBytes,cancelled,&planned,&detail))
        return fail(detail);
    std::map<std::string,incremental30::Node> graph;
    for(const auto& n:nodes)graph.emplace(n.id,n);
    std::map<std::string,Artifact> staged;
    Receipt receipt;
    std::set<std::string> keep(planned.keepCache.begin(),planned.keepCache.end());
    for(const auto& id:planned.keepCache){
        const auto found=available.find(id);
        if(found==available.end()||found->second.id!=id||
           found->second.revision!=graph.at(id).revision||
           found->second.provenance.empty()||found->second.bytes==0)
            return fail("Cache contains an unverified or missing artifact: "+id);
        const auto item=std::find_if(inventory.begin(),inventory.end(),
            [&](const incremental30::CacheEntry& e){return e.id==id;});
        if(item==inventory.end()||item->bytes!=found->second.bytes)
            return fail("Cached artifact size disagrees with its inventory.");
        if(found->second.bytes>budgetBytes-receipt.retainedBytes)
            return fail("Retained cache exceeds memory budget.");
        receipt.retainedBytes+=found->second.bytes;
        staged.emplace(id,found->second);
        receipt.reused.push_back(id);
    }
    for(const auto& id:planned.rebuildOrder){
        if(cancelled&&*cancelled)return fail("Rebuild cancelled before publication.");
        const auto& node=graph.at(id);
        for(const auto& parent:node.parents)
            if(!staged.contains(parent))return fail("Missing dependency artifact: "+parent);
        Artifact candidate;
        if(!builder(node,staged,&candidate,&detail))
            return fail("Feature "+id+" failed: "+detail);
        if(candidate.id!=id||candidate.revision!=node.revision||
           candidate.provenance.empty()||candidate.bytes==0||
           candidate.bytes>node.estimatedBytes)
            return fail("Builder returned untrusted artifact for "+id);
        if(candidate.bytes>budgetBytes-receipt.retainedBytes||
           receipt.stagedBytes>budgetBytes-receipt.retainedBytes-candidate.bytes)
            return fail("Atomic staged B-rep cache exceeds configured memory budget.");
        receipt.stagedBytes+=candidate.bytes;
        receipt.rebuilt.push_back(id);
        staged.emplace(id,std::move(candidate));
    }
    if(cancelled&&*cancelled)return fail("Rebuild cancelled before atomic publication.");
    receipt.evicted=planned.evictCache;
    receipt.committed=true;
    // A single swap publishes artifacts only after all builders validate.
    committed->swap(staged);
    *result=std::move(receipt);
    if(error)error->clear();
    return true;
}
} // namespace cad::atomic31
