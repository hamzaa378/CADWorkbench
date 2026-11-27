#include "core/ArticulatedMotionSafetyGate.h"
#include <iostream>
#include <stdexcept>
using namespace cad::proximity;
static int checks=0;
static void req(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
int main(){try{
    ArticulatedMotionSafetyReport report;std::string err;
    ArticulatedBodyBound a{"robot",{0,0,0},{0,0,0},1,0,0,{"joint"}};
    ArticulatedBodyBound b{"fixture",{100,0,0},{100,0,0},2,0,0,{}};
    JointSpeedBound j{"joint",DriveKind::Revolute,0.1,8};
    std::vector<ArticulatedInterval> intervals={{0,2,{a,b}}};
    req(assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"clear motion valid");
    req(report.broadPhaseClear&&report.flaggedPairs==0,"far fixture provably broad-phase clear");
    auto old=report;
    intervals[0].bodies[1].centerStartMm={4,0,0};
    intervals[0].bodies[1].centerEndMm={4,0,0};
    req(assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"closer fixture motion valid");
    req(!report.broadPhaseClear&&report.flaggedPairs==1,"near fixture requires narrow phase");
    req(report.findings[0].conservativeGapLowerBoundMm<=2,"conservative bound");
    intervals[0].bodies[1].centerStartMm={100,0,0};
    intervals[0].bodies[1].centerEndMm={4,0,0};
    req(!assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"unbounded fixture teleport rejected");
    req(report.findings[0].conservativeGapLowerBoundMm<=2,"output atomic after invalid path");
    intervals[0].bodies[1].centerEndMm={100,0,0};
    intervals[0].bodies[0].influencingJointIds={"missing"};
    req(!assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"missing joint rejected");
    intervals[0].bodies[0].influencingJointIds={"joint"};
    intervals.push_back({2,3,{a,b}});
    req(assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"continuous chained intervals valid");
    req(report.reviewedPairs==2&&report.broadPhaseClear,"complete interval coverage");
    intervals[1].beginSeconds=2.5;
    req(!assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"time gap rejected");
    intervals.pop_back();
    intervals[0].bodies[0].boundingRadiusMm=0;
    req(assessArticulatedMotionSafety(intervals,{j},2,&report,&err),"degenerate point bound accepted if shape known");
    // A rotating arm may be absent from both narrow endpoints. The speed
    // envelope must still mark an in-between possible contact for review.
    a={"robot",{0,0,0},{0,0,0},1,0,0,{"joint"}};
    b={"fixture",{8,0,0},{8,0,0},1,0,0,{}};
    j.maximumSpeedPerSecond=2;j.maximumReachMm=8;
    req(assessArticulatedMotionSafety({{0,1,{a,b}}},{j},0.5,&report,&err),"fast arm valid");
    req(!report.broadPhaseClear,"fast arm cannot be declared safe from endpoint clearance");
    std::cout<<checks<<" articulated broad-phase assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
