#include "core/ConveyorMachine46.h"
#include <cassert>
#include <random>
#include <iostream>
using namespace cad::conveyor46;
bool close(double a,double b){return std::abs(a-b)<1e-7*std::max(1.,std::abs(b));}
void check(const Input& d,const Plan& p){
    assert(p.bodies.size()==8&&p.frame.members.size()==size_t(2+3*d.frame.stations));
    assert(p.keys.size()>=21&&p.keys.size()<=23&&p.keys.front().time==0&&p.keys.front().travel==0&&p.keys.back().time==p.seconds&&p.keys.back().travel==d.index);
    assert(close(p.keys.back().angle,d.index*360/(std::numbers::pi*d.rollerDiameter)));
    assert(close(p.beltLength,2*(p.x1-p.x0)+std::numbers::pi*(d.rollerDiameter+d.beltThickness)));
    assert(close(p.beltTop,p.z+d.rollerDiameter/2+d.beltThickness));assert(p.travelMax>=d.index);
    double mass=0;for(auto& b:p.bodies){assert(b.volume>0&&b.ops.size()>=1);mass+=b.volume*b.density*1e-9;}assert(close(mass,p.addedMassKg));
    for(size_t i=0;i<p.keys.size();++i){auto k=p.keys[i];assert(close(k.angle,k.travel*360/(std::numbers::pi*d.rollerDiameter)));assert(k.travel>=0&&k.travel<=d.index);if(i){auto prev=p.keys[i-1];assert(k.time>prev.time&&k.travel>=prev.travel);assert((k.travel-prev.travel)/(k.time-prev.time)<=d.speed+1e-6);}}
}
int main(){Input d;Plan p;std::string why;assert(make(d,&p,&why));check(d,p);assert(p.x0==60&&p.x1==2340&&p.z==965&&p.beltTop==1020&&p.travelMax==2140);assert(close(p.seconds,2*std::sqrt(600./400)));assert(p.rollerFace==660&&p.shaftLength==810);const auto old=p.beltLength;
    for(int i=0;i<8;++i){Input invalid;switch(i){case 0:invalid.beltWidth=700;break;case 1:invalid.shaftDiameter=80;break;case 2:invalid.index=3000;break;case 3:invalid.frame.length=300;break;case 4:invalid.workWidth=600;break;case 5:invalid.speed=0;break;case 6:invalid.beltThickness=std::numeric_limits<double>::quiet_NaN();break;case 7:invalid.frame.length=20000;invalid.index=10000;break;}assert(!make(invalid,&p,&why)&&!why.empty()&&p.beltLength==old);}
    std::mt19937 rng(4601);for(int i=0;i<1200;++i){d=Input{};d.frame.length=1500+rng()%6000;d.frame.width=700+rng()%1000;d.frame.height=600+rng()%1200;d.frame.section=60+rng()%41;d.frame.stations=2+rng()%5;d.rollerDiameter=90+rng()%151;d.shaftDiameter=20+rng()%16;d.beltWidth=d.frame.width-2*d.frame.section-50;d.workWidth=d.beltWidth-40;d.beltThickness=2+rng()%10;d.index=100+rng()%600;d.speed=100+rng()%1000;d.accel=100+rng()%1500;assert(make(d,&p,&why));check(d,p);}
    std::cout<<"PASS: 1200 randomized valid layouts, belt/shaft geometry oracles, synchronized track ratios, 8 rollback/invalid cases\n";
}
