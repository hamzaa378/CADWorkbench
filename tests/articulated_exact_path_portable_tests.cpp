#include "core/ArticulatedPathNarrowPhase.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace cad::articulated_review;
int checks=0;
void req(bool c,const char* msg){++checks;if(!c)throw std::runtime_error(msg);}
int main(){try{
    Settings s; s.requiredTimesSeconds={0,1};s.requiredClearanceMm=0.2;
    s.independentlyCertifiedSpeedBounds=true;s.maximumEvaluationsPerPair=100;
    Pair p{"arm","fixture",11,0};Report result;std::string err;
    const ExactDistance hiddenContact=[](const auto&,const auto&,double t,double* d,double* v,std::string*){
        *d=10*std::abs(t-0.5);*v=0;return true;
    };
    req(assessExactArticulatedPath({p},s,hiddenContact,&result,&err),"exact hidden path valid");
    req(result.findings[0].verdict==Verdict::ObservedConflict,"hidden midpoint collision detected");
    req(result.findings[0].observations>2,"adaptive midpoint sampled");
    const ExactDistance clear=[](const auto&,const auto&,double,double* d,double* v,std::string*){
        *d=30;*v=0;return true;
    };
    req(assessExactArticulatedPath({p},s,clear,&result,&err),"clear path valid");
    req(result.everyPairClear&&result.findings[0].verdict==Verdict::CertifiedClear,"clear path certified");
    auto prior=result;s.maximumEvaluationsPerPair=2;
    const ExactDistance almost=[](const auto&,const auto&,double,double* d,double* v,std::string*){
        *d=1;*v=0;return true;
    };
    req(assessExactArticulatedPath({p},s,almost,&result,&err),"budgeted review valid");
    req(result.findings[0].verdict==Verdict::ReviewRequired,"uncertainty cannot become clearance");
    s.maximumEvaluationsPerPair=100;s.independentlyCertifiedSpeedBounds=false;prior=result;
    req(!assessExactArticulatedPath({p},s,clear,&result,&err),"uncertified bound rejected");
    req(result.findings[0].verdict==prior.findings[0].verdict,"failure preserves output");
    s.independentlyCertifiedSpeedBounds=true;
    p.maximumRelativeSurfaceSpeedMmPerSecond=1;
    s.requiredTimesSeconds={0,0.5,1};
    req(!assessExactArticulatedPath({p},s,hiddenContact,&result,&err),"false speed envelope rejected");
    p.maximumRelativeSurfaceSpeedMmPerSecond=11;
    req(!assessExactArticulatedPath({p,p},s,clear,&result,&err),"duplicate pair rejected");
    s.requiredTimesSeconds={0,0.5,1};
    req(assessExactArticulatedPath({p},s,hiddenContact,&result,&err),"keyframe contact detected");
    req(result.findings[0].earliestObservedConflictSeconds==0.5,"known contact time");
    // Deterministic non-collision paths with varying certified speeds.
    for(int i=0;i<400;++i){
        double speed=double(i%40)*0.1;
        p.maximumRelativeSurfaceSpeedMmPerSecond=speed+0.0001;
        double start=double(i%30)+10;
        const ExactDistance linear=[=](const auto&,const auto&,double t,double* d,double* v,std::string*){
            *d=start+speed*t;*v=0;return true;
        };
        req(assessExactArticulatedPath({p},s,linear,&result,&err),"linear bound valid");
        req(result.everyPairClear,"linear bound certified");
    }
    std::cout<<checks<<" articulated exact review assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
