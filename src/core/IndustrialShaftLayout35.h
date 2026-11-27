#pragma once
// Millimetres. Nominal geometry only: no thread, load, fit-class or supplier certification.
#include <cmath>
#include <numbers>
#include <string>
#include <vector>
#include <utility>
namespace cad::shaft35 {
struct Dimensions { double shaftDiameter=30, hubLength=60, radialClearance=0.10, seatClearance=0.05; int bolts=4; };
struct Point { double x=0,y=0,z=0; };
enum class Kind { CylinderZ, CylinderX, Box, HexZ };
struct Operation { Kind kind; bool cut; Point at; double a,b,c=0; }; // cylinder/hex radius,length; box XYZ
struct Definition { std::string name,number,group,description; bool purchased=false; std::vector<Operation> ops; double volume=0; }; // volume zero: cross-bored part, no closed-form oracle
struct Occurrence { std::size_t definition; std::string name; Point at; double roll=0; std::size_t parent=0; bool rotating=false; };
struct Layout { std::vector<Definition> definitions; std::vector<Occurrence> bodies; double flangeRadius=0, boltCircleDiameter=0, axialGap=0, bushWall=0, holeEdge=0, boltPitch=0; };
inline bool make(const Dimensions& d,Layout* out,std::string* why=nullptr){
    auto fail=[&](const char* s){if(why)*why=s;return false;};
    auto within=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
    if(!out||!within(d.shaftDiameter,20,50)||!within(d.hubLength,45,100)||!within(d.radialClearance,.05,.30)||!within(d.seatClearance,.02,.20)||(d.bolts!=4&&d.bolts!=6&&d.bolts!=8))return fail("Shaft diameter 20-50 mm, hub 45-100 mm, radial running clearance 0.05-0.30 mm, radial seat clearance 0.02-0.20 mm, 4/6/8 mounting bolts.");
    const double r=d.shaftDiameter/2,h=d.hubLength,ri=r+d.radialClearance,ro=r+5,seat=ro+d.seatClearance,hub=r+13,flange=r+38,bc=r+27,plate=2*(flange+8),pi=std::numbers::pi;
    const double shoulder=h+27.25, pinZ=5.875;
    Layout p;p.flangeRadius=flange;p.boltCircleDiameter=2*bc;p.axialGap=.25;p.bushWall=ro-ri;p.holeEdge=flange-bc-4.5;p.boltPitch=2*bc*std::sin(pi/d.bolts);
    if(p.bushWall<4||p.holeEdge<4||p.boltPitch<=17||bc-8.5<=hub||r+10<=r+8||h<=40)return fail("Nominal wall, edge, bolt or sleeve spacing is insufficient.");
    auto cyl=[](double radius,double len,Point at={},bool cut=false){return Operation{Kind::CylinderZ,cut,at,radius,len};};
    auto cross=[](double radius,double len,Point at={},bool cut=false){return Operation{Kind::CylinderX,cut,at,radius,len};};
    auto hex=[](double radius,double len,Point at={}){return Operation{Kind::HexZ,false,at,radius,len};};
    auto ring=[&](double outer,double inner,double len){return pi*(outer*outer-inner*inner)*len;};
    const double hexArea=3*std::sqrt(3.0)/2*7.5*7.5;
    // 0: square fixture plate with centre opening and repeated clearance drilling.
    Definition base{"Mounting plate","PLATE","Stationary","Drilled mounting plate",false,{{Kind::Box,false,{-plate/2,-plate/2,0},plate,plate,12},cyl(r+10,14,{0,0,-1},true)},plate*plate*12-pi*(r+10)*(r+10)*12};
    // 1: one solid housing, integral flange and machined through bore.
    Definition housing{"Flanged housing","HOUSING","Stationary","Integral flange and bored bearing seat",false,{cyl(flange,12),cyl(hub,h+.2,{0,0,11.8}),cyl(seat,h+14,{0,0,-1},true)},ring(flange,seat,12)+ring(hub,seat,h)};
    for(int i=0;i<d.bolts;++i){const double t=2*pi*i/d.bolts;Point q{bc*std::cos(t),bc*std::sin(t),-1};base.ops.push_back(cyl(4.5,14,q,true));housing.ops.push_back(cyl(4.5,14,q,true));base.volume-=pi*4.5*4.5*12;housing.volume-=pi*4.5*4.5*12;}
    // 2: same flanged bush at both ends; lower occurrence is flipped, not duplicated definition.
    Definition bush{"Flanged plain bushing","BUSH","Stationary","Flanged sleeve with nominal running clearance",false,{cyl(ro,20.2),cyl(r+8,3,{0,0,20}),cyl(ri,25,{0,0,-1},true)},ring(ro,ri,20)+ring(r+8,ri,3)};
    // 3: shaft journal, integral output flange, four tapped-hole pilot bores, retention cross bore.
    Definition shaft{"Stepped output shaft","SHAFT","Rotor","Journal and integral output flange; pilot holes, no threads",false,{cyl(r,shoulder+10.2),cyl(r+10,8,{0,0,shoulder+10}),cross(2.1,2*r+2,{-r-1,0,pinZ+10},true)},0};
    for(int i=0;i<4;++i){const double t=2*pi*i/4;shaft.ops.push_back(cyl(2.1,10,{(r+5)*std::cos(t),(r+5)*std::sin(t),shoulder+9},true));}
    Definition collar{"Cross-pinned retaining collar","COLLAR","Rotor","Annular collar with diametric pin bore",false,{cyl(r+8,5.75),cyl(r+.05,7.75,{0,0,-1},true),cross(2.1,2*(r+8)+2,{-r-9,0,pinZ-3},true)},0};
    Definition pin{"Retention pin","PIN","Rotor","Plain pin envelope; retention/load not certified",true,{cross(2,2*(r+8)-.5)},pi*4*(2*(r+8)-.5)};
    Definition bolt{"Nominal 8 mm mounting bolt","BOLT","Mounting hardware","Smooth shank and hex head; thread omitted",true,{cyl(4,36.2),hex(7.5,5,{0,0,36})},pi*16*36+hexArea*5};
    // Hex head's 0.2 mm construction overlap fully encloses the shank.
    Definition washer{"Mounting washer","WASHER","Mounting hardware","Nominal washer envelope",true,{cyl(8.5,2),cyl(4.5,4,{0,0,-1},true)},ring(8.5,4.5,2)};
    Definition nut{"Nominal mounting nut","NUT","Mounting hardware","Hex nut envelope; bore clearance, no threads",true,{hex(7.5,6),cyl(4.1,8,{0,0,-1},true)},(hexArea-pi*4.1*4.1)*6};
    p.definitions={std::move(base),std::move(housing),std::move(bush),std::move(shaft),std::move(collar),std::move(pin),std::move(bolt),std::move(washer),std::move(nut)};
    p.bodies={{0,"Mounting plate",{},0,0,false},{1,"Flanged housing",{0,0,12},0,0,false},{2,"Upper bushing",{0,0,h+4},0,1,false},{2,"Lower bushing",{0,0,32},180,1,false},{3,"Stepped output shaft",{0,0,-10},0,1,true},{4,"Retaining collar",{0,0,3},0,4,false},{5,"Retention pin",{-r-7.75,0,pinZ},0,4,false}};
    for(int i=0;i<d.bolts;++i){const double t=2*pi*i/d.bolts,x=bc*std::cos(t),y=bc*std::sin(t);const auto suffix=" "+std::to_string(i+1);p.bodies.push_back({6,"Bolt"+suffix,{x,y,-10},0,0,false});p.bodies.push_back({7,"Upper washer"+suffix,{x,y,24},0,0,false});p.bodies.push_back({7,"Lower washer"+suffix,{x,y,-2},0,0,false});p.bodies.push_back({8,"Nut"+suffix,{x,y,-8},0,0,false});}
    *out=std::move(p);if(why)why->clear();return true;
}
} // namespace cad::shaft35
