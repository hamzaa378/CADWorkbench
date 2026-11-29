#include "core/MechanicalGeometry63.h"
#include <iostream>
#include <random>
#include <stdexcept>
#include <limits>
using namespace cad;
namespace {int checks=0;void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}bool near(double a,double b){return std::abs(a-b)<1e-7*std::max(1.,std::abs(b));}}
int main(){try{
 using namespace mechanical63;const double pi=std::acos(-1.);Envelope e;std::string why;
 check(envelope({4,5,0,0,90,Fastener::Simple},&e,&why)&&near(e.removedVolume,20*pi),"simple volume");
 check(envelope({4,5,8,2,90,Fastener::Counterbore},&e,&why)&&near(e.removedVolume,44*pi),"counterbore volume");
 check(envelope({4,5,8,0,90,Fastener::Countersink},&e,&why)&&near(e.removedVolume,92*pi/3),"countersink volume");
 const auto old=e;check(!envelope({4,1,8,0,90,Fastener::Countersink},&e,&why)&&near(e.removedVolume,old.removedVolume),"deep sink atomic rejection");
 check(!envelope({4,5,3,2,90,Fastener::Counterbore},&e),"small head");check(!envelope({4,5,8,6,90,Fastener::Counterbore},&e),"deep head");check(!envelope({4,5,8,2,179,Fastener::Countersink},&e),"angle");check(!envelope({4,5,8,2,90,static_cast<Fastener>(42)},&e),"enum");
 check(spacing({{{0,0},4},{{10,0},4}},1),"separate heads");check(!spacing({{{0,0},4},{{9,0},4}},1),"tangent web");check(!spacing({{{0,0},4},{{5,0},2}},0),"overlap");
 std::vector<Point> rect={{10,10},{50,10},{50,40},{10,40}},p;check(inset(rect,3,&p)&&p.size()==4,"rectangle inset");for(auto q:p)check(near(planar60::clearance(rect,q),3),"inset clearance");auto keep=p;check(!inset(rect,16,&p)&&p.size()==keep.size(),"too large cutter atomic");
 check(!inset({{0,0},{5,0},{2,1},{5,5},{0,5}},1,&p),"concave rejection");check(!inset(rect,std::numeric_limits<double>::quiet_NaN(),&p),"nan");
 Pocket f;f.settings.profile=rect;f.settings.diameter=6;f.stepover=2;neutral49::Plan plan;check(pocket(f,&plan,&why),"pocket");check(plan.moves.back().kind=="RETRACT_Z","clearance finish");for(auto m:plan.moves)if(m.z<0)check(planar60::clearance(rect,{m.x,m.y})>=3-1e-7,"cutter inside");const auto count=plan.moves.size();f.stepover=4;check(!pocket(f,&plan)&&plan.moves.size()==count,"invalid stepover atomic");f.stepover=2;f.settings.stockWidth=20;check(!pocket(f,&plan),"stock envelope");
 FlangeSection section;check(flange({1.5,2,15,90,.33},&section),"flange");check(near(section.outerStart.y,0)&&near(section.innerStart.y,-1.5)&&near(section.outerEnd.x,3.5)&&near(section.innerEnd.x,2),"bend endpoints");check(near(section.area,22.5+pi/2*1.5*2.75),"section area");check(!flange({1,2,15,91,.33},&section),"angle rejection");
 std::mt19937 rng(6301);std::uniform_real_distribution<double> random(.1,1.);for(int i=0;i<1000;++i){
  const double r=1+random(rng)*4,R=r+random(rng)*3,depth=20,angle=45+random(rng)*90;Hole h{2*r,depth,2*R,0,angle,Fastener::Countersink};check(envelope(h,&e),"random sink");const double z=(R-r)/std::tan(angle*pi/360);check(near(e.removedVolume,pi*r*r*(depth-z)+pi*z*(R*R+R*r+r*r)/3),"random frustum");
  const double t=.2+random(rng)*3,rad=.2+random(rng)*4,len=2+random(rng)*30,deg=1+random(rng)*88;check(flange({t,rad,len,deg,.33},&section),"random flange");check(near(planar60::length(section.outerTip-section.innerTip),t)&&near(planar60::length(section.outerTip-section.outerEnd),len),"flange thickness length");check(near(section.area,t*len+deg*pi/180*t*(rad+t/2)),"flange analytical area");
  const int n=3+i%7;const double Rpoly=20+random(rng)*15;std::vector<Point> polygon;for(int j=0;j<n;++j){double a=2*pi*j/n;polygon.push_back({50+Rpoly*std::cos(a),50+Rpoly*std::sin(a)});}f.settings.profile=polygon;f.settings.stockWidth=100;f.settings.stockHeight=100;f.settings.diameter=4;f.settings.depth=2;f.settings.stepDown=1;f.stepover=2;check(pocket(f,&plan,&why),"random convex pocket");for(auto m:plan.moves)if(m.z<0)check(planar60::clearance(polygon,{m.x,m.y})>=2-1e-7,"random pocket clearance");
 }
 std::cout<<"PASS "<<checks<<" assertions\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<checks<<": "<<e.what()<<'\n';return 1;}}
