#pragma once
// Dimension-driven twin-rail linear stage. Millimetres; smooth drive envelopes,
// not a threaded, dynamically coupled or load-rated motion system.
#include "IndustrialShaftLayout35.h"
#include <algorithm>
#include <limits>
namespace cad::stage36 {
using shaft35::Point; using shaft35::Kind; using shaft35::Operation; using shaft35::Definition;
enum class Joint { Fixed, Slide, Rotary };
struct Occurrence { std::size_t definition; std::string name; Point at; std::size_t parent; Joint joint; bool slides=false; };
struct Dimensions { double length=360, railSpacing=100, railDiameter=20, carriageLength=100, screwDiameter=16, radialClearance=.10; bool toolingPlaten=false; };
struct RecipeInfo { Dimensions dimensions; std::string label, revision; Point origin; };
struct Layout {
    std::vector<Definition> definitions; std::vector<Occurrence> bodies;
    double travel=0, axisHeight=0, railWall=0, screwWall=0, carriageWidth=0, baseWidth=0, carriageTop=0;
    double railBore=0, carriageRailSeat=0, driveBore=0, endGap=0;
    std::size_t carriage=0, screw=0;
};
inline bool make(const Dimensions& d,Layout* out,std::string* why=nullptr){
    auto fail=[&](const char* s){if(why)*why=s;return false;};
    auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(!out||!in(d.length,240,600)||!in(d.railSpacing,80,160)||!in(d.railDiameter,16,28)||!in(d.carriageLength,60,160)||!in(d.screwDiameter,12,16)||!in(d.radialClearance,.05,.25))
        return fail("Length 240-600, rail spacing 80-160, rail diameter 16-28, carriage 60-160, screw diameter 12-16, running clearance 0.05-0.25 mm.");
    constexpr double pi=std::numbers::pi, support=20, baseHeight=12, gap=3, seat=.08;
    const double r=d.railDiameter/2,s=d.screwDiameter/2,half=d.railSpacing/2,C=d.carriageLength,L=d.length;
    const double H=2*(r+18),z=baseHeight+H/2,top=z+r+12,carriageBottom=baseHeight+8;
    const double sh=half+r+23,bh=sh+5,ch=half+r+8,boltY=half+r+12;
    const double rb=r+4,nb=s+4,eb=s+3;
    Layout p;p.travel=(L-2*support-C-2*gap)/2;p.axisHeight=z;p.railWall=4-d.radialClearance;p.screwWall=4-d.radialClearance;
    p.carriageWidth=2*ch;p.baseWidth=2*bh;p.carriageTop=top;p.railBore=2*(r+d.radialClearance);p.carriageRailSeat=2*(rb+seat);p.driveBore=2*(s+d.radialClearance);p.endGap=gap;
    if(p.travel<12||half<=rb+nb+2*seat+5||p.railWall<3.5||p.screwWall<3.5)return fail("Insufficient usable stroke, web or bushing wall.");
    auto box=[](Point at,double a,double b,double c){return Operation{Kind::Box,false,at,a,b,c};};
    auto x=[](double radius,double len,Point at={},bool cut=false){return Operation{Kind::CylinderX,cut,at,radius,len};};
    auto zz=[](double radius,double len,Point at={},bool cut=false){return Operation{Kind::CylinderZ,cut,at,radius,len};};
    auto hex=[](double radius,double len,Point at={}){return Operation{Kind::HexZ,false,at,radius,len};};
    auto ring=[&](double a,double b,double len){return pi*(a*a-b*b)*len;};
    auto bore=[&](double radius,double len){return pi*radius*radius*len;};
    const double hexArea=3*std::sqrt(3.0)/2*7.5*7.5,shank=H+24;
    Definition base{"Drilled machine base","BASE","Frame","Four through mounting holes and four fixture holes",false,{box({-10,-bh,0},L+20,2*bh,baseHeight)},(L+20)*2*bh*baseHeight};
    // Fixture holes lie outside the support footprint in the longitudinal overhang.
    for(double a:{10.,L-10})for(double b:{-boltY,boltY}){base.ops.push_back(zz(4.5,14,{a,b,-1},true));base.volume-=bore(4.5,12);}
    for(double a:{-5.,L+5})for(double b:{-half,half}){base.ops.push_back(zz(3,14,{a,b,-1},true));base.volume-=bore(3,12);}
    Definition end{"Bored end support","END","Frame","Three axial bores and two vertical clearance holes",false,{box({0,-sh,0},support,2*sh,H)},support*2*sh*H};
    for(double b:{-half,half}){end.ops.push_back(x(r+.08,support+2,{-1,b,H/2},true));end.volume-=bore(r+.08,support);}
    end.ops.push_back(x(eb+seat,support+2,{-1,0,H/2},true));end.volume-=bore(eb+seat,support);
    for(double b:{-boltY,boltY}){end.ops.push_back(zz(4.5,H+2,{10,b,-1},true));end.volume-=bore(4.5,H);}
    Definition rail{"Ground guide rail","RAIL","Guides","Smooth circular rail envelope",true,{x(r,L)},bore(r,L)};
    Definition endBush{"Drive end bushing","END-BUSH","Drive","Plain sleeve, no bearing rating",true,{x(eb,support),x(s+d.radialClearance,support+2,{-1,0,0},true)},ring(eb,s+d.radialClearance,support)};
    Definition screw{"Drive screw envelope","SCREW","Drive","Smooth shaft envelope; actual threads and helical coupling omitted",true,{x(s,L+16)},bore(s,L+16)};
    Definition collar{"Shaft collar envelope","COLLAR","Drive","Annular axial retention envelope; fastener omitted",true,{x(s+4,4),x(s+.05,6,{-1,0,0},true)},ring(s+4,s+.05,4)};
    Definition carriage{"Machined carriage","CARRIAGE","Slide","Three longitudinal seats and four blind tooling pilot bores",false,{box({0,-ch,carriageBottom-z},C,2*ch,top-carriageBottom)},C*2*ch*(top-carriageBottom)};
    for(double b:{-half,half}){carriage.ops.push_back(x(rb+seat,C+2,{-1,b,0},true));carriage.volume-=bore(rb+seat,C);}
    carriage.ops.push_back(x(nb+seat,C+2,{-1,0,0},true));carriage.volume-=bore(nb+seat,C);
    for(double a:{10.,C-10})for(double b:{-half/2,half/2}){carriage.ops.push_back(zz(2.5,7,{a,b,top-z-6},true));carriage.volume-=bore(2.5,6);}
    Definition sleeve{"Carriage guide sleeve","GUIDE-BUSH","Slide","Two identical plain guide bushings",true,{x(rb,C-2),x(r+d.radialClearance,C,{-1,0,0},true)},ring(rb,r+d.radialClearance,C-2)};
    Definition nut{"Drive nut envelope","DRIVE-NUT","Slide","Annular nut envelope; thread and load model omitted",true,{x(nb,C-2),x(s+d.radialClearance,C,{-1,0,0},true)},ring(nb,s+d.radialClearance,C-2)};
    Definition bolt{"Mounting bolt envelope","BOLT","Hardware","Smooth shank and hex head",true,{zz(4,shank+.2),hex(7.5,5,{0,0,shank})},bore(4,shank)+hexArea*5};
    Definition washer{"Mounting washer","WASHER","Hardware","Annular washer",true,{zz(8.5,2),zz(4.5,4,{0,0,-1},true)},ring(8.5,4.5,2)};
    Definition fastNut{"Mounting nut envelope","NUT","Hardware","Hex nut with smooth clearance bore",true,{hex(7.5,6),zz(4.1,8,{0,0,-1},true)},(hexArea-pi*4.1*4.1)*6};
    p.definitions={std::move(base),std::move(end),std::move(rail),std::move(endBush),std::move(screw),std::move(collar),std::move(carriage),std::move(sleeve),std::move(nut),std::move(bolt),std::move(washer),std::move(fastNut)};
    const double cx=(L-C)/2;
    auto add=[&](std::size_t def,std::string name,Point at,std::size_t parent=0,Joint joint=Joint::Fixed,bool slides=false){p.bodies.push_back({def,std::move(name),at,parent,joint,slides});return p.bodies.size()-1;};
    add(0,"Machine base",{});add(1,"Left end support",{0,0,12});add(1,"Right end support",{L-support,0,12});
    add(2,"Left rail",{0,-half,z});add(2,"Right rail",{0,half,z});
    add(3,"Left end bushing",{0,0,z},1);add(3,"Right end bushing",{L-support,0,z},2);
    p.screw=add(4,"Drive screw",{-8,0,z},0,Joint::Rotary);
    add(5,"Left collar",{-6,0,z},p.screw);add(5,"Right collar",{L+2,0,z},p.screw);
    p.carriage=add(6,"Machined carriage",{cx,0,z},0,Joint::Slide,true);
    add(7,"Left guide sleeve",{cx+1,-half,z},p.carriage,Joint::Fixed,true);add(7,"Right guide sleeve",{cx+1,half,z},p.carriage,Joint::Fixed,true);
    add(8,"Drive nut",{cx+1,0,z},p.carriage,Joint::Fixed,true);
    int i=0;for(double a:{10.,L-10})for(double b:{-boltY,boltY}){
        const auto tag=" "+std::to_string(++i);add(9,"Support bolt"+tag,{a,b,-10});add(10,"Top washer"+tag,{a,b,12+H});add(10,"Bottom washer"+tag,{a,b,-2});add(11,"Support nut"+tag,{a,b,-8});
    }
    if(d.toolingPlaten){
        // Plate with four recessed mounting holes aligned with carriage pilot bores;
        // nine independent blind tooling pilot holes. Screw threads are omitted.
        constexpr double thick=12, throughR=2.75, recessR=4.5, recessDepth=5;
        Definition platen{"Tooling platen","PLATEN","Tooling","Machined plate; four counterbores and nine blind tooling pilot holes",false,{box({0,-ch,0},C,2*ch,thick)},C*2*ch*thick};
        for(double a:{10.,C-10})for(double b:{-half/2,half/2}){
            platen.ops.push_back(zz(throughR,thick+2,{a,b,-1},true));platen.volume-=bore(throughR,thick);
            platen.ops.push_back(zz(recessR,recessDepth+1,{a,b,thick-recessDepth},true));platen.volume-=(bore(recessR,recessDepth)-bore(throughR,recessDepth));
        }
        for(double a:{C*.3,C*.5,C*.7})for(double b:{-half*.8,0.,half*.8}){
            // Check the pilot circle stays clear of each counterbore and plate edge.
            for(double mx:{10.,C-10})for(double my:{-half/2,half/2})if(std::hypot(a-mx,b-my)<=recessR+2.1+1)return fail("Tooling pilot conflicts with mounting recess.");
            if(a<=3.1||C-a<=3.1||ch-std::abs(b)<=3.1)return fail("Tooling pilot edge ligament too small.");
            platen.ops.push_back(zz(2.1,9,{a,b,thick-8},true));platen.volume-=bore(2.1,8);
        }
        constexpr double headR=4,headHeight=4,shankLength=12,shankR=2.4;
        const double smallHex=3*std::sqrt(3.0)/2*headR*headR;
        Definition toolingBolt{"Recessed tooling screw envelope","TOOL-SCREW","Tooling","Smooth shank seated into pilot bore; threads and preload omitted",true,{zz(shankR,shankLength+.2),hex(headR,headHeight,{0,0,shankLength})},bore(shankR,shankLength)+smallHex*headHeight};
        p.definitions.push_back(std::move(platen));p.definitions.push_back(std::move(toolingBolt));
        const auto platenId=add(12,"Tooling platen",{cx,0,top},p.carriage,Joint::Fixed,true);
        int k=0;for(double a:{10.,C-10})for(double b:{-half/2,half/2})add(13,"Tooling screw "+std::to_string(++k),{cx+a,b,top-5},platenId,Joint::Fixed,true);
        p.carriageTop=top+thick;
    }
    *out=std::move(p);if(why)why->clear();return true;
}
// Transparent, assumption-driven mechanical sizing worksheet; separate from CAD geometry.
struct Duty {double axialForceN=250, speedMmS=25, leadMm=5, efficiency=.35, steelE=200000, screwRootDiameter=12, unsupportedLength=360, effectiveLengthFactor=1, railLoadN=500;};
struct Sizing {double screwRpm=0,driveTorqueNm=0,inputPowerW=0,eulerLoadN=0,bucklingRatio=0,railDeflectionMm=0,railBendingMPa=0;};
inline bool size(const Dimensions& d,const Duty& a,Sizing* out,std::string* why=nullptr){
    auto fail=[&](const char* s){if(why)*why=s;return false;};
    Layout p;if(!make(d,&p,why))return false;
    auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(!out||!in(a.axialForceN,1,100000)||!in(a.speedMmS,.1,1000)||!in(a.leadMm,.5,50)||!in(a.efficiency,.05,1)||!in(a.steelE,1000,400000)||!in(a.screwRootDiameter,3,d.screwDiameter)||!in(a.unsupportedLength,10,3000)||!in(a.effectiveLengthFactor,.5,2)||!in(a.railLoadN,1,100000))return fail("Invalid duty, screw root, modulus, support span or efficiency.");
    const double pi=std::numbers::pi,I=pi*std::pow(a.screwRootDiameter,4)/64,Ir=pi*std::pow(d.railDiameter,4)/64,span=d.length-20;
    Sizing s;s.screwRpm=60*a.speedMmS/a.leadMm;s.driveTorqueNm=a.axialForceN*a.leadMm/(2*pi*a.efficiency*1000);s.inputPowerW=a.axialForceN*a.speedMmS/(1000*a.efficiency);
    s.eulerLoadN=pi*pi*a.steelE*I/std::pow(a.effectiveLengthFactor*a.unsupportedLength,2);s.bucklingRatio=s.eulerLoadN/a.axialForceN;
    // Simply-supported rails, equal load share, central point load. No dynamic or contact stiffness.
    s.railDeflectionMm=(a.railLoadN/2)*std::pow(span,3)/(48*a.steelE*Ir);s.railBendingMPa=(a.railLoadN/2)*span/4*(d.railDiameter/2)/Ir;
    *out=s;if(why)why->clear();return true;
}
// Worst-case bilateral diameter stacks and conservative misalignment allowance.
// Inputs are explicit user assumptions, not a standards-based tolerance class.
struct Tolerances {double boreDiameterPlusMinus=.025, shaftDiameterPlusMinus=.020, guideCentreOffset=.020, guideAngleDegrees=.010, driveCentreOffset=.020, boltCentreOffset=.10, axialStopStack=.20;};
struct FitReview {
    double minimumRunning=0,maximumRunning=0,minimumSeat=0,maximumSeat=0;
    double guideAngularAllowance=0,effectiveGuideGap=0,effectiveDriveGap=0,effectiveBoltGap=0,minimumEndGap=0;
    bool risk=false;
};
inline bool toleranceReview(const Dimensions& d,const Tolerances& a,FitReview* out,std::string* why=nullptr){
    auto fail=[&](const char* s){if(why)*why=s;return false;};
    Layout p;if(!make(d,&p,why))return false;
    auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(!out||!in(a.boreDiameterPlusMinus,0,1)||!in(a.shaftDiameterPlusMinus,0,1)||!in(a.guideCentreOffset,0,2)||!in(a.guideAngleDegrees,0,1)||!in(a.driveCentreOffset,0,2)||!in(a.boltCentreOffset,0,2)||!in(a.axialStopStack,0,10))return fail("Tolerance assumptions must be finite and within the worksheet limits.");
    FitReview f;const double radialStack=(a.boreDiameterPlusMinus+a.shaftDiameterPlusMinus)/2;
    f.minimumRunning=d.radialClearance-radialStack;f.maximumRunning=d.radialClearance+radialStack;
    f.minimumSeat=.08-radialStack;f.maximumSeat=.08+radialStack;
    // Conservative angular offset across the full engaged sleeve length, not a
    // statistical RSS estimate. It does not solve elastic alignment or fit force.
    f.guideAngularAllowance=(d.carriageLength-2)*std::tan(a.guideAngleDegrees*std::numbers::pi/180);
    f.effectiveGuideGap=f.minimumRunning-a.guideCentreOffset-f.guideAngularAllowance;
    f.effectiveDriveGap=f.minimumRunning-a.driveCentreOffset;
    f.effectiveBoltGap=.5-radialStack-a.boltCentreOffset;
    f.minimumEndGap=p.endGap-a.axialStopStack;
    f.risk=std::min({f.minimumRunning,f.minimumSeat,f.effectiveGuideGap,f.effectiveDriveGap,f.effectiveBoltGap,f.minimumEndGap})<=0;
    *out=f;if(why)why->clear();return true;
}
} // namespace cad::stage36
