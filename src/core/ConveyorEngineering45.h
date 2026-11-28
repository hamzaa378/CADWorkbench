#pragma once
// Horizontal belt conveyor SUPPORT FRAME and preliminary drive study.
// No belt/roller geometry, traction, bearing life, buckling, weld or safety rating.
#include "IndustrialDesign41.h"
#include <limits>
namespace cad::conveyor45 {
struct FrameInput {
    int length=2400,width=800,height=900,section=60,stations=4;
    double wall=3,density=7850;
    std::string material="S235", prefix="CV";
};
struct FramePlan {
    std::vector<industrial41::Member> members;
    std::string rows;
    double cutMm=0,massKg=0,maxSpanMm=0;
};
inline bool frame(const FrameInput& d,FramePlan* output,std::string* error=nullptr){
    using namespace industrial41;
    if(!output||d.length<300||d.length>20000||d.width<200||d.width>4000||d.height<200||d.height>4000||d.section<20||d.section>200||d.stations<2||d.stations>8||d.width<=2*d.section||d.height<=d.section||!code(d.prefix,20)||!code(d.material,20)||!bounded(d.wall,.1,99)||2*d.wall>=d.section||!precision(d.wall)||!bounded(d.density,1,30000)||!precision(d.density))return fail(error,"Invalid support frame dimensions, section, material or station count.");
    const double spacing=static_cast<double>(d.length-d.section)/(d.stations-1);
    if(spacing<d.section+1)return fail(error,"Support stations too close for square-ended crossmembers.");
    FramePlan p;const double s=d.section, y=(d.width-s)/2,z=d.height-s/2;
    auto addMember=[&](std::string id,Vec a,Vec b){
        Member m{d.prefix+"-"+id,"RHS",d.material,a,b,s,s,d.wall,0,d.density};Section sectionResult;
        if(!section(m,&sectionResult,error))return false;
        p.cutMm+=sectionResult.length;p.massKg+=sectionResult.massKg;
        if(!p.rows.empty())p.rows+='\n';p.rows+=encode(m);p.members.push_back(std::move(m));return true;
    };
    if(!addMember("RailL",{0,-y,z},{double(d.length),-y,z})||!addMember("RailR",{0,y,z},{double(d.length),y,z}))return false;
    double last=0;
    for(int i=0;i<d.stations;++i){
        const double x=std::round((s/2+i*spacing)*1000)/1000;
        if(i)p.maxSpanMm=std::max(p.maxSpanMm,x-last);last=x;
        const auto n=std::to_string(i+1);
        if(!addMember("Cross"+n,{x,-y+s/2,z},{x,y-s/2,z})||
           !addMember("LegL"+n,{x,-y,0},{x,-y,d.height-s})||
           !addMember("LegR"+n,{x,y,0},{x,y,d.height-s}))return false;
    }
    *output=std::move(p);if(error)error->clear();return true;
}
struct DriveInput {
    double movingMassKg=120, speedMmSec=500, accelerationMmSec2=400,
        resistanceCoeff=.06, extraResistanceN=20, rollerDiameterMm=100,
        reduction=20, efficiency=.85, service=1.5;
};
struct DrivePlan {
    double runningForceN=0,acceleratingForceN=0,designForceN=0,rollerRpm=0,
        rollerTorqueNm=0,motorRpm=0,motorTorqueNm=0,runningMotorW=0,peakMotorW=0,
        accelerationSeconds=0,accelerationDistanceMm=0;
};
inline bool drive(const DriveInput& d,DrivePlan* output,std::string* error=nullptr){
    using namespace industrial41;
    if(!output||!bounded(d.movingMassKg,0,100000)||!bounded(d.speedMmSec,1,10000)||!bounded(d.accelerationMmSec2,1,20000)||!bounded(d.resistanceCoeff,0,1)||!bounded(d.extraResistanceN,0,1000000)||!bounded(d.rollerDiameterMm,20,2000)||!bounded(d.reduction,1,1000)||!bounded(d.efficiency,.05,1)||!bounded(d.service,1,5))return fail(error,"Invalid drive input. Enter positive speed, acceleration and efficiency.");
    DrivePlan p;const double radiusM=d.rollerDiameterMm/2000, speedM=d.speedMmSec/1000;
    p.runningForceN=d.movingMassKg*9.80665*d.resistanceCoeff+d.extraResistanceN;
    p.acceleratingForceN=p.runningForceN+d.movingMassKg*d.accelerationMmSec2/1000;
    p.designForceN=p.acceleratingForceN*d.service;
    p.rollerRpm=60*d.speedMmSec/(std::numbers::pi*d.rollerDiameterMm);
    p.rollerTorqueNm=p.designForceN*radiusM;
    p.motorRpm=p.rollerRpm*d.reduction;
    p.motorTorqueNm=p.rollerTorqueNm/(d.reduction*d.efficiency);
    p.runningMotorW=p.runningForceN*speedM*d.service/d.efficiency;
    p.peakMotorW=p.designForceN*speedM/d.efficiency;
    p.accelerationSeconds=d.speedMmSec/d.accelerationMmSec2;
    p.accelerationDistanceMm=.5*d.speedMmSec*p.accelerationSeconds;
    *output=p;if(error)error->clear();return true;
}
// Travel time for symmetric acceleration/deceleration, capped by specified speed.
struct MovePlan {double seconds=0,peakSpeedMmSec=0,cruiseSeconds=0;bool triangular=false;};
inline bool move(double distance,double speed,double accel,MovePlan* output,std::string* error=nullptr){
    using namespace industrial41;
    if(!output||!bounded(distance,.001,100000)||!bounded(speed,1,10000)||!bounded(accel,1,20000))return fail(error,"Invalid move distance, speed or acceleration.");
    MovePlan p;const double rampDistance=speed*speed/accel;
    p.triangular=distance<rampDistance;p.peakSpeedMmSec=p.triangular?std::sqrt(distance*accel):speed;
    p.cruiseSeconds=p.triangular?0:(distance-rampDistance)/speed;
    p.seconds=2*p.peakSpeedMmSec/accel+p.cruiseSeconds;
    *output=p;if(error)error->clear();return true;
}
} // namespace cad::conveyor45
