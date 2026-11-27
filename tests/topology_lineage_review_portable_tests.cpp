#include "core/TopologyLineageReview.h"
#include <stdexcept>
#include <limits>
#include <iostream>
using namespace cad::lineage28;
namespace {int assertions=0;void check(bool b,const char* why){++assertions;if(!b)throw std::runtime_error(why);}}
int main(){try{
    Result report;
    Stage basic{"G1","G2",{{"face-1","newFace-1",0.0,true,true},
       {"edge-3","newEdge-3",0.0,true,true}},{{"face-1",0.001},{"edge-3",0.001}}};
    check(review({"face-1","edge-3"},{basic},&report),"Valid independent faces not mapped");
    check(report.complete&&report.traces.size()==2,"Missing mapping result");
    check(report.traces[0].current=="newFace-1","Incorrect face lineage");
    Stage second{"G2","G3",{{"newFace-1","splitLeft",0.0,true,true},
       {"newFace-1","splitRight",0.1,true,true},
       {"newEdge-3","nextEdge",0.0,true,true}},{{"face-1",0.001},{"edge-3",0.001}}};
    check(review({"face-1","edge-3"},{basic,second},&report),"Unique split descendant rejected");
    check(report.traces[0].chain.size()==3&&report.traces[0].current=="splitLeft", "Multi-stage lineage wrong");
    auto ambiguous=second;ambiguous.candidates[1].distanceMm=0.0005;
    check(!review({"face-1","edge-3"},{basic,ambiguous},&report),"Ambiguous split accepted");
    check(!report.incidents.empty()&&report.incidents[0].kind==Failure::Ambiguous,"Wrong split failure category");
    auto lost=second;lost.candidates.erase(lost.candidates.begin());lost.candidates.erase(lost.candidates.begin());
    check(!review({"face-1","edge-3"},{basic,lost},&report),"Lost face accepted");
    check(report.incidents[0].kind==Failure::Missing,"Lost face not detected");
    auto unverified=second;unverified.candidates[0].kernelHistory=false;
    check(!review({"face-1","edge-3"},{basic,unverified},&report),"Unverified mapping accepted");
    check(report.incidents[0].kind==Failure::Unverified,"Wrong unverified category");
    auto chain=second;chain.beforeToken="wrong";
    check(!review({"face-1","edge-3"},{basic,chain},&report),"Broken token chain accepted");
    check(report.incidents[0].kind==Failure::BrokenChain,"Wrong broken chain category");
    auto merged=basic;merged.candidates[1].successor="newFace-1";
    check(!review({"face-1","edge-3"},{merged},&report),"Merged successors accepted");
    check(report.incidents[0].kind==Failure::Merged,"Wrong merged category");
    auto absent=basic;absent.witnesses.pop_back();
    check(!review({"face-1","edge-3"},{absent},&report),"Missing output-pose witness accepted");
    auto duplicate=basic;duplicate.candidates.push_back(basic.candidates[0]);
    check(!review({"face-1","edge-3"},{duplicate},&report),"Duplicate history accepted");
    check(!review({"face-1","face-1"},{basic},&report),"Duplicate stable IDs accepted");
    check(!review({"face-1"},{basic},nullptr),"Null output accepted");
    auto nonfinite=basic;nonfinite.candidates[0].distanceMm=std::numeric_limits<double>::quiet_NaN();
    check(!review({"face-1","edge-3"},{nonfinite},&report),"NaN distance accepted");
    // 48 explicit stages and 128 references, each with exact one-to-one
    // independently verified witness membership; repeat the whole mapping.
    std::vector<std::string> references;
    for(int i=0;i<128;++i)references.push_back("ref"+std::to_string(i));
    std::vector<Stage> stress;
    for(int stage=0;stage<48;++stage){
        Stage s;s.beforeToken="rev"+std::to_string(stage);s.afterToken="rev"+std::to_string(stage+1);
        for(int i=0;i<128;++i){
            s.witnesses.push_back({references[i],0.001});
            s.candidates.push_back({stage?"node"+std::to_string(stage-1)+"_"+std::to_string(i):references[i],
                "node"+std::to_string(stage)+"_"+std::to_string(i),0.0,true,true});
        }stress.push_back(std::move(s));
    }
    check(review(references,stress,&report),"Large lineage revision history failed");
    check(report.traces.size()==128&&report.traces.back().chain.size()==49,"Large lineage incomplete");
    std::cout<<"PASS: Sprint28 topology lineage policy; "<<assertions<<" assertions, 6,144 verified edges\n";
    return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<" after "<<assertions<<" checks\n";return 1;}}
