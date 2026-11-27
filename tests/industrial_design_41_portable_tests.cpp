#include "core/IndustrialDesign41.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace cad::industrial41;
int checks=0;
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
bool near(double a,double b,double tol=1e-8){return std::abs(a-b)<=tol*std::max({1.,std::abs(a),std::abs(b)});}
int main(){try{
 std::vector<Member> members;std::string error;check(parse(example(),&members,&error)&&members.size()==6,"default paths");double length=0;std::vector<cad::cut39::Demand> demand;
 for(const auto& m:members){Section s;check(section(m,&s,&error),"default section");length+=s.length;demand.push_back({s.group,m.id,std::llround(s.length*1000),1});}
 check(near(length,3900),"default length");cad::cut39::Plan p;check(cad::cut39::plan(6000000,3000,10000,demand,&p,&error)&&p.pieces==6&&p.bars.size()==1&&p.net==3900000,"cut planning integration");
 const auto old=members;check(!parse(example()+"\n"+encode(old.front()),&members,&error)&&members.size()==6,"duplicate atomicity");check(!parse("X RHS 0 0 0 0 0 0 50 50 3 0 S235 7850",&members,&error),"zero path");check(!parse("X RHS 0 0 0 20 0 0 50 50 25 0 S235 7850",&members,&error),"bad wall");check(!parse("X RHS 0 0 0 20 0 0 50 50 3 0 S235 7850 junk",&members,&error),"extra field");check(!parse("X RHS 0 0 0 nan 0 0 50 50 3 0 S235 7850",&members,&error),"nonfinite path");
 for(const auto& kind:{"RHS","CHS","RECT","L","I"})for(double w:{20.,50.,120.})for(double h:{20.,50.,120.})for(double t:{1.,3.,5.})for(auto endpoint:{Vec{100,0,0},Vec{0,100,0},Vec{0,0,100},Vec{100,200,300},Vec{-100,-200,-300},Vec{100,1,1}})for(double roll:{-180.,-90.,0.,15.,90.,180.}){
  Member m{"X",kind,"S235",{0,0,0},endpoint,w,std::string(kind)=="CHS"?w:h,std::string(kind)=="RECT"?0:t,roll,7850};Section s;check(section(m,&s,&error),"valid member");check(near(s.length,norm(endpoint)),"length");check(near(norm(s.x),1)&&near(norm(s.y),1)&&near(norm(s.z),1),"normalized frame");check(near(dot(s.x,s.y),0)&&near(dot(s.x,s.z),0)&&near(dot(s.y,s.z),0),"orthogonal frame");check(near(dot(cross(s.x,s.y),s.z),1),"right handed");check(near(s.volume,s.length*s.area)&&near(s.massKg,s.volume*7850e-9),"volume and mass");check(s.group.size()<=80,"stock key length");std::vector<Member> parsed;check(parse(encode(m),&parsed,&error)&&encode(parsed.front())==encode(m),"canonical roundtrip");
  double expected=w*m.height;if(m.kind=="RHS")expected-= (w-2*t)*(m.height-2*t);else if(m.kind=="CHS")expected=std::numbers::pi*(w*w-(w-2*t)*(w-2*t))/4;else if(m.kind=="L")expected=w*t+(m.height-t)*t;else if(m.kind=="I")expected=2*w*t+(m.height-2*t)*t;check(near(expected,s.area),"section area");
 }
 GearStudy g;check(gear({},1500,10,1.5,&g,&error),"default gear");check(near(g.ratio,3)&&near(g.outputRpm,-500)&&near(g.outputNm,28.5)&&near(g.centre,80)&&near(g.tangentialN,750),"default gear values");check(g.contactRatio>1&&!g.undercutRisk,"contact ratio warning");
 for(int n1:{12,17,20,40,120})for(int n2:{12,20,60,120})for(double mod:{.5,2.,5.,20.})for(double a:{14.5,20.,25.})for(double e:{.1,.5,.95,1.})for(double rpm:{0.,1500.,10000.}){GearStage stage{n1,n2,mod,a,20,.1,.1,e};GearStudy r;check(gear(stage,rpm,20,2,&r,&error),"gear sweep");check(near(r.centre,mod*(n1+n2)/2)&&near(r.outputRpm,-rpm*n1/n2),"gear geometry and speed");check(near(r.outputNm,20.*n2/n1*e),"torque ratio");check(near(r.outputW+r.lossW,rpm*2*std::numbers::pi/60*20),"power conservation");check(near(r.outputW,rpm*2*std::numbers::pi/60*20*e),"efficiency");check(r.contactRatio>0&&std::isfinite(r.radialN)&&r.radialN>=0,"mesh metrics");}
 GearStage bad;bad.driverBore=100;double preserve=g.centre;check(!gear(bad,1500,10,1,&g,&error)&&g.centre==preserve,"bore rejection atomic");bad={};bad.efficiency=std::numeric_limits<double>::quiet_NaN();check(!gear(bad,1500,10,1,&g,&error),"nan gear");
 for(double l:{.1,2.,5.,100.})for(double turns:{-10.,0.,10.})for(double rpm:{0.,100.,300.})for(double force:{0.,100.,1000.})for(double e:{.05,.35,1.}){ScrewStudy r;check(screw(l,turns,rpm,force,e,1.5,&r,&error),"screw");check(near(r.travelMm,l*turns)&&near(r.speedMmSec,rpm*l/60),"screw travel");check(near(r.inputW,force*1.5*r.speedMmSec/(1000*e)),"screw power");}
 ScrewStudy r;check(!screw(0,1,100,20,.5,1,&r,&error),"bad lead");std::cout<<checks<<" industrial design checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
