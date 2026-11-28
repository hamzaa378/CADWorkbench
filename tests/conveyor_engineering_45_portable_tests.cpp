#include "core/ConveyorEngineering45.h"
#include <cassert>
#include <iostream>
#include <random>
using namespace cad::conveyor45;
bool near(double a,double b,double tol=1e-8){return std::abs(a-b)<tol;}
int main(){
    FramePlan f;FrameInput d;std::string error;
    assert(frame(d,&f,&error)&&error.empty());assert(f.members.size()==14);
    assert(near(f.cutMm,2*2400+4*680+8*840));
    assert(near(f.massKg,f.cutMm*(60*60-54*54)*7850e-9));
    assert(near(f.maxSpanMm,780));
    std::vector<cad::industrial41::Member> decoded;assert(cad::industrial41::parse(f.rows,&decoded));assert(decoded.size()==f.members.size());
    for(size_t i=0;i<decoded.size();++i)assert(cad::industrial41::encode(decoded[i])==cad::industrial41::encode(f.members[i]));
    const auto original=f.rows;d.width=120;assert(!frame(d,&f,&error)&&f.rows==original);d=FrameInput{};d.stations=9;assert(!frame(d,&f));d=FrameInput{};d.wall=30;assert(!frame(d,&f));d=FrameInput{};d.wall=std::numeric_limits<double>::quiet_NaN();assert(!frame(d,&f));d=FrameInput{};d.prefix="bad id";assert(!frame(d,&f));
    DriveInput input;DrivePlan p;assert(drive(input,&p));assert(near(p.runningForceN,90.60788));assert(near(p.acceleratingForceN,138.60788));assert(near(p.rollerTorqueNm,10.395591));assert(near(p.peakMotorW,p.motorTorqueNm*p.motorRpm*2*std::numbers::pi/60));assert(near(p.accelerationDistanceMm,312.5));
    const auto force=p.designForceN;input.efficiency=0;assert(!drive(input,&p)&&p.designForceN==force);input=DriveInput{};input.speedMmSec=std::numeric_limits<double>::infinity();assert(!drive(input,&p));
    MovePlan m;assert(move(100,500,400,&m)&&m.triangular&&near(m.seconds,1)&&near(m.peakSpeedMmSec,200));assert(move(2000,500,400,&m)&&!m.triangular&&near(m.seconds,5.25));assert(move(625,500,400,&m)&&!m.triangular&&near(m.seconds,2.5));assert(!move(0,500,400,&m));
    std::mt19937 gen(4517);for(int i=0;i<1500;++i){d=FrameInput{};d.section=20+gen()%81;d.length=2000+gen()%15001;d.width=2*d.section+200+gen()%1200;d.height=d.section+200+gen()%1800;d.stations=2+gen()%7;assert(frame(d,&f));assert(f.members.size()==size_t(2+3*d.stations));assert(near(f.cutMm,2*d.length+d.stations*(d.width-2*d.section)+2*d.stations*(d.height-d.section),1e-5));assert(cad::industrial41::parse(f.rows,&decoded));
        input=DriveInput{};input.speedMmSec=1+gen()%10000;input.accelerationMmSec2=1+gen()%20000;input.efficiency=.05+(gen()%951)/1000.;input.reduction=1+gen()%1000;assert(drive(input,&p));assert(near(p.peakMotorW,p.motorTorqueNm*p.motorRpm*2*std::numbers::pi/60,1e-7));assert(p.peakMotorW>=p.runningMotorW);assert(move(d.length,input.speedMmSec,input.accelerationMmSec2,&m));assert(near(m.peakSpeedMmSec*m.peakSpeedMmSec/input.accelerationMmSec2+m.cruiseSeconds*m.peakSpeedMmSec,d.length,1e-6));}
    std::cout<<"PASS: conveyor frame recipe, nominal drive sizing, indexing timing and 1500 deterministic property trials\n";
}
