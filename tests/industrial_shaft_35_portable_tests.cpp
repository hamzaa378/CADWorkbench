#include "core/IndustrialShaftLayout35.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
using namespace cad::shaft35;
namespace {
int checks=0;
void ck(bool value,const char* text){++checks;if(!value)throw std::runtime_error(text);}
bool near(double a,double b){return std::abs(a-b)<1e-8*std::max(1.0,std::abs(b));}
void validate(const Dimensions& d){
    Layout p;ck(make(d,&p),"valid configuration refused");const double r=d.shaftDiameter/2,h=d.hubLength;
    ck(p.definitions.size()==9&&p.bodies.size()==static_cast<std::size_t>(7+4*d.bolts),"part count");
    ck(p.bodies[2].definition==p.bodies[3].definition&&p.bodies[3].roll==180,"shared inverted bushing");
    ck(near(p.bodies[2].at.z+20,h+24)&&p.bodies[3].at.z-20==12,"seating faces");
    ck(p.bodies[2].at.z>p.bodies[3].at.z,"sleeves separated");
    ck(p.bodies[4].rotating&&p.bodies[4].parent==1&&p.bodies[5].parent==4&&p.bodies[6].parent==4,"rotor hierarchy");
    ck(near(p.definitions[2].ops.back().a,r+d.radialClearance)&&near(p.definitions[1].ops[2].a,r+5+d.seatClearance),"radial fit recipe");
    ck(near(p.bodies[5].at.z+5.75+.25,p.bodies[3].at.z-23),"lower axial gap");
    ck(near(p.bodies[4].at.z+p.definitions[3].ops[1].at.z,p.bodies[2].at.z+23+.25),"upper axial gap");
    ck(near(p.bodies[6].at.z,p.bodies[4].at.z+p.definitions[3].ops[2].at.z)&&near(p.bodies[6].at.z,p.bodies[5].at.z+p.definitions[4].ops[2].at.z),"cross bore alignment");
    ck(p.definitions[3].ops.size()==7&&p.definitions[4].ops.size()==3,"shaft/collar machining recipe");
    ck(p.definitions[0].ops.size()==static_cast<std::size_t>(2+d.bolts)&&p.definitions[1].ops.size()==static_cast<std::size_t>(3+d.bolts),"mount drilling count");
    ck(p.holeEdge>4&&p.boltPitch>17&&p.bushWall>=4.7-1e-9,"nominal wall and edge checks");
    ck(p.definitions[0].ops[1].a>p.definitions[4].ops[0].a,"collar plate opening");
    ck(std::hypot(p.bodies[6].at.x,2)<r+8,"pin ends within collar envelope");
    ck(p.definitions[6].ops[0].b==36.2&&p.definitions[6].ops[1].at.z==36,"bolt head and shank overlap");
    ck(near(p.definitions[1].ops[1].at.z+p.definitions[1].ops[1].b,h+12),"hub total height");
    std::size_t rotary=0;std::vector<int> counts(9);
    for(std::size_t i=0;i<p.bodies.size();++i){const auto& b=p.bodies[i];ck(b.definition<9&&(i==0||b.parent<i),"acyclic parent order");++counts[b.definition];rotary+=b.rotating;}
    ck(rotary==1&&counts[2]==2&&counts[6]==d.bolts&&counts[7]==2*d.bolts&&counts[8]==d.bolts,"definition grouping");
    for(int i=0;i<d.bolts;++i){const auto j=static_cast<std::size_t>(7+4*i);const auto& b=p.bodies[j];const auto& hole=p.definitions[0].ops[2+i];const auto& hole2=p.definitions[1].ops[3+i];
        ck(near(std::hypot(b.at.x,b.at.y),p.boltCircleDiameter/2),"bolt circle");
        ck(near(b.at.x,hole.at.x)&&near(b.at.y,hole.at.y)&&near(b.at.x,hole2.at.x)&&near(b.at.y,hole2.at.y),"plate/housing coaxial drilled holes");
        for(std::size_t k=1;k<4;++k)ck(near(b.at.x,p.bodies[j+k].at.x)&&near(b.at.y,p.bodies[j+k].at.y),"washer/nut alignment");
        ck(b.at.z+36==p.bodies[j+1].at.z+2&&p.bodies[j+2].at.z==p.bodies[j+3].at.z+6,"fastener stack");
    }
    for(const auto& def:p.definitions){ck(!def.ops.empty()&&!def.ops.front().cut,"valid recipe root");for(const auto& o:def.ops){ck(std::isfinite(o.a)&&o.a>0&&std::isfinite(o.b)&&o.b>0,"finite tool sizes");if(o.kind==Kind::Box)ck(o.c>0,"positive box height");}if(def.number!="SHAFT"&&def.number!="COLLAR")ck(def.volume>0,"positive independent volume oracle");}
}
}
int main(){try{
    validate({});for(int n:{4,6,8})for(double d:{20.,50.})for(double h:{45.,100.})for(double c:{.05,.30})for(double s:{.02,.20})validate({d,h,c,s,n});
    std::mt19937 rng(35);std::uniform_real_distribution<double> u(0,1);
    for(int i=0;i<250;++i)validate({20+30*u(rng),45+55*u(rng),.05+.25*u(rng),.02+.18*u(rng),4+2*(i%3)});
    Layout p;ck(make({},&p),"baseline");const auto before=p.bodies.size();std::string why;
    for(auto d:{Dimensions{19,60,.1,.05,4},Dimensions{51,60,.1,.05,4},Dimensions{30,44,.1,.05,4},Dimensions{30,60,0,.05,4},Dimensions{30,60,.31,.05,4},Dimensions{30,60,.1,.01,4},Dimensions{30,60,.1,.21,4},Dimensions{30,60,.1,.05,5},Dimensions{std::numeric_limits<double>::quiet_NaN(),60,.1,.05,4},Dimensions{30,std::numeric_limits<double>::infinity(),.1,.05,4}}){ck(!make(d,&p,&why)&&!why.empty()&&p.bodies.size()==before,"invalid input mutated output");}
    ck(!make({},nullptr),"null output accepted");std::cout<<"Industrial shaft layout: "<<checks<<" assertions passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
