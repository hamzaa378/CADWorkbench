#include "core/JointReassociation75.h"
#include "core/AdaptiveMotionScan.h"
#include <iostream>
#include <cstdlib>
#include <set>
using namespace cad;
int n=0;
void check(bool b,const char* what){++n;if(!b){std::cerr<<what<<"\n";std::exit(1);}}
int main(){
    using namespace anchor75;
    const Cylinder prior{{0,0,0},{0,0,1},5};
    Cylinder found;Frame f;
    check(!uniqueSameAxis(prior,{},&found),"no match");
    check(!uniqueSameAxis(prior,{{{0,0,0},{0,0,1},4},{{0,0,1},{0,0,1},6}},&found),"ambiguous radius");
    check(!uniqueSameAxis(prior,{{{2,0,0},{0,0,1},5}},&found),"offset axis cannot be guessed");
    for(int i=1;i<=2000;++i){
        const double r=1+i*.01,offset=i*.002;
        const Cylinder a{{0,0,offset},{0,0,-1},r},b{{0,0,-offset},{0,0,1},r+1},other{{offset,0,0},{0,0,1},r};
        check(uniqueSameAxis(prior,{other,a,{{0,0,2*offset},{0,0,1},r}},&found)&&found.radius==r,"unique infinite witness");
        check(rebind(prior,a,b,false,&f)&&!f.axisChanged&&f.origin==prior.point&&f.direction==prior.axis,"preserve nonzero coordinate frame");
        const Cylinder c{{offset,0,0},{0,1,0},r},d{{offset,10,0},{0,-1,0},r+1};
        check(!rebind(prior,c,d,false,&f),"changed axis nonzero rejected");
        check(rebind(prior,c,d,true,&f)&&f.axisChanged&&joint71::coaxial({f.origin,f.direction,r},c),"changed zero pose frame");
        check(!rebind(prior,c,b,true,&f),"mismatched endpoints");
    }
    motion::Settings cfg;cfg.maximumSamples=25;cfg.safetyClearanceMm=1;cfg.coarseStepSeconds=.25;cfg.fineStepSeconds=.03125;
    std::set<double> visited;motion::Result result;std::string why;
    auto evaluate=[&](double t,motion::Observation* o,std::string*){check(visited.insert(t).second,"timestamp unique");*o={t,std::abs(t-.5)*10,0};return true;};
    check(motion::scanAdaptive({0,.5,1},cfg,evaluate,&result,&why),"adaptive review");
    check(result.observations.size()<=25&&result.observations.size()>3,"adaptive budget");
    check(result.intervalsWithoutClearanceProof==int(result.intervals.size())&&!result.clearanceBoundSatisfied,"no inferred proof");
    check(result.observations.front().timeSeconds==0&&result.observations.back().timeSeconds==1,"endpoints retained");
    auto saved=result.observations.size();check(!motion::scanAdaptive({0,.5,1},cfg,[](double,motion::Observation*,std::string*){return false;},&result,&why)&&result.observations.size()==saved,"failed scan rollback");
    std::cout<<n<<" assertions passed\n";
}
