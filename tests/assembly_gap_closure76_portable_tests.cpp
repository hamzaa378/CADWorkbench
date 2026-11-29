#include "core/ArticulatedPivot76.h"
#include "core/LinkedTrackConsistency77.h"
#include "core/SubassemblyLayout76.h"
#include "core/RigidTreeMotionBound76.h"
#include "core/AdaptiveMotionScan.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace cad;
int checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
bool near(double a,double b,double tol=1e-8){return std::abs(a-b)<tol;}
int main(){try{
    articulated::Joint j;j.parent=0;j.child=1;j.kind=articulated::JointKind::Revolute;j.axis={0,0,1};j.pivot={30,10,0};j.minimum=-3;j.maximum=3;j.driven=true;
    articulated::Solution result;std::string reason;
    for(int i=0;i<1001;++i){double q=-2.5+i*.005;j.initial=q;
        check(articulated::solveNetwork(2,0,{j},&result,&reason),"offset solver");
        auto p=result.poses[1];check(near(p.translation.x,30-30*cos(q)+10*sin(q))&&near(p.translation.y,10-30*sin(q)-10*cos(q)),"offset pivot translation");
        check(near(p.rotation[0],cos(q))&&near(p.rotation[3],sin(q)),"offset orientation");
        auto zero=pivot76::zeroForCurrent(j.kind,{0,1,0},{-8,4,1},q,p);
        auto restored=mates::multiply(pivot76::delta(j.kind,{0,1,0},{-8,4,1},q),zero);
        check(near(restored.translation.x,p.translation.x)&&near(restored.translation.y,p.translation.y)&&near(restored.translation.z,p.translation.z),"rebase translation");
        for(int k=0;k<9;++k)check(near(restored.rotation[k],p.rotation[k]),"rebase orientation");
    }
    j.pivot={0,0,0};j.initial=1.;check(articulated::solveNetwork(2,0,{j},&result,&reason)&&near(result.poses[1].translation.x,0),"legacy pivot");
    j.pivot.x=std::numeric_limits<double>::infinity();check(!articulated::solveNetwork(2,0,{j},&result,&reason),"invalid pivot");
    pattern72::Placement start{{10,0,0},0,0,0},placed;
    check(subassembly76::pose(4,{0,0,0,90,0,1,0},1,start,&placed)&&near(placed.position[2],-10),"tilted pattern");
    check(subassembly76::pose(4,{3,4,5},3,start,&placed)&&near(placed.position[0],19)&&near(placed.position[2],15),"legacy layout");
    check(!subassembly76::valid(5,{0,0,0,90,0,1,0}),"duplicate ordinal");check(!subassembly76::valid(2,{0,0,0,90,0,0,0}),"zero axis");
    for(int i=1;i<=360;++i){double a=i*.5;check(subassembly76::pose(2,{0,0,0,a,0,0,1},1,start,&placed),"circular placement");check(near(placed.position[0],10*cos(a*std::numbers::pi/180))&&near(placed.position[1],10*sin(a*std::numbers::pi/180)),"circular position");}
    using motion76::Node;using motion76::Kind;
    Node root{"base","",Kind::Root,{-1,-1,-1,1,1,1}};
    Node arm{"arm","base",Kind::Revolute,{0,0,0,10,0,0},{0,0,0},1,0,{{0,0},{2,180}}};
    Node slider{"slider","arm",Kind::Prismatic,{10,0,0,12,0,0},{10,0,0},1,0,{{0,0},{2,8}}};
    motion76::TreeBound bound;check(motion76::rigidTreeSpeed({root,arm,slider},&bound),"valid tree");
    for(int i=0;i<=1000;++i){double t=i*.002;double actual=std::hypot(4.,(12+4*t)*std::numbers::pi/2);check(bound.bodySpeeds.at("slider")>=actual,"slider bound");check(bound.bodySpeeds.at("arm")>=10*std::numbers::pi/2,"arm bound");}
    check(bound.relativeSpeed>=bound.bodySpeeds.at("slider")+bound.bodySpeeds.at("arm"),"pair bound");
    auto bad=slider;bad.parent="missing";check(!motion76::rigidTreeSpeed({root,arm,bad},&bound),"missing parent");bad=slider;bad.axisLength=2;check(!motion76::rigidTreeSpeed({root,arm,bad},&bound),"nonunit axis");bad=slider;bad.keys[1].time=0;check(!motion76::rigidTreeSpeed({root,arm,bad},&bound),"duplicate time");
    motion::Settings s;s.maximumSamples=32;s.safetyClearanceMm=1;s.provenRelativeSpeedBoundMmPerSecond=bound.relativeSpeed;motion::Result review;
    check(motion::scanAdaptive({0,2},s,[](double t,motion::Observation* o,std::string*){*o={t,100.,0.};return true;},&review,&reason)&&review.clearanceBoundSatisfied,"certified interval");
    check(motion::scanAdaptive({0,2},s,[](double t,motion::Observation* o,std::string*){*o={t,std::abs(t-1.),0.};return true;},&review,&reason)&&!review.clearanceBoundSatisfied,"unsafe interval not certified");
    for(int i=-1000;i<=1000;++i){double leader=i*.25; double follower=7.-2.5*(leader-3.);check(linked77::follows(leader,follower,3.,7.,-2.5),"linked track equality");check(!linked77::follows(leader,follower+.01,3.,7.,-2.5),"linked track mismatch");}
    check(!linked77::follows(0,0,0,0,std::numeric_limits<double>::infinity()),"nonfinite ratio");
    check(!linked77::follows(1e308,0,0,0,1e308),"overflowed track");
    std::cout<<checks<<" assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<" at check "<<checks<<"\n";return 1;}}
