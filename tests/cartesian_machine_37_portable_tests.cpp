#include "core/CartesianMachine37.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace cad::cartesian37;
int main(){int count=0;auto check=[&](bool ok){++count;if(!ok){std::cerr<<"failure "<<count<<'\n';std::exit(1);}};auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
 for(double x:{200.,360.,650.})for(double y:{180.,300.,600.})for(double z:{160.,240.,500.})for(double c:{50.,64.,100.})for(double cl:{.05,.10,.25}){
  Layout p;bool expected=(z-c)/2-23>=8;check(make({x,y,z,c,cl},&p)==expected);if(!expected)continue;
  check(p.bodies.size()==33&&p.definitions.size()==24);for(size_t i=0;i<p.bodies.size();++i){auto& b=p.bodies[i];check(b.definition<p.definitions.size()&&(!i||b.parent<i));}
  for(auto& d:p.definitions)check(d.volume>0&&!d.ops.empty()&&!d.ops.front().cut);
  for(int mask=0;mask<8;++mask){std::array<double,3> q;for(int a=0;a<3;++a)q[a]=(mask&(1<<a)?1:-1)*p.travel[a];Point target;check(toolPosition(p,q,&target));std::array<double,3> back;check(coordinatesForTool(p,target,&back));for(int a=0;a<3;++a)check(near(q[a],back[a]));cad::pose29::Replay r;check(replay(p,q,&r));auto home=r.samples.front().world.at("32").t, moved=r.samples.back().world.at("32").t;check(near(moved.x-home.x,q[0])&&near(moved.y-home.y,q[1])&&near(moved.z-home.z,q[2]));}
  MassBudget budget,scaled;check(massBudget(p,2700,7850,&budget));check(massBudget(p,5400,15700,&scaled));check(near(scaled.totalKg,2*budget.totalKg));for(int a=0;a<3;++a)check(near(scaled.movingKg[a],2*budget.movingKg[a]));check(budget.totalKg>budget.movingKg[0]&&budget.movingKg[0]>budget.movingKg[1]&&budget.movingKg[1]>budget.movingKg[2]);check(!massBudget(p,0,7850,&scaled)&&near(scaled.totalKg,2*budget.totalKg));
  Point unchanged{1,2,3};check(!toolPosition(p,{p.travel[0]+1,0,0},&unchanged)&&unchanged.x==1&&unchanged.y==2&&unchanged.z==3);
 }
 Layout bad;check(!make({200,180,160,100,.1},&bad));check(!make({std::numeric_limits<double>::quiet_NaN(),300,240,64,.1},&bad));DriveResult r{};check(sizeDrives({},&r));check(near(r.horizontalForceN,51)&&near(r.verticalUpForceN,(14*10.80665+20)*1.5)&&near(r.rpm,360));check(r.verticalTorqueNm>r.horizontalTorqueNm&&r.verticalPowerW>0);auto old=r;DriveInputs d;d.efficiency=0;check(!sizeDrives(d,&r)&&r.rpm==old.rpm);std::cout<<count<<" Cartesian layout, FK, inverse-coordinate and drive sizing checks PASS\n";
}
