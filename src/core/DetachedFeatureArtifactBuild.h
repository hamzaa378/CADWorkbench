#pragma once
// Sprint 22: typed, rollback-safe feature DAG execution. Unlike an output-token
// planner, this owns actual staged artifact values. It NEVER writes into the
// existing document. For mutable/handle-based kernels the executor must produce
// a deep detached copy; the OpenCascade bridge enforces that for TopoDS_Shapes.
#include "FeatureRebuildTransaction.h"
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::dependency {
template<class T> struct FeatureArtifact {
    std::string featureId, token;
    T artifact;
};
template<class T> struct DetachedArtifactBatch {
    std::vector<FeatureArtifact<T>> outputs;
    StagedRebuild planning;
};
// Executed with immutable input references; scratch is a fresh value. The
// returned token must identify the committed *geometry revision*, not a name.
template<class T> using ArtifactBuilder=std::function<bool(
    const FeatureRecord&,const std::vector<std::reference_wrapper<const T>>&,
    T*,std::string*,std::string*)>;
template<class T> using ArtifactInspector=std::function<bool(const T&,std::string*)>;
// Cache entries must exactly align with the previous feature vector. Missing
// outputs are represented by empty tokens. This function keeps *out untouched*
// if a callback fails, an input is absent, cancellation happens, validation
// fails, or any token collision occurs.
template<class T> bool stageDetachedFeatureArtifacts(
    const std::vector<FeatureRecord>& previous,
    const std::vector<FeatureRecord>& proposed,
    const std::vector<FeatureArtifact<T>>& previousCache,
    const std::string& previousBaseRevision,const std::string& newBaseRevision,
    const T& detachedBase,
    const std::vector<SourceRevision>& previousSources,
    const std::vector<SourceRevision>& newSources,
    const std::map<std::string,T>& detachedNamedSources,
    const ArtifactBuilder<T>& build,
    const ArtifactInspector<T>& inspect,
    const WaveCancel& cancelled,
    DetachedArtifactBatch<T>* out,std::string* error=nullptr){
    const auto fail=[&](const std::string& msg){if(error)*error=msg;return false;};
    if(!out||!build||!inspect||previousCache.size()!=previous.size())
        return fail("Typed rebuild requires aligned cache, builder, validator, and output.");
    if(previousBaseRevision.empty()||newBaseRevision.empty()||
       previousBaseRevision=="@base"||newBaseRevision=="@base")
        return fail("Geometry revisions must be explicit and non-reserved.");
    std::string reason;
    if(!inspect(detachedBase,&reason))return fail("Base geometry invalid: "+reason);
    std::map<std::string,T> stagedByToken;
    std::map<std::string,T> external;
    if(newSources.size()!=detachedNamedSources.size())
        return fail("Named source revisions and geometry must match exactly.");
    for(const auto& s:newSources){
        auto it=detachedNamedSources.find(s.name);
        if(it==detachedNamedSources.end()||s.geometryRevision.empty()||
           !external.emplace(s.geometryRevision,it->second).second)
            return fail("Missing source or duplicate source geometry revision.");
        if(!inspect(it->second,&reason))return fail("Invalid external B-rep: "+reason);
    }
    std::vector<OutputIdentity> identities;
    identities.reserve(previousCache.size());
    std::set<std::string> seenTokens;
    for(std::size_t i=0;i<previousCache.size();++i){
        const auto& c=previousCache[i];
        if(c.featureId!=previous[i].id)return fail("Previous cache IDs are not aligned.");
        identities.push_back({c.featureId,c.token});
        if(!c.token.empty()){
            if(!seenTokens.insert(c.token).second)return fail("Duplicate cached geometry token.");
            if(!inspect(c.artifact,&reason))return fail("Invalid cached shape: "+reason);
            stagedByToken.emplace(c.token,c.artifact);
        }
    }
    if(stagedByToken.count(newBaseRevision)||external.count(newBaseRevision))
        return fail("Base token collides with another geometry source.");
    for(const auto& [token,geometry]:external)
        if(stagedByToken.count(token))return fail("Source geometry token collides with cache.");
    // Validation and token staging are both transient. No geometry is attached
    // to a live SceneDocument at any point during planning or callbacks.
    std::map<std::string,T> rebuilt;
    std::set<std::string> producedTokens;
    StagedRebuild plan;
    const FeatureExecutor executor=[&](const FeatureRecord& node,
            const std::vector<std::string>& inputTokens,
            std::string* token,std::string* cause){
        std::vector<std::reference_wrapper<const T>> inputs;
        inputs.reserve(inputTokens.size());
        for(const auto& dep:inputTokens){
            if(dep==newBaseRevision)inputs.emplace_back(std::cref(detachedBase));
            else if(external.count(dep))inputs.emplace_back(std::cref(external.at(dep)));
            else if(rebuilt.count(dep))inputs.emplace_back(std::cref(rebuilt.at(dep)));
            else if(stagedByToken.count(dep))inputs.emplace_back(std::cref(stagedByToken.at(dep)));
            else {if(cause)*cause="Geometry dependency unavailable: "+dep;return false;}
        }
        T scratch{};std::string outputToken;
        if(!build(node,inputs,&scratch,&outputToken,cause))return false;
        if(outputToken.empty()||outputToken.size()>256||outputToken==newBaseRevision||
           external.count(outputToken)||stagedByToken.count(outputToken)||
           !producedTokens.insert(outputToken).second){
            if(cause)*cause="Duplicate/reserved/invalid output geometry revision";
            return false;
        }
        if(!inspect(scratch,cause))return false;
        rebuilt.emplace(outputToken,std::move(scratch));
        *token=std::move(outputToken);
        return true;
    };
    if(!stageFeatureRebuild(previous,proposed,identities,
        previousBaseRevision,newBaseRevision,previousSources,newSources,
        executor,cancelled,&plan,error))return false;
    DetachedArtifactBatch<T> completed;
    completed.planning=std::move(plan);
    for(const auto& item:completed.planning.outputs){
        auto from=rebuilt.find(item.outputToken);
        if(from!=rebuilt.end())completed.outputs.push_back({item.featureId,item.outputToken,from->second});
        else {
            auto cached=stagedByToken.find(item.outputToken);
            if(cached==stagedByToken.end())return fail("Reused shape token could not be resolved.");
            completed.outputs.push_back({item.featureId,item.outputToken,cached->second});
        }
    }
    *out=std::move(completed);
    if(error)error->clear();
    return true;
}
} // namespace cad::dependency
