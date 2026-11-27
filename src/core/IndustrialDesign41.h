#pragma once
// User-defined square-ended straight members and nominal external spur drive sizing.
// No automatic mitres, welds, tooth strength, gear mesh geometry or certification.
#include "LinearStockPlan39.h"
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <numbers>
#include <sstream>
namespace cad::industrial41 {
using Vec=std::array<double,3>;
inline Vec add(Vec a,Vec b){for(int i=0;i<3;++i)a[i]+=b[i];return a;}
inline Vec sub(Vec a,Vec b){for(int i=0;i<3;++i)a[i]-=b[i];return a;}
inline Vec mul(Vec a,double k){for(auto& v:a)v*=k;return a;}
inline double dot(Vec a,Vec b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline Vec cross(Vec a,Vec b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline double norm(Vec a){return std::sqrt(dot(a,a));}
inline bool bounded(double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;}
inline bool precision(double v){return std::abs(v*1000-std::round(v*1000))<1e-5;}
inline bool code(const std::string& v,size_t cap){if(v.empty()||v.size()>cap)return false;for(unsigned char c:v)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;return true;}
inline bool fail(std::string* error,const std::string& msg){if(error)*error=msg;return false;}
struct Member {std::string id,kind,material;Vec start{},end{};double width=0,height=0,wall=0,roll=0,density=0;};
struct Section {double area=0,length=0,volume=0,massKg=0;Vec x{},y{},z{};std::string group;};
inline std::string units(double v){return std::to_string(std::llround(v*1000));}
inline bool section(const Member& m,Section* out,std::string* error=nullptr){
    if(!out||!code(m.id,32)||!code(m.material,20)||!bounded(m.width,1,1000)||!bounded(m.height,1,1000)||!bounded(m.wall,0,500)||!bounded(m.roll,-180,180)||!bounded(m.density,1,30000))return fail(error,"Invalid identifier, dimensions, roll or density.");
    for(double v:{m.width,m.height,m.wall,m.roll,m.density})if(!precision(v))return fail(error,"Use at most three decimal places.");
    for(auto p:{m.start,m.end})for(double v:p)if(!bounded(v,-100000,100000)||!precision(v))return fail(error,"Path coordinates must be within +/-100000 mm to three decimals.");
    Section r;Vec delta=sub(m.end,m.start);r.length=norm(delta);if(!bounded(r.length,1,100000))return fail(error,"Path length must be 1..100000 mm.");
    const double w=m.width,h=m.height,t=m.wall,pi=std::numbers::pi;
    if(m.kind=="RECT"&&t==0)r.area=w*h;
    else if(m.kind=="RHS"&&t>=.1&&2*t<std::min(w,h))r.area=w*h-(w-2*t)*(h-2*t);
    else if(m.kind=="CHS"&&w==h&&t>=.1&&2*t<w)r.area=pi*t*(w-t);
    else if(m.kind=="L"&&t>=.1&&t<std::min(w,h))r.area=t*(w+h-t);
    else if(m.kind=="I"&&t>=.1&&2*t<h&&t<w)r.area=2*w*t+(h-2*t)*t;
    else return fail(error,"Unsupported section or impossible wall: RECT requires t=0; CHS requires w=h; RHS/L/I require positive fitting walls.");
    r.z=mul(delta,1/r.length);Vec reference=std::abs(r.z[0])<.95?Vec{1,0,0}:Vec{0,1,0};Vec x=sub(reference,mul(r.z,dot(reference,r.z)));x=mul(x,1/norm(x));Vec y=cross(r.z,x);const double a=m.roll*pi/180;r.x=add(mul(x,std::cos(a)),mul(y,std::sin(a)));r.y=cross(r.z,r.x);
    r.volume=r.area*r.length;r.massKg=r.volume*m.density*1e-9;
    r.group=m.kind+"-"+units(w)+"x"+units(h)+"x"+units(t)+"um-"+m.material+"-rho"+units(m.density);
    *out=std::move(r);if(error)error->clear();return true;
}
inline bool parse(const std::string& text,std::vector<Member>* output,std::string* error=nullptr){
    if(!output||text.empty()||text.size()>32000)return fail(error,"Provide 1..48 member rows (32000 characters maximum).");
    std::istringstream file(text);file.imbue(std::locale::classic());std::vector<Member> staged;std::set<std::string> ids;std::string line;int number=0;
    while(std::getline(file,line)){++number;std::istringstream row(line);row.imbue(std::locale::classic());row>>std::ws;if(row.eof())continue;Member m;std::string extra;
        if(!(row>>m.id>>m.kind>>m.start[0]>>m.start[1]>>m.start[2]>>m.end[0]>>m.end[1]>>m.end[2]>>m.width>>m.height>>m.wall>>m.roll>>m.material>>m.density)||(row>>extra))return fail(error,"Invalid member row "+std::to_string(number)+" (14 whitespace-separated fields required).");
        Section s;std::string why;if(!section(m,&s,&why))return fail(error,"Row "+std::to_string(number)+": "+why);
        if(!ids.insert(m.id).second||staged.size()>=48)return fail(error,"Duplicate member ID or more than 48 members.");staged.push_back(std::move(m));}
    if(staged.empty())return fail(error,"No member rows.");*output=std::move(staged);if(error)error->clear();return true;
}
inline std::string encode(const Member& m){std::ostringstream s;s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(3)<<m.id<<' '<<m.kind;for(auto p:{m.start,m.end})for(double v:p)s<<' '<<v;s<<' '<<m.width<<' '<<m.height<<' '<<m.wall<<' '<<m.roll<<' '<<m.material<<' '<<m.density;return s.str();}
inline std::string example(){return "Rail1 RHS 0 0 0 1000 0 0 50 50 3 0 S235 7850\nRail2 RHS 0 600 0 1000 600 0 50 50 3 0 S235 7850\nCross1 RHS 50 25 0 50 575 0 50 50 3 0 S235 7850\nCross2 RHS 950 25 0 950 575 0 50 50 3 0 S235 7850\nPost1 RHS 50 0 25 50 0 425 50 50 3 0 S235 7850\nPost2 RHS 950 0 25 950 0 425 50 50 3 0 S235 7850";}
struct GearStage {int driver=20,driven=60;double module=2,pressureDeg=20,face=20,driverBore=10,drivenBore=20,efficiency=.95;};
struct GearStudy {double ratio=0,driverPitch=0,drivenPitch=0,centre=0,driverRoot=0,drivenRoot=0,driverTip=0,drivenTip=0,contactRatio=0,outputRpm=0,outputNm=0,outputW=0,lossW=0,tangentialN=0,radialN=0;bool undercutRisk=false,contactWarning=false;};
inline bool gear(const GearStage& g,double rpm,double torque,double service,GearStudy* output,std::string* error=nullptr){
    if(!output||g.driver<12||g.driver>120||g.driven<12||g.driven>120||!bounded(g.module,.5,20)||!bounded(g.pressureDeg,14.5,25)||!bounded(g.face,1,500)||!bounded(g.driverBore,.1,2000)||!bounded(g.drivenBore,.1,2000)||!bounded(g.efficiency,.1,1)||!bounded(rpm,0,100000)||!bounded(torque,0,100000)||!bounded(service,1,5))return fail(error,"Invalid gear or input operating values.");
    GearStudy r;const double a=g.pressureDeg*std::numbers::pi/180,cs=std::cos(a);r.ratio=static_cast<double>(g.driven)/g.driver;r.driverPitch=g.module*g.driver;r.drivenPitch=g.module*g.driven;r.centre=(r.driverPitch+r.drivenPitch)/2;r.driverRoot=r.driverPitch-2.5*g.module;r.drivenRoot=r.drivenPitch-2.5*g.module;r.driverTip=r.driverPitch+2*g.module;r.drivenTip=r.drivenPitch+2*g.module;
    if(g.driverBore>=r.driverRoot||g.drivenBore>=r.drivenRoot)return fail(error,"A bore reaches the nominal tooth root diameter.");
    const double b1=r.driverPitch*cs/2,b2=r.drivenPitch*cs/2;
    r.contactRatio=(std::sqrt(std::pow(r.driverTip/2,2)-b1*b1)+std::sqrt(std::pow(r.drivenTip/2,2)-b2*b2)-r.centre*std::sin(a))/(std::numbers::pi*g.module*cs);
    r.undercutRisk=std::min(g.driver,g.driven)<2/std::pow(std::sin(a),2);r.contactWarning=r.contactRatio<1;
    r.outputRpm=-rpm/r.ratio;r.outputNm=torque*r.ratio*g.efficiency;r.outputW=std::abs(r.outputRpm)*2*std::numbers::pi/60*r.outputNm;r.lossW=rpm*2*std::numbers::pi/60*torque-r.outputW;r.tangentialN=torque*2000/r.driverPitch*service;r.radialN=r.tangentialN*std::tan(a);
    *output=r;if(error)error->clear();return true;
}
// Ideal lead screw motion and raising torque; efficiency is an explicit input.
struct ScrewStudy {double travelMm=0,speedMmSec=0,requiredNm=0,inputW=0;};
inline bool screw(double lead,double turns,double rpm,double force,double efficiency,double service,ScrewStudy* output,std::string* error=nullptr){
    if(!output||!bounded(lead,.1,100)||!bounded(turns,-10000,10000)||!bounded(rpm,0,100000)||!bounded(force,0,1000000)||!bounded(efficiency,.05,1)||!bounded(service,1,5))return fail(error,"Invalid screw study inputs.");
    ScrewStudy r;r.travelMm=lead*turns;r.speedMmSec=rpm*lead/60;r.requiredNm=force*service*lead/(2000*std::numbers::pi*efficiency);r.inputW=r.requiredNm*rpm*2*std::numbers::pi/60;*output=r;if(error)error->clear();return true;
}
} // namespace cad::industrial41
