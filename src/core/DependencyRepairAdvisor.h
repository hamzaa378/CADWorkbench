#pragma once
// Sprint 28: deterministic non-mutating rebuild-failure triage. Recommendations
// never edit features or guess topology. Designed to help the engineer fix the
// FIRST causal fault rather than presenting dozens of unrelated downstream errors.
#include "FeatureDependencyPlan.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::repair28 {
enum class Kind { DuplicateId, InvalidFeature, InvalidParameter, MissingParent,
    ForwardParent, SelfReference, DependencyCycle, MissingSource, UnverifiedSource,
    GeometryFailure, DownstreamBlocked, MissingCache };
struct Issue {
    Kind kind=Kind::InvalidFeature;
    std::string feature,trigger,action;
    std::vector<std::string> affected;
};
struct Report {
    std::vector<Issue> issues;
    std::vector<std::string> rebuildOrder;
    std::vector<std::string> blockedFeatures;
    bool graphValid=false;
    bool requiresManualIntervention=false;
};
inline const char* kindName(Kind v){
    switch(v){
    case Kind::DuplicateId:return "DUPLICATE_ID";case Kind::InvalidFeature:return "INVALID_FEATURE";
    case Kind::InvalidParameter:return "INVALID_PARAMETER";case Kind::MissingParent:return "MISSING_PARENT";
    case Kind::ForwardParent:return "FORWARD_PARENT";case Kind::SelfReference:return "SELF_REFERENCE";
    case Kind::DependencyCycle:return "DEPENDENCY_CYCLE";case Kind::MissingSource:return "MISSING_SOURCE";
    case Kind::UnverifiedSource:return "UNVERIFIED_SOURCE";case Kind::GeometryFailure:return "GEOMETRY_FAILURE";
    case Kind::DownstreamBlocked:return "DOWNSTREAM_BLOCKED";case Kind::MissingCache:return "MISSING_CACHE";
    }return "UNKNOWN";
}
struct FailedBuild {std::string feature,detail;};
// Graph may be malformed. Report remains diagnostic, never an authorization to
// compute or commit; existing feature planner still owns build validation.
inline bool diagnose(const std::vector<dependency::FeatureRecord>& graph,
    const std::vector<dependency::SourceRevision>& sources,
    const std::vector<FailedBuild>& failed,
    const std::vector<std::string>& unavailableCaches,
    Report* output){
    if(!output)return false;
    Report report;
    if(graph.empty()||graph.size()>4096||sources.size()>4096||failed.size()>4096||
       unavailableCaches.size()>4096)return false;
    std::map<std::string,std::size_t> indices;
    std::set<std::string> sourceIds;
    for(const auto& s:sources){
        if(s.name.empty()||s.name.size()>128||!sourceIds.insert(s.name).second)return false;
    }
    for(std::size_t i=0;i<graph.size();++i){
        const auto& node=graph[i];
        if(node.id.empty()||node.id.size()>128){
            report.issues.push_back({Kind::InvalidFeature,node.id,"","Assign a nonempty stable feature ID.",{node.id}});
        }else if(!indices.emplace(node.id,i).second){
            report.issues.push_back({Kind::DuplicateId,node.id,"","Rename duplicate feature identities before rebuilding.",{node.id}});
        }
    }
    std::map<std::string,std::set<std::string>> dependents;
    std::map<std::string,std::vector<std::string>> parents;
    for(std::size_t i=0;i<graph.size();++i){
        const auto& node=graph[i];
        if(node.type.empty()||node.type.size()>128)
            report.issues.push_back({Kind::InvalidFeature,node.id,"","Restore a supported feature operation.",{node.id}});
        std::set<std::string> parameters;
        for(const auto& p:node.parameters){
            if(p.first.empty()||p.first.size()>128||!std::isfinite(p.second)||
               !parameters.insert(p.first).second){
                report.issues.push_back({Kind::InvalidParameter,node.id,p.first,
                    "Correct duplicate, empty or nonfinite feature parameters.",{node.id}});break;
            }
        }
        auto inputs=node.inputs;
        if(inputs.empty())inputs={i ? graph[i-1].id : "@base"};
        std::set<std::string> unique;
        for(const auto& input:inputs){
            if(input.empty()||!unique.insert(input).second){
                report.issues.push_back({Kind::InvalidFeature,node.id,input,
                    "Correct missing or duplicate input references.",{node.id}});continue;
            }
            if(input=="@base")continue;
            if(input.rfind("@source:",0)==0){
                const auto key=input.substr(8);
                if(!sourceIds.contains(key))report.issues.push_back({Kind::MissingSource,node.id,input,
                    "Restore the external source or explicitly retarget its sketch/body reference.",{node.id}});
                else{
                    const auto it=std::find_if(sources.begin(),sources.end(),[&](const auto& x){return x.name==key;});
                    if(it!=sources.end()&&it->geometryRevision.empty())
                        report.issues.push_back({Kind::UnverifiedSource,node.id,input,
                            "Rebuild the source and capture a verified geometry revision token.",{node.id}});
                }
                continue;
            }
            parents[node.id].push_back(input);
            dependents[input].insert(node.id);
            if(input==node.id){
                report.issues.push_back({Kind::SelfReference,node.id,input,
                    "Remove the self-referential feature input.",{node.id}});continue;
            }
            const auto old=indices.find(input);
            if(old==indices.end())report.issues.push_back({Kind::MissingParent,node.id,input,
                "Restore the deleted upstream feature or manually re-select the intended parent.",{node.id}});
            else if(old->second>=i)report.issues.push_back({Kind::ForwardParent,node.id,input,
                "Move the parent before its consumer or rewire the dependency graph.",{node.id}});
        }
    }
    // DFS reports cycles even in malformed graphs whose forward links are invalid.
    std::map<std::string,int> state;
    std::set<std::string> cycleNodes;
    std::vector<std::string> stack;
    std::function<void(const std::string&)> visit=[&](const std::string& id){
        state[id]=1;stack.push_back(id);
        for(const auto& p:parents[id]){
            if(!indices.contains(p))continue;
            if(state[p]==0)visit(p);
            else if(state[p]==1){
                const auto it=std::find(stack.begin(),stack.end(),p);
                for(auto cur=it;cur!=stack.end();++cur)cycleNodes.insert(*cur);
            }
        }
        stack.pop_back();state[id]=2;
        report.rebuildOrder.push_back(id);
    };
    for(const auto& node:graph)if(!state[node.id])visit(node.id);
    for(const auto& id:cycleNodes)report.issues.push_back({Kind::DependencyCycle,id,id,
        "Remove the cycle; do not guess which dependent input should be reattached.",{id}});
    std::set<std::string> cacheIds(unavailableCaches.begin(),unavailableCaches.end());
    std::set<std::string> failedIds;
    for(const auto& f:failed){
        if(f.feature.empty()||!indices.contains(f.feature))return false;
        failedIds.insert(f.feature);
        report.issues.push_back({Kind::GeometryFailure,f.feature,f.detail,
            "Inspect the feature inputs, operation parameters and exact OCCT failure; retry in a detached rebuild.",{f.feature}});
    }
    for(const auto& id:cacheIds){
        if(!indices.contains(id))return false;
        report.issues.push_back({Kind::MissingCache,id,id,
            "Recompute this feature from verified parents; do not trust the stale cached B-rep.",{id}});
    }
    // All upstream faults propagate transitively, even through joined branches.
    std::set<std::string> blocked;
    for(const auto& issue:report.issues)if(indices.contains(issue.feature))blocked.insert(issue.feature);
    std::set<std::string> frontier=blocked;
    while(!frontier.empty()){
        const auto item=*frontier.begin();frontier.erase(frontier.begin());
        for(const auto& child:dependents[item]){
            if(blocked.insert(child).second)frontier.insert(child);
        }
    }
    for(auto& issue:report.issues){
        std::set<std::string> affected{issue.feature};
        std::set<std::string> queue{issue.feature};
        while(!queue.empty()){
            const auto here=*queue.begin();queue.erase(queue.begin());
            for(const auto& child:dependents[here])if(affected.insert(child).second)queue.insert(child);
        }
        issue.affected.assign(affected.begin(),affected.end());
    }
    for(const auto& node:graph)if(blocked.contains(node.id))report.blockedFeatures.push_back(node.id);
    report.graphValid=std::none_of(report.issues.begin(),report.issues.end(),[](const Issue& i){
        return i.kind!=Kind::GeometryFailure&&i.kind!=Kind::MissingCache;
    });
    report.requiresManualIntervention=!report.issues.empty();
    *output=std::move(report);
    return true;
}
} // namespace cad::repair28
