#pragma once
// Stacked orthogonal positioning machine. Units mm, N, seconds. Nominal geometry only.
#include "IndustrialShaftLayout35.h"
#include "AssemblyJointPosePlanner29.h"
#include <array>
#include <algorithm>
#include <limits>
namespace cad::cartesian37 {
using shaft35::Point; using shaft35::Kind; using shaft35::Operation; using shaft35::Definition;
struct Dimensions {double x=360,y=300,z=240,carriage=64,clearance=.10;};
struct Occurrence {size_t definition,parent;std::string name; Point at; int orientation; bool slide;};
struct Layout {std::vector<Definition> definitions;std::vector<Occurrence> bodies;std::array<double,3> travel{};std::array<size_t,3> slides{};Point toolHome;};
// Rotation matrices: local X to world X/Y/Z; determinant +1.
inline Point orient(int axis,Point v){if(axis==1)return {-v.y,v.x,v.z};if(axis==2)return {-v.z,v.y,v.x};return v;}
inline Point add(Point a,Point b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Point axisVector(int i){return orient(i,{1,0,0});}
inline bool make(const Dimensions& d,Layout* output,std::string* error=nullptr){
    auto fail=[&](const char* message){if(error)*error=message;return false;};
    auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    if(!output||!in(d.x,200,650)||!in(d.y,180,600)||!in(d.z,160,500)||!in(d.carriage,50,100)||!in(d.clearance,.05,.25))return fail("Axis lengths X 200-650, Y 180-600, Z 160-500; carriage 50-100; radial clearance 0.05-0.25 mm.");
    constexpr double pi=std::numbers::pi;
    const double C=d.carriage,cl=d.clearance;
    auto box=[](Point p,double a,double b,double c){return Operation{Kind::Box,false,p,a,b,c};};
    auto cx=[](Point p,double r,double len,bool cut=false){return Operation{Kind::CylinderX,cut,p,r,len};};
    auto cz=[](Point p,double r,double len,bool cut=false){return Operation{Kind::CylinderZ,cut,p,r,len};};
    auto circle=[&](double r,double len){return pi*r*r*len;};
    auto ring=[&](double r,double b,double len){return circle(r,len)-circle(b,len);};
    Layout p;std::array<double,3> lengths{d.x,d.y,d.z};
    // The upper stage base lies on the previous moving platen. Each local base
    // extends in +X only; the Z axis starts at the Y platen elevation.
    const std::array<Point,3> bases{{{0,0,0},{d.x/2,-d.y/2,58},{d.x/2,0,116}}};
    size_t parent=0;
    for(int a=0;a<3;++a){
        const double L=lengths[a],mid=(L-C)/2;
        p.travel[a]=mid-23;
        if(p.travel[a]<8)return fail("Insufficient stroke after end supports and stop gaps.");
        const std::string prefix=std::string(1,"XYZ"[a])+"-";
        const size_t k=p.definitions.size();
        Definition base{"Drilled base",prefix+"BASE",prefix+"Frame","Four mounting holes",false,{box({0,-45,0},L,90,12)},L*90*12};
        for(double x:{10.,L-10})for(double y:{-39.,39.}){base.ops.push_back(cz({x,y,-1},3,14,true));base.volume-=circle(3,12);}
        Definition end{"Triple-bored end support",prefix+"END",prefix+"Frame","Guide and drive bores",false,{box({0,-35,0},20,70,36)},20*70*36};
        for(double y:{-25.,0.,25.}){const double r=y==0?5+cl:6+cl;end.ops.push_back(cx({-1,y,18},r,22,true));end.volume-=circle(r,20);}
        Definition rail{"Guide rod",prefix+"RAIL",prefix+"Guides","Smooth guide envelope",true,{cx({},6,L)},circle(6,L)};
        Definition screw{"Drive screw envelope",prefix+"SCREW",prefix+"Drive","Smooth drive; threads omitted",true,{cx({},5,L)},circle(5,L)};
        Definition carriage{"Machined slide carriage",prefix+"CARR",prefix+"Slide","Three bushing seats",false,{box({0,-35,-12},C,70,24)},C*70*24};
        for(double y:{-25.,0.,25.}){const double r=y==0?8.05:9.05;carriage.ops.push_back(cx({-1,y,0},r,C+2,true));carriage.volume-=circle(r,C);}
        Definition sleeve{"Guide sleeve",prefix+"SLEEVE",prefix+"Slide","Plain sleeve envelope",true,{cx({},9,C-2),cx({-1,0,0},6+cl,C,true)},ring(9,6+cl,C-2)};
        Definition nut{"Drive nut envelope",prefix+"NUT",prefix+"Slide","Threadless nominal nut",true,{cx({},8,C-2),cx({-1,0,0},5+cl,C,true)},ring(8,5+cl,C-2)};
        Definition platen{"Tooling platen",prefix+"PLATEN",prefix+"Slide","Four blind mounting pilot holes",false,{box({0,-30,0},C,60,16)},C*60*16};
        for(double x:{10.,C-10})for(double y:{-20.,20.}){platen.ops.push_back(cz({x,y,10},2.5,7,true));platen.volume-=circle(2.5,6);}
        p.definitions.insert(p.definitions.end(),{base,end,rail,screw,carriage,sleeve,nut,platen});
        auto body=[&](size_t def,const char* name,Point local,size_t par,bool slide=false){size_t id=p.bodies.size();p.bodies.push_back({k+def,par,prefix+name,add(bases[a],orient(a,local)),a,slide});return id;};
        const size_t root=body(0,"Base",{},parent);
        body(1,"Near support",{0,0,12},root);body(1,"Far support",{L-20,0,12},root);
        body(2,"Left guide",{0,-25,30},root);body(2,"Right guide",{0,25,30},root);body(3,"Drive screw",{0,0,30},root);
        const size_t slider=body(4,"Carriage",{mid,0,30},root,true);p.slides[a]=slider;
        body(5,"Left sleeve",{mid+1,-25,30},slider);body(5,"Right sleeve",{mid+1,25,30},slider);body(6,"Drive nut",{mid+1,0,30},slider);
        parent=body(7,"Tooling platen",{mid,0,42},slider);
        if(a==2)p.toolHome=add(bases[a],orient(a,{L/2,0,58}));
    }
    *output=std::move(p);if(error)error->clear();return true;
}
inline bool toolPosition(const Layout& p,const std::array<double,3>& q,Point* output,std::string* error=nullptr){
    if(!output||p.bodies.size()!=33){if(error)*error="Invalid machine layout/output.";return false;}
    for(int i=0;i<3;++i)if(!std::isfinite(q[i])||!std::isfinite(p.travel[i])||p.travel[i]<=0||std::abs(q[i])>p.travel[i]){if(error)*error="Coordinate exceeds travel.";return false;}
    *output=add(p.toolHome,{q[0],q[1],q[2]});if(error)error->clear();return true;
}
inline bool coordinatesForTool(const Layout& p,Point target,std::array<double,3>* output,std::string* error=nullptr){
    if(!output){if(error)*error="Missing coordinate output.";return false;}
    std::array<double,3> q{target.x-p.toolHome.x,target.y-p.toolHome.y,target.z-p.toolHome.z};Point checked;
    if(!toolPosition(p,q,&checked,error))return false;*output=q;return true;
}
inline bool replay(const Layout& p,const std::array<double,3>& q,pose29::Replay* output,std::string* error=nullptr){
    Point ignored;if(!toolPosition(p,q,&ignored,error))return false;
    std::vector<std::string> ids;std::vector<pose29::Joint> joints;
    for(size_t i=0;i<p.bodies.size();++i)ids.push_back(std::to_string(i));
    for(size_t i=1;i<p.bodies.size();++i){const auto& b=p.bodies[i];if(b.parent>=i){if(error)*error="Invalid hierarchy.";return false;}const auto& par=p.bodies[b.parent];pose29::Joint j;j.parent=ids[b.parent];j.child=ids[i];j.zeroChildInParent.t={b.at.x-par.at.x,b.at.y-par.at.y,b.at.z-par.at.z};
        if(b.slide){const int a=b.orientation;if(a<0||a>2){if(error)*error="Invalid slide axis.";return false;}const auto v=axisVector(a);j.kind=pose29::JointType::Prismatic;j.axisParent={v.x,v.y,v.z};j.minimum=-p.travel[a];j.maximum=p.travel[a];j.keyframes={{0,0},{1,q[a]}};}else j.keyframes={{0,0},{1,0}};
        joints.push_back(j);
    }
    pose29::Rigid root;root.t={p.bodies.front().at.x,p.bodies.front().at.y,p.bodies.front().at.z};return pose29::plan(ids,ids.front(),root,joints,{0,1},output,error);
}
// Uniform density by procurement class is an explicit worksheet assumption,
// not a material assignment or authoritative mass property of the native scene.
struct MassBudget {double totalKg=0;std::array<double,3> movingKg{};};
inline bool massBudget(const Layout& p,double manufacturedDensity,double purchasedDensity,MassBudget* output,std::string* error=nullptr){
    auto fail=[&](const char* s){if(error)*error=s;return false;};
    auto density=[](double d){return std::isfinite(d)&&d>0&&d<=30000;};
    if(!output||p.bodies.size()!=33||p.definitions.size()!=24||!density(manufacturedDensity)||!density(purchasedDensity))return fail("Invalid layout or assumed density (0-30000 kg/m3).");
    MassBudget result;std::vector<unsigned> masks;unsigned slides=0;
    for(size_t i=0;i<p.bodies.size();++i){const auto& b=p.bodies[i];if(b.definition>=p.definitions.size()||(i&&b.parent>=i)||(!i&&b.slide))return fail("Invalid machine occurrence hierarchy.");
        unsigned mask=i?masks[b.parent]:0;if(b.slide){if(b.orientation<0||b.orientation>2||(slides&(1u<<b.orientation))||p.slides[b.orientation]!=i)return fail("Invalid or repeated axis.");mask|=1u<<b.orientation;slides|=1u<<b.orientation;}
        masks.push_back(mask);const auto& def=p.definitions[b.definition];if(!std::isfinite(def.volume)||def.volume<=0||def.volume>1e12)return fail("Invalid component volume.");
        const double mass=def.volume*(def.purchased?purchasedDensity:manufacturedDensity)*1e-9;result.totalKg+=mass;for(int a=0;a<3;++a)if(mask&(1u<<a))result.movingKg[a]+=mass;
    }
    if(slides!=7||!(result.totalKg>result.movingKg[0]&&result.movingKg[0]>result.movingKg[1]&&result.movingKg[1]>result.movingKg[2]&&result.movingKg[2]>0))return fail("Inconsistent nested moving masses.");
    *output=result;if(error)error->clear();return true;
}
struct DriveInputs {double movingMassKg=12,payloadKg=2,acceleration=1,frictionForceN=20,leadMm=5,efficiency=.35,feedMmPerSec=30,safetyFactor=1.5;};
struct DriveResult {double horizontalForceN,verticalUpForceN,horizontalTorqueNm,verticalTorqueNm,rpm,verticalPowerW;};
inline bool sizeDrives(const DriveInputs& d,DriveResult* output,std::string* error=nullptr){
    auto in=[](double v,double a,double b){return std::isfinite(v)&&v>=a&&v<=b;};
    if(!output||!in(d.movingMassKg,.01,1000)||!in(d.payloadKg,0,1000)||!in(d.acceleration,0,50)||!in(d.frictionForceN,0,10000)||!in(d.leadMm,.1,100)||!in(d.efficiency,.05,1)||!in(d.feedMmPerSec,.1,1000)||!in(d.safetyFactor,1,10)){if(error)*error="Invalid drive sizing inputs.";return false;}
    const double m=d.movingMassKg+d.payloadKg, h=(m*d.acceleration+d.frictionForceN)*d.safetyFactor,v=(m*(9.80665+d.acceleration)+d.frictionForceN)*d.safetyFactor,k=d.leadMm/(2000*std::numbers::pi*d.efficiency);
    *output={h,v,h*k,v*k,60*d.feedMmPerSec/d.leadMm,v*d.feedMmPerSec/(1000*d.efficiency)};if(error)error->clear();return true;
}
} // namespace cad::cartesian37
