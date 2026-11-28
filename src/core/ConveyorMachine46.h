#pragma once
// Nominal equal-diameter belt conveyor. Units mm, s, degrees. No live motion
// constraint, flexible belt, traction, bearing rating, motor selection or safety approval.
#include "ConveyorEngineering45.h"
#include <algorithm>
namespace cad::conveyor46 {
using industrial41::bounded;using industrial41::fail;
struct Input {
    conveyor45::FrameInput frame;
    double rollerDiameter=100, shaftDiameter=30, beltWidth=600, beltThickness=5;
    double workLength=120,workWidth=200,workHeight=40,index=600,speed=500,accel=400;
};
enum class Kind { Box, CylinderY, CapsuleY };
struct Op {Kind kind;bool cut;double x,y,z,a,b,c=0;}; // box xyz; cyl radius,length; capsule radius,width,centres
struct Body {std::string role,code;std::vector<Op> ops;double volume=0,density=7850;};
struct Sample {double time,travel,angle;};
struct Plan {
    conveyor45::FramePlan frame; std::vector<Body> bodies;std::vector<Sample> keys;
    double x0=0,x1=0,z=0,travelMax=0,beltLength=0,beltTop=0,shaftLength=0,rollerFace=0,seconds=0,addedMassKg=0;
};
inline bool make(const Input& d,Plan* out,std::string* error=nullptr){
    if(!out)return fail(error,"Provide conveyor output.");
    Plan p;if(!conveyor45::frame(d.frame,&p.frame,error))return false;
    if(!bounded(d.rollerDiameter,40,400)||!bounded(d.shaftDiameter,12,80)||!bounded(d.beltWidth,50,3000)||!bounded(d.beltThickness,1,20)||!bounded(d.workLength,10,2000)||!bounded(d.workWidth,10,2000)||!bounded(d.workHeight,5,500)||!bounded(d.index,1,10000))return fail(error,"Invalid roller, shaft, belt or workpiece dimensions.");
    const double r=d.rollerDiameter/2,s=d.shaftDiameter/2,t=d.beltThickness,W=d.frame.width,H=d.frame.height,S=d.frame.section,L=d.frame.length,pi=std::numbers::pi;
    constexpr double clearance=.1,sideGap=10,margin=10;
    if(s+5>=r||S<2*(s+clearance)+4)return fail(error,"Shaft requires radial roller wall and bearing support width.");
    p.rollerFace=W-2*S-2*sideGap;
    if(p.rollerFace<d.beltWidth+10||d.workWidth>d.beltWidth-2*margin)return fail(error,"Belt must fit between rails with side clearance; workpiece must fit belt.");
    const double half=s+clearance+10;
    p.x0=std::max(r+t+5,half+5);p.x1=L-p.x0;p.z=H+r+t+10;
    const double centres=p.x1-p.x0;
    p.travelMax=centres-2*margin-d.workLength;
    if(centres<2*r+2*t+10||d.index>p.travelMax)return fail(error,"Insufficient roller spacing or straight belt travel for the workpiece index.");
    const double angle=d.index*180/(pi*r);
    if(angle>3600)return fail(error,"Index exceeds the existing +/-3600 degree joint range; use a shorter index or larger roller.");
    conveyor45::MovePlan motion;if(!conveyor45::move(d.index,d.speed,d.accel,&motion,error)||motion.seconds>3600)return fail(error,"Invalid or overly long index schedule.");
    p.seconds=motion.seconds;p.beltTop=p.z+r+t;p.shaftLength=W+10;
    // Belt length at its neutral mid-thickness, not an installed tension specification.
    p.beltLength=2*centres+2*pi*(r+t/2);
    auto box=[](double x,double y,double z,double a,double b,double c){return Op{Kind::Box,false,x,y,z,a,b,c};};
    auto cyl=[](double x,double y,double z,double r,double len,bool cut=false){return Op{Kind::CylinderY,cut,x,y,z,r,len};};
    const double blockH=p.z+s+clearance+10-H;
    for(int end=0;end<2;++end)for(int side=0;side<2;++side){const double x=end?p.x1:p.x0,y=side?W/2-S:-W/2;
        p.bodies.push_back({std::string(end?"Tail":"Drive")+(side?" right support":" left support"),"SUP-"+std::to_string(end*2+side+1),{box(x-half,y,H,2*half,S,blockH),cyl(x,y-1,p.z,s+clearance,S+2,true)},2*half*S*blockH-pi*std::pow(s+clearance,2)*S});}
    for(int end=0;end<2;++end){const double x=end?p.x1:p.x0;
        p.bodies.push_back({end?"Tail roller":"Drive roller",end?"TAIL":"DRIVE",{cyl(x,-p.shaftLength/2,p.z,s,p.shaftLength),cyl(x,-p.rollerFace/2,p.z,r,p.rollerFace)},pi*(s*s*p.shaftLength+(r*r-s*s)*p.rollerFace)});}
    p.bodies.push_back({"Belt envelope","BELT",{{Kind::CapsuleY,false,p.x0,-d.beltWidth/2,p.z,r+t,d.beltWidth,centres},{Kind::CapsuleY,true,p.x0,-d.beltWidth/2-1,p.z,r,d.beltWidth+2,centres}},d.beltWidth*(2*centres*t+pi*(2*r*t+t*t)),1200});
    p.bodies.push_back({"Indexed workpiece","WORK",{box(p.x0+margin,-d.workWidth/2,p.beltTop,d.workLength,d.workWidth,d.workHeight)},d.workLength*d.workWidth*d.workHeight,2700});
    for(const auto& b:p.bodies){if(!std::isfinite(b.volume)||b.volume<=0)return fail(error,"Invalid component volume.");p.addedMassKg+=b.volume*b.density*1e-9;}
    // Sample the symmetric analytic profile, explicitly including the ramp boundaries.
    // The saved CAD tracks interpolate linearly, so they approximate acceleration.
    const double ramp=motion.peakSpeedMmSec/d.accel;
    std::vector<double> times;for(int i=0;i<=20;++i)times.push_back(p.seconds*i/20);times.push_back(ramp);times.push_back(p.seconds-ramp);
    std::sort(times.begin(),times.end());times.erase(std::unique(times.begin(),times.end(),[](double a,double b){return std::abs(a-b)<1e-9;}),times.end());
    for(double time:times){double x;if(time<=ramp)x=.5*d.accel*time*time;else if(time>=p.seconds-ramp)x=d.index-.5*d.accel*std::pow(p.seconds-time,2);else x=.5*d.accel*ramp*ramp+motion.peakSpeedMmSec*(time-ramp);x=std::clamp(x,0.,d.index);p.keys.push_back({time,x,x*180/(pi*r)});}
    p.keys.front()={0,0,0};p.keys.back()={p.seconds,d.index,angle};
    *out=std::move(p);if(error)error->clear();return true;
}
} // namespace cad::conveyor46
