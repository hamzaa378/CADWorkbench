#include "core/AssemblyJointPosePlanner29.h"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace cad::pose29;
namespace {int count=0;void check(bool v,const char* why){++count;if(!v)throw std::runtime_error(why);}
bool near(double x,double expected){return std::abs(x-expected)<1e-8;}}
int main(){try{
    const double pi=std::acos(-1.0);
    Joint hinge;hinge.parent="base";hinge.child="arm";hinge.kind=JointType::Revolute;
    hinge.minimum=0;hinge.maximum=pi/2;
    hinge.zeroChildInParent.t={10,0,0};
    hinge.keyframes={{0,0},{2,pi/2}};
    Joint slide;slide.parent="arm";slide.child="tool";slide.kind=JointType::Prismatic;
    slide.minimum=0;slide.maximum=5;slide.zeroChildInParent.t={4,0,0};
    slide.axisParent={1,0,0};slide.keyframes={{0,0},{2,5}};
    Joint branch;branch.parent="base";branch.child="fixture";
    branch.kind=JointType::Fixed;branch.zeroChildInParent.t={0,-5,0};
    branch.keyframes={{0,0},{2,0}};
    std::vector<std::string> bodies={"fixture","tool","base","arm"};
    Replay output;check(plan(bodies,"base",{}, {hinge,slide,branch},{0,1,2},&output),"Connected assembly rejected");
    check(output.samples.size()==3&&output.traversal.size()==4,"Wrong pose inventory");
    check(near(output.samples.front().world.at("arm").t.x,10),"Initial arm offset wrong");
    check(near(output.samples.back().world.at("arm").t.x,0)&&
          near(output.samples.back().world.at("arm").t.y,10),"Revolute placement wrong");
    check(near(output.samples.back().world.at("tool").t.y,19),"Prismatic-on-revolute chain wrong");
    check(near(output.samples[1].world.at("fixture").t.y,-5),"Independent branch moved");
    check(!output.collisionCertified,"Kinematic placement incorrectly claims collision safety");
    const auto previous=output;
    auto bad=slide;bad.keyframes={{0,0},{2,6}};
    check(!plan(bodies,"base",{}, {hinge,bad,branch},{0,1,2},&output),"Joint limit exceeded without rejection");
    check(output.samples.size()==previous.samples.size(),"Failed replay clobbered prior output");
    bad=slide;bad.axisParent={2,0,0};
    check(!plan(bodies,"base",{}, {hinge,bad,branch},{0,2},&output),"Nonunit joint axis accepted");
    bad=slide;bad.parent="tool";
    check(!plan(bodies,"base",{}, {hinge,bad,branch},{0,2},&output),"Joint cycle accepted");
    bad=slide;bad.parent="unknown";
    check(!plan(bodies,"base",{}, {hinge,bad,branch},{0,2},&output),"Missing parent accepted");
    bad=slide;bad.keyframes={{0,0},{1,2},{.5,5}};
    check(!plan(bodies,"base",{}, {hinge,bad,branch},{0,1},&output),"Nonmonotonic drive accepted");
    auto invalid=branch;invalid.zeroChildInParent.r[0]=2;
    check(!plan(bodies,"base",{}, {hinge,slide,invalid},{0,2},&output),"Nonrigid transform accepted");
    // Stress a 60-body compound chain with changing linear drives.
    std::vector<std::string> ids{"base"};std::vector<Joint> chain;
    for(int i=1;i<60;++i){
        Joint j;j.parent=ids.back();j.child="n"+std::to_string(i);
        j.kind=JointType::Prismatic;j.minimum=0;j.maximum=10;j.axisParent={1,0,0};
        j.zeroChildInParent.t={1,0,0};j.keyframes={{0,0},{1,10}};
        chain.push_back(j);ids.push_back(j.child);
    }
    std::vector<double> times;for(int k=0;k<=100;++k)times.push_back(k/100.0);
    check(plan(ids,"base",{},chain,times,&output),"Deep articulated motion rejected");
    check(output.samples.size()==101&&output.samples.back().world.size()==60,
          "Deep articulated frames truncated");
    check(near(output.samples.back().world.at(ids.back()).t.z,0),"Unexpected axis change");
    check(near(output.samples.back().world.at(ids.back()).t.x,649),"Deep chain pose incorrect");
    std::cout<<"PASS Sprint29 articulated FK: "<<count<<" assertions; "
             <<output.samples.size()*60<<" world-pose records\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
