#pragma once
// Concept geometry and kinematics only. No actuator, stress or clearance certification.
#include "AssemblyJointPosePlanner29.h"
#include <numbers>
namespace cad::robot34 {
struct Dimensions { double upper=180, fore=150, width=36, jawGap=24, jawTravel=8; };
struct Body {std::string id,name,group,number; bool cylinder=false; std::vector<double> size; pose29::Vec origin;};
struct Link {std::size_t parent,child; pose29::JointType type; pose29::Vec pivot,axis; double low,high,work;}; // degrees or mm
struct Layout {std::vector<Body> bodies;std::vector<Link> links;pose29::Replay replay;};
inline bool make(const Dimensions& d,Layout* out,std::string* why=nullptr){
    auto fail=[&](const char* s){if(why)*why=s;return false;};
    auto within=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
    if(!out||!within(d.upper,80,600)||!within(d.fore,80,600)||!within(d.width,24,60)||
       !within(d.jawGap,12,60)||!within(d.jawTravel,1,25)||d.jawTravel*2>=d.jawGap)
        return fail("Use links 80-600 mm, width 24-60 mm, jaw gap 12-60 mm, and travel 1-25 mm less than half the gap.");
    const double w=d.width, u=d.upper, f=d.fore, x=u+f, z=96+w/2, gap=d.jawGap;
    const double wristWidth=gap+24;
    Layout p;
    p.bodies={
      {"base","Mounting base","Foundation","RA-001",false,{160,140,16},{-80,-70,0}},
      {"pedestal","Pedestal","Foundation","RA-002",true,{35,60},{0,0,16}},
      {"turntable","Turntable","Arm","RA-003",true,{45,20},{0,0,76}},
      {"upper","Upper arm","Arm","RA-004",false,{u,w,w},{0,-w/2,96}},
      {"fore","Forearm","Arm","RA-005",false,{f,w,w},{u,-w/2,96}},
      {"wrist","Wrist tool plate","End effector","RA-006",false,{24,wristWidth,w},{x,-wristWidth/2,96}},
      {"jaw_left","Left gripper jaw","End effector","RA-007",false,{45,12,w},{x+24,-gap/2-12,96}},
      {"jaw_right","Right gripper jaw","End effector","RA-007",false,{45,12,w},{x+24,gap/2,96}}};
    using T=pose29::JointType;
    p.links={{0,1,T::Fixed,{0,0,16},{0,0,1},0,0,0},
      {1,2,T::Revolute,{0,0,76},{0,0,1},-170,170,30},
      {2,3,T::Revolute,{0,0,z},{0,1,0},-90,90,-30},
      {3,4,T::Revolute,{u,0,z},{0,1,0},-120,120,45},
      {4,5,T::Revolute,{x,0,z},{1,0,0},-180,180,20},
      {5,6,T::Prismatic,{x,0,z},{0,1,0},-d.jawTravel,d.jawTravel,d.jawTravel},
      {5,7,T::Prismatic,{x,0,z},{0,-1,0},-d.jawTravel,d.jawTravel,d.jawTravel}};
    std::vector<std::string> ids;std::vector<pose29::Joint> joints;
    for(const auto& b:p.bodies)ids.push_back(b.id);
    for(const auto& l:p.links){
        const auto a=p.bodies[l.parent].origin,b=p.bodies[l.child].origin;
        const double k=l.type==T::Revolute?std::numbers::pi/180.0:1.0;
        pose29::Joint j;j.parent=ids[l.parent];j.child=ids[l.child];j.kind=l.type;
        j.zeroChildInParent.t={b.x-a.x,b.y-a.y,b.z-a.z};
        j.pivotParent={l.pivot.x-a.x,l.pivot.y-a.y,l.pivot.z-a.z};j.axisParent=l.axis;
        j.minimum=l.low*k;j.maximum=l.high*k;j.keyframes={{0,0},{2,l.work*k},{4,0}};
        joints.push_back(j);
    }
    pose29::Rigid root;root.t=p.bodies.front().origin;
    if(!pose29::plan(ids,ids.front(),root,joints,{0,1,2,3,4},&p.replay,why))return false;
    *out=std::move(p);if(why)why->clear();return true;
}
} // namespace cad::robot34
