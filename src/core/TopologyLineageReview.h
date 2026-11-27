#pragma once
// Sprint 28. Conservative portable policy for kernel-verified B-rep operation
// ancestry across several feature stages. This is NOT an OCC naming algorithm;
// only the native adapter may attest membership, history and distances.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::lineage28 {
enum class Failure { None, Invalid, BrokenChain, Missing, Ambiguous, Merged, Unverified };
struct Candidate {
    std::string source, successor;
    double distanceMm=0;
    bool inResult=false, kernelHistory=false;
};
struct Witness {
    std::string stableId;
    double toleranceMm=1e-5;
};
struct Stage {
    std::string beforeToken,afterToken;
    std::vector<Candidate> candidates;
    // Fresh, separately verified witness for each tracked reference; for
    // transformed parts, caller must transport the witness into output pose.
    std::vector<Witness> witnesses;
};
struct Trace { std::string original,current;std::vector<std::string> chain; };
struct Incident {
    Failure kind=Failure::None;
    std::size_t stage=0;
    std::string reference,detail;
    std::vector<std::string> possibleSuccessors;
};
struct Result {
    std::vector<Trace> traces;
    std::vector<Incident> incidents;
    bool complete=false;
};
inline const char* failureName(Failure f){
    switch(f){case Failure::None:return "NONE";case Failure::Invalid:return "INVALID_INPUT";
    case Failure::BrokenChain:return "BROKEN_REVISION_CHAIN";
    case Failure::Missing:return "MISSING_SUCCESSOR";case Failure::Ambiguous:return "SPLIT_AMBIGUITY";
    case Failure::Merged:return "MERGED_SUCCESSOR";case Failure::Unverified:return "UNVERIFIED_HISTORY";}
    return "UNKNOWN";
}
// Always generates diagnostic output where possible. No partial success: any
// tracked lost, split-ambiguous or merged subshape blocks the whole batch.
inline bool review(const std::vector<std::string>& tracked,
                   const std::vector<Stage>& stages,Result* result){
    if(!result)return false;
    Result next;
    const auto incident=[&](Failure kind,std::size_t index,const std::string& ref,
                            const std::string& detail,const std::vector<std::string>& options={}){
        next.incidents.push_back({kind,index,ref,detail,options});
    };
    if(tracked.empty()||tracked.size()>256||stages.empty()||stages.size()>64){
        incident(Failure::Invalid,0,"","Selection or stage count outside supported bounds.");
        *result=std::move(next);return false;
    }
    std::set<std::string> selected;
    for(const auto& id:tracked){
        if(id.empty()||id.size()>128||!selected.insert(id).second){
            incident(Failure::Invalid,0,id,"Empty or duplicate tracked identity.");
            *result=std::move(next);return false;
        }
        next.traces.push_back({id,id,{id}});
    }
    std::set<std::string> seenTokens;
    std::string last;
    for(std::size_t s=0;s<stages.size();++s){
        const auto& stage=stages[s];
        if(stage.beforeToken.empty()||stage.afterToken.empty()||
           stage.beforeToken==stage.afterToken||stage.beforeToken.size()>256||
           stage.afterToken.size()>256||(!last.empty()&&last!=stage.beforeToken)||
           !seenTokens.insert(stage.beforeToken).second||seenTokens.contains(stage.afterToken)||
           stage.candidates.size()>32768||stage.witnesses.size()>256){
            incident(Failure::BrokenChain,s,"","Invalid, cyclic or noncontiguous revision chain.");
            *result=std::move(next);return false;
        }
        last=stage.afterToken;
        std::map<std::string,double> tolerances;
        for(const auto& w:stage.witnesses){
            if(w.stableId.empty()||w.stableId.size()>128||!std::isfinite(w.toleranceMm)||
               w.toleranceMm<=0||w.toleranceMm>1.0||
               !tolerances.emplace(w.stableId,w.toleranceMm).second){
                incident(Failure::Invalid,s,w.stableId,"Invalid or duplicate witness specification.");
                *result=std::move(next);return false;
            }
        }
        std::map<std::string,std::vector<Candidate>> bySource;
        std::set<std::pair<std::string,std::string>> seenPairs;
        for(const auto& c:stage.candidates){
            if(c.source.empty()||c.successor.empty()||c.source.size()>128||
               c.successor.size()>128||!std::isfinite(c.distanceMm)||c.distanceMm<0||
               !seenPairs.insert({c.source,c.successor}).second){
                incident(Failure::Invalid,s,c.source,"Invalid or repeated kernel ancestry candidate.");
                *result=std::move(next);return false;
            }
            bySource[c.source].push_back(c);
        }
        std::map<std::string,std::string> nextIds;
        std::set<std::string> destinationIds;
        for(auto& trace:next.traces){
            const auto tol=tolerances.find(trace.original);
            if(tol==tolerances.end()){
                incident(Failure::Unverified,s,trace.original,"No fresh output-pose witness supplied.");
                continue;
            }
            std::vector<std::string> possible;
            std::vector<std::string> selectedCandidates;
            bool unverified=false;
            for(const auto& candidate:bySource[trace.current]){
                possible.push_back(candidate.successor);
                if(!candidate.kernelHistory||!candidate.inResult){
                    unverified=true;continue;
                }
                if(candidate.distanceMm<=tol->second)selectedCandidates.push_back(candidate.successor);
            }
            if(unverified){
                incident(Failure::Unverified,s,trace.original,"A claimed successor lacks verified operation history or output membership.",possible);
            }else if(selectedCandidates.empty()){
                incident(Failure::Missing,s,trace.original,"No history-backed successor contains the independently tracked witness.",possible);
            }else if(selectedCandidates.size()!=1){
                incident(Failure::Ambiguous,s,trace.original,"Multiple descendants match the same witness; manual topology re-selection required.",selectedCandidates);
            }else if(!destinationIds.insert(selectedCandidates.front()).second){
                incident(Failure::Merged,s,trace.original,"Several selected ancestors resolve to one successor.",selectedCandidates);
            }else{
                nextIds.emplace(trace.original,selectedCandidates.front());
            }
        }
        if(!next.incidents.empty()){
            *result=std::move(next);return false;
        }
        for(auto& trace:next.traces){
            trace.current=nextIds.at(trace.original);
            trace.chain.push_back(trace.current);
        }
    }
    next.complete=true;
    *result=std::move(next);return true;
}
} // namespace cad::lineage28
