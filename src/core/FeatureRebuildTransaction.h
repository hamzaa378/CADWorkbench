#pragma once
// Sprint 20: immutable staged feature-output transaction. The callback MUST
// evaluate into isolated scratch storage and return an opaque immutable output
// identity, never mutate an active SceneDocument/B-rep. This is a backend
// transaction coordinator, not an OpenCascade executor or durable database.
#include "FeatureDependencyPlan.h"
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::dependency {
struct OutputIdentity {std::string featureId,outputToken;};
struct RebuildJournalEntry {std::string featureId;std::size_t wave=0;bool reused=false;std::string outputToken;};
struct StagedRebuild {
    std::vector<OutputIdentity> outputs;
    std::vector<RebuildJournalEntry> journal;
    std::size_t executedWaves=0,recomputed=0,reused=0;
};
// Inputs in callback contain source/feature REVISION or OUTPUT TOKENS, not
// OpenCascade TopoDS_Shape references. An empty output token is rejected.
using FeatureExecutor=std::function<bool(const FeatureRecord&,
    const std::vector<std::string>&,std::string*,std::string*)>;
using WaveCancel=std::function<bool(std::size_t)>;
inline bool stageFeatureRebuild(
    const std::vector<FeatureRecord>& previous,
    const std::vector<FeatureRecord>& proposed,
    const std::vector<OutputIdentity>& previousOutputs,
    const std::string& oldBase,const std::string& newBase,
    const std::vector<SourceRevision>& oldSources,
    const std::vector<SourceRevision>& newSources,
    const FeatureExecutor& executor,const WaveCancel& cancelled,
    StagedRebuild* out,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!out||!executor||previous.size()>4096||proposed.size()>4096||
       previousOutputs.size()!=previous.size())
        return fail("Transaction requires aligned cache entries, an executor and bounded features.");
    std::vector<bool> available;available.reserve(previous.size());
    std::set<std::string> ids;
    for(std::size_t i=0;i<previous.size();++i){
        const auto& entry=previousOutputs[i];
        if(entry.featureId!=previous[i].id||entry.outputToken.size()>256||
           !ids.insert(entry.featureId).second)
            return fail("Previous output identities must align uniquely with the old graph.");
        available.push_back(!entry.outputToken.empty());
    }
    ReusePlan plan;RebuildSchedule schedule;
    if(!planReuseAndScheduleWithSources(previous,proposed,available,
            oldBase,newBase,oldSources,newSources,&plan,&schedule,error))return false;
    std::map<std::string,std::string> newSourceTokens;
    for(const auto& src:newSources)newSourceTokens[src.name]=src.geometryRevision;
    std::map<std::string,std::string> resolved;
    StagedRebuild staged;
    staged.outputs.resize(proposed.size());
    staged.journal.reserve(proposed.size());
    staged.reused=static_cast<std::size_t>(plan.reused);
    staged.recomputed=static_cast<std::size_t>(plan.recomputed);
    for(std::size_t i=0;i<proposed.size();++i){
        staged.outputs[i].featureId=proposed[i].id;
        if(plan.previousIndex[i]<0)continue;
        const auto& previousIdentity=previousOutputs[static_cast<std::size_t>(plan.previousIndex[i])];
        staged.outputs[i].outputToken=previousIdentity.outputToken;
        resolved.emplace(proposed[i].id,previousIdentity.outputToken);
        staged.journal.push_back({proposed[i].id,0,true,previousIdentity.outputToken});
    }
    // For any computed feature, all predecessors must already have resolved
    // through an older committed output or an earlier staged wave.
    for(std::size_t waveIndex=0;waveIndex<schedule.waves.size();++waveIndex){
        if(cancelled&&cancelled(waveIndex))return fail("Rebuild cancelled before staged wave commit.");
        const auto& wave=schedule.waves[waveIndex];
        std::vector<OutputIdentity> waveOutputs;
        for(const auto index:wave.proposedIndices){
            const auto& node=proposed[index];
            std::vector<std::string> dependencies;
            const auto inputs=node.inputs.empty()?
                std::vector<std::string>{index==0?"@base":proposed[index-1].id}:node.inputs;
            for(const auto& input:inputs){
                if(input=="@base")dependencies.push_back(newBase);
                else if(input.rfind("@source:",0)==0){
                    const auto it=newSourceTokens.find(input.substr(8));
                    if(it==newSourceTokens.end())return fail("Missing external source in staged execution.");
                    dependencies.push_back(it->second);
                }else{
                    const auto it=resolved.find(input);
                    if(it==resolved.end())return fail("Rebuild wave depends on unfinished output.");
                    dependencies.push_back(it->second);
                }
            }
            std::string token,callbackError;
            if(!executor(node,dependencies,&token,&callbackError))
                return fail("Feature '"+node.id+"' failed: "+callbackError);
            if(token.empty()||token.size()>256)
                return fail("Feature '"+node.id+"' returned an invalid output token.");
            waveOutputs.push_back({node.id,token});
        }
        for(std::size_t k=0;k<wave.proposedIndices.size();++k){
            const auto index=wave.proposedIndices[k];
            staged.outputs[index]=waveOutputs[k];
            resolved[waveOutputs[k].featureId]=waveOutputs[k].outputToken;
            staged.journal.push_back({waveOutputs[k].featureId,waveIndex,false,waveOutputs[k].outputToken});
        }
        ++staged.executedWaves;
    }
    if(staged.journal.size()!=proposed.size()||resolved.size()!=proposed.size())
        return fail("Incomplete staged feature transaction.");
    *out=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::dependency
