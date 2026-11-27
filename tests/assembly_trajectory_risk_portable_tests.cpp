#include "core/AssemblyTrajectoryRisk.h"
#include <iostream>
#include <stdexcept>
using namespace cad::proximity;
static int n=0;static void check(bool x,const char* s){++n;if(!x)throw std::runtime_error(s);}
int main(){try{
 auto bx=[](double x){return Bounds{x,0,0,x+1,1,1};};
 std::vector<MotionPose> frames={
     {0,{{"moving",bx(-5)},{"stationary",bx(0)},{"fixture",bx(10)}}},
     {1,{{"fixture",bx(10)},{"stationary",bx(0)},{"moving",bx(5)}}}
 };
 std::vector<TrajectoryUncertainty> uncertainty={{"moving",0},{"stationary",0},{"fixture",0}};
 AssemblyTrajectoryRisk result;std::string reason;
 check(assessAssemblyTrajectoryRisk(frames,uncertainty,0.5,{},&result,&reason),"valid 3-body job");
 check(result.pairs.size()==3&&result.possibleContactPairs==1&&result.clearanceBreaches==1,"midpoint contact not missed");
 const auto& pair=result.pairs[0];
 check(pair.first=="fixture"&&pair.second=="moving","pair sorted lexicographically");
 auto it=std::find_if(result.pairs.begin(),result.pairs.end(),[](const auto& a){return a.first=="moving"&&a.second=="stationary";});
 check(it!=result.pairs.end()&&it->possibleAabbContact,"moving pair detected");
 check(it->earliestAabbContactSeconds>0.39&&it->earliestAabbContactSeconds<0.41,"first contact is continuous");
 check(it->earliestClearanceBreachSeconds>0.34&&it->earliestClearanceBreachSeconds<0.36,"early clearance crossing found");
 auto unchanged=result;
 frames[1].bodies[2].bounds.x1+=0.5;
 check(!assessAssemblyTrajectoryRisk(frames,uncertainty,0.5,{},&result,&reason),"rotation/shape deformation rejected");
 check(result.possibleContactPairs==unchanged.possibleContactPairs,"invalid motion atomic");
 frames[1].bodies[2].bounds.x1-=0.5;
 check(assessAssemblyTrajectoryRisk(frames,uncertainty,0.5,{{"moving","stationary"}},&result,&reason),"explicit excluded mate");
 check(result.possibleContactPairs==0&&result.pairs.size()==2,"excluded pair omitted");
 check(!assessAssemblyTrajectoryRisk(frames,uncertainty,0.5,{{"moving","stationary"},{"stationary","moving"}},&result,&reason),"duplicate reversed exclusion rejected");
 uncertainty[0].maximumPositionDeviationMm=-0.1;
 check(!assessAssemblyTrajectoryRisk(frames,uncertainty,0.5,{},&result,&reason),"negative uncertainty rejected");
 // Stress continuous minimum against dense independent time samples.
 unsigned state=0x6c81f1u;
 auto random=[&](){state=state*1664525u+1013904223u;return (state%20000)/1000.0-10.0;};
 for(int caseNo=0;caseNo<320;++caseNo){
     const double start=random(),finish=random(),fixed=random();
     auto make=[&](double x){return Bounds{x,0,0,x+1,1,1};};
     std::vector<MotionPose> trial={{0,{{"x",make(start)},{"y",make(fixed)}}},
                                     {2,{{"y",make(fixed)},{"x",make(finish)}}}};
     std::vector<TrajectoryUncertainty> zero={{"x",0},{"y",0}};
     AssemblyTrajectoryRisk reviewed;
     check(assessAssemblyTrajectoryRisk(trial,zero,0.25,{},&reviewed,&reason),"random sweep accepted");
     for(int tick=0;tick<=80;++tick){
         const double t=tick/80.0;
         const double x=start+(finish-start)*t;
         const double directGap=std::max({0.,fixed-(x+1),x-(fixed+1)});
         check(reviewed.pairs[0].minimumConservativeGapMm<=directGap+1e-7,
               "continuous sweep may not miss a sampled transient minimum");
     }
 }
 std::cout<<n<<" continuous trajectory risk checks passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
