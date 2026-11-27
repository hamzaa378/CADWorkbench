#include "core/ArticulatedMotionSafetyGate.h"
#include "core/DetachedFeatureArtifactBuild.h"
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace cad::proximity;
static int count=0;
static void require(bool ok,const char* why){++count;if(!ok)throw std::runtime_error(why);}
int main(){try{
    std::mt19937 rng(20261121);
    std::uniform_real_distribution<double> dist(-70,70),ampl(0,15),rate(0.01,3);
    ArticulatedMotionSafetyReport report;std::string error;
    for(int scenario=0;scenario<1400;++scenario){
        // Parametric sinusoidal center paths with an explicitly derived global
        // Lipschitz speed bound |A*omega|. The second body stays stationary.
        const double x=dist(rng),y=dist(rng),a=ampl(rng),omega=rate(rng);
        const double start=x,end=x+a*std::sin(omega);
        ArticulatedBodyBound moving{"moving",{start,0,0},{end,0,0},0.7,0.05,a*omega,{}};
        ArticulatedBodyBound fixture{"fixture",{y,0,0},{y,0,0},0.6,0.1,0,{}};
        require(assessArticulatedMotionSafety({{0,1,{moving,fixture}}},{},0.5,&report,&error),"valid sinusoidal motion");
        const double certified=report.findings.at(0).conservativeGapLowerBoundMm;
        for(int k=0;k<=96;++k){
            const double t=double(k)/96;
            const double observed=std::abs(x+a*std::sin(omega*t)-y)-1.45;
            require(observed+1e-7>=certified,"continuous bound must not exceed true clearance");
            if(report.broadPhaseClear)require(observed>0.5-1e-7,"clear declaration must cover every sample");
        }
    }
    std::cout<<count<<" deterministic geometry/motion stress assertions passed\n";
}catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}}
