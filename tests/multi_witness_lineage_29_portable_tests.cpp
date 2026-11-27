#include "core/MultiWitnessLineage29.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace cad::multi29;
namespace {int count=0;void check(bool v,const char* why){++count;if(!v)throw std::runtime_error(why);}}
int main(){try{
    std::vector<Reference> refs={{"face-A",Kind::Face,.001},{"edge-B",Kind::Edge,.001}};
    Stage initial{"rev-1","rev-2",{{"face-A","f1",Kind::Face,{.0001,.0002,.0001},true,true},
         {"edge-B","e1",Kind::Edge,{0,0,0},true,true}}};
    Stage next{"rev-2","rev-3",{{"f1","f2",Kind::Face,{0,.0002,.0001},true,true},
         {"f1","f3",Kind::Face,{0,.002,.0001},true,true},
         {"e1","e2",Kind::Edge,{0,0,0},true,true}}};
    Review report;
    check(analyze(refs,{initial,next},&report)&&report.valid,"Safe multi-stage lineage rejected");
    check(report.traces.size()==2&&report.traces[0].current=="f2"&&
          report.traces[0].path.size()==3,"Wrong multi-stage stable mapping");
    auto ambiguous=next;ambiguous.candidates[1].distancesMm={0,0,0};
    check(!analyze(refs,{initial,ambiguous},&report),"Split reference falsely accepted");
    check(report.diagnostics[0].problem==Problem::SplitAmbiguity,"Wrong split diagnostic");
    auto merged=initial;merged.candidates[1].successor="f1";
    merged.candidates[1].kind=Kind::Edge;
    check(!analyze(refs,{merged},&report),"Merged faces/edges accepted");
    check(report.diagnostics[0].problem==Problem::Merged,"Missing merged reference incident");
    auto missing=next;missing.candidates.erase(missing.candidates.begin(),
                                              missing.candidates.begin()+2);
    check(!analyze(refs,{initial,missing},&report),"Lost face silently repaired");
    auto unsafe=next;unsafe.candidates[0].kernelHistory=false;
    check(!analyze(refs,{initial,unsafe},&report),"Unverified history accepted");
    check(report.diagnostics[0].problem==Problem::Unverified,"Unverified history misclassified");
    unsafe=next;unsafe.candidates[0].kind=Kind::Edge;
    check(!analyze(refs,{initial,unsafe},&report),"Face became edge without rejection");
    auto broken=next;broken.beforeToken="another-branch";
    check(!analyze(refs,{initial,broken},&report),"Discontinuous revisions accepted");
    auto nan=initial;nan.candidates[0].distancesMm[1]=std::numeric_limits<double>::quiet_NaN();
    check(!analyze(refs,{nan},&report),"Non-finite distance accepted");
    const auto known=report;
    check(!analyze(refs,{initial},nullptr),"Null output accepted");
    check(!analyze(refs,{initial,initial},&report),"Repeated revision accepted");
    std::vector<Reference> large;
    for(int i=0;i<96;++i)large.push_back({"r"+std::to_string(i),Kind::Face,.001});
    std::vector<Stage> stages;
    for(int s=0;s<48;++s){
        Stage stage;stage.beforeToken="s"+std::to_string(s);
        stage.afterToken="s"+std::to_string(s+1);
        for(int i=0;i<96;++i){
            stage.candidates.push_back({s?"n"+std::to_string(s-1)+"_"+std::to_string(i):large[i].id,
                "n"+std::to_string(s)+"_"+std::to_string(i),Kind::Face,{0,0,0},true,true});
        }
        stages.push_back(std::move(stage));
    }
    check(analyze(large,stages,&report)&&report.traces.size()==96,
          "Large three-witness history failed");
    check(report.traces.back().path.size()==49,"Large history truncated");
    std::cout<<"PASS Sprint29 multi-witness lineage: "<<count<<" assertions, 4608 tracked stage edges\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
