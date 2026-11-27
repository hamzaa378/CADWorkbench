#pragma once
// Sprint 29: fail-closed, cross-operation, MULTI-witness topology lineage.
// Evidence is NOT fabricated by this policy. The native OCCT adapter must
// prove each candidate came from this particular kernel operation, belongs
// to its final B-rep, and measure each output-pose witness independently.
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::multi29 {
enum class Problem { InvalidInput, BrokenChain, Missing, SplitAmbiguity, Merged,
                     Unverified, WrongGeometryKind, UnsafeWitness };
enum class Kind { Face, Edge };
struct Reference {std::string id;Kind kind=Kind::Face;double toleranceMm=1e-4;};
struct Candidate {
    std::string source,successor;
    Kind kind=Kind::Face;
    std::array<double,3> distancesMm{};
    bool kernelHistory=false,inFinalBrep=false;
};
struct Stage {
    std::string beforeToken,afterToken;
    std::vector<Candidate> candidates;
};
struct Trace {std::string original,current;std::vector<std::string> path;};
struct Diagnostic {Problem problem;std::size_t stage;std::string reference,reason;
                   std::vector<std::string> candidates;};
struct Review {bool valid=false;std::vector<Trace> traces;std::vector<Diagnostic> diagnostics;};
inline bool analyze(const std::vector<Reference>& references,
                    const std::vector<Stage>& stages,Review* output){
    if(!output)return false;
    Review next;
    auto problem=[&](Problem kind,std::size_t stage,const std::string& ref,
                     const std::string& why,std::vector<std::string> options={}){
        next.diagnostics.push_back({kind,stage,ref,why,std::move(options)});
    };
    if(references.empty()||references.size()>256||stages.empty()||stages.size()>64){
        problem(Problem::InvalidInput,0,"","Unsupported reference or stage count.");
        *output=std::move(next);return false;
    }
    std::map<std::string,Reference> selected;
    for(const auto& ref:references){
        if(ref.id.empty()||ref.id.size()>128||!std::isfinite(ref.toleranceMm)||
           ref.toleranceMm<=0||ref.toleranceMm>1.0||
           (ref.kind!=Kind::Face&&ref.kind!=Kind::Edge)||
           !selected.emplace(ref.id,ref).second){
            problem(Problem::InvalidInput,0,ref.id,"Invalid or repeated stable reference.");
            *output=std::move(next);return false;
        }
        next.traces.push_back({ref.id,ref.id,{ref.id}});
    }
    std::set<std::string> seenRevisionTokens;
    std::string previousAfter;
    for(std::size_t index=0;index<stages.size();++index){
        const auto& stage=stages[index];
        if(stage.beforeToken.empty()||stage.afterToken.empty()||
           stage.beforeToken.size()>256||stage.afterToken.size()>256||
           stage.beforeToken==stage.afterToken||
           (index&&stage.beforeToken!=previousAfter)||
           (index==0&&!seenRevisionTokens.insert(stage.beforeToken).second)||
           (index>0&&!seenRevisionTokens.contains(stage.beforeToken))||
           !seenRevisionTokens.insert(stage.afterToken).second||
           stage.candidates.size()>32768){
            problem(Problem::BrokenChain,index,"","Revision history is cyclic, missing, or not contiguous.");
            *output=std::move(next);return false;
        }
        previousAfter=stage.afterToken;
        std::map<std::string,std::vector<const Candidate*>> bySource;
        std::set<std::pair<std::string,std::string>> pairs;
        for(const auto& candidate:stage.candidates){
            if(candidate.source.empty()||candidate.successor.empty()||
               candidate.source.size()>128||candidate.successor.size()>128||
               (candidate.kind!=Kind::Face&&candidate.kind!=Kind::Edge)||
               !pairs.insert({candidate.source,candidate.successor}).second){
                problem(Problem::InvalidInput,index,candidate.source,"Bad or repeated descendant identity.");
                *output=std::move(next);return false;
            }
            for(double distance:candidate.distancesMm)
                if(!std::isfinite(distance)||distance<0){
                    problem(Problem::UnsafeWitness,index,candidate.source,"Nonfinite or negative witness distance.");
                    *output=std::move(next);return false;
                }
            bySource[candidate.source].push_back(&candidate);
        }
        std::map<std::string,std::string> remap;
        std::map<std::string,std::string> targetOwners;
        for(const auto& trace:next.traces){
            const auto& ref=selected.at(trace.original);
            std::vector<std::string> matching,possible;
            bool unsafe=false,wrongKind=false;
            for(const auto* candidate:bySource[trace.current]){
                possible.push_back(candidate->successor);
                if(!candidate->kernelHistory||!candidate->inFinalBrep){unsafe=true;continue;}
                if(candidate->kind!=ref.kind){wrongKind=true;continue;}
                bool allThree=true;
                for(double distance:candidate->distancesMm)
                    allThree=allThree&&distance<=ref.toleranceMm;
                if(allThree)matching.push_back(candidate->successor);
            }
            // Unsafe kernel ancestry cannot be hidden by another plausible match.
            if(unsafe)
                problem(Problem::Unverified,index,trace.original,
                        "Unverified kernel history or output membership.",possible);
            else if(wrongKind)
                problem(Problem::WrongGeometryKind,index,trace.original,
                        "A tracked edge/face changed geometry kind.",possible);
            else if(matching.empty())
                problem(Problem::Missing,index,trace.original,
                        "No descendant satisfies ALL three independent output witnesses.",possible);
            else if(matching.size()!=1)
                problem(Problem::SplitAmbiguity,index,trace.original,
                        "Multiple successors satisfy every witness: human re-selection required.",matching);
            else {
                const auto [it,inserted]=targetOwners.emplace(matching.front(),trace.original);
                if(!inserted)
                    problem(Problem::Merged,index,trace.original,
                            "Two original references resolve to one descendant.",matching);
                else remap.emplace(trace.original,matching.front());
            }
        }
        if(!next.diagnostics.empty()){
            *output=std::move(next);return false;
        }
        for(auto& trace:next.traces){
            trace.current=remap.at(trace.original);
            trace.path.push_back(trace.current);
        }
    }
    next.valid=true;
    *output=std::move(next);return true;
}
} // namespace cad::multi29
