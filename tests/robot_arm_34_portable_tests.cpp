#include "core/RobotArmLayout34.h"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <random>
using namespace cad::robot34;
namespace {int count=0;void check(bool good,const char* why){++count;if(!good)throw std::runtime_error(why);}
bool near(double a,double b){return std::abs(a-b)<1e-7;}
void audit(const Dimensions& d){Layout p;check(make(d,&p),"valid design rejected");
check(p.bodies.size()==8&&p.links.size()==7,"wrong inventory");check(p.replay.samples.size()==5&&!p.replay.collisionCertified,"wrong replay certification");
for(const auto& b:p.bodies){const auto& start=p.replay.samples.front().world.at(b.id);const auto& end=p.replay.samples.back().world.at(b.id);
check(near(start.t.x,b.origin.x)&&near(start.t.y,b.origin.y)&&near(start.t.z,b.origin.z),"home frame mismatch");
check(near(end.t.x,start.t.x)&&near(end.t.y,start.t.y)&&near(end.t.z,start.t.z),"return home failed");
for(const auto& s:p.replay.samples)check(cad::pose29::rigid(s.world.at(b.id)),"invalid rigid transform");}
const auto& work=p.replay.samples[2].world;const auto left=work.at("jaw_left").t,right=work.at("jaw_right").t;
check(near(std::hypot(right.x-left.x,right.y-left.y,right.z-left.z),d.jawGap+12-2*d.jawTravel),"jaw gap motion mismatch");
check(p.bodies[6].size==p.bodies[7].size&&p.bodies[6].number==p.bodies[7].number,"jaw definition inconsistent");
check(near(work.at("base").t.x,-80)&&near(work.at("base").t.z,0),"base moved");
check(!near(work.at("wrist").t.y, p.bodies[5].origin.y),"arm pose unchanged");
}}
int main(){try{audit({});audit({80,600,24,12,1});audit({600,80,60,60,25});
std::mt19937 rng(34);std::uniform_real_distribution<double> len(80,600),width(24,60),gap(12,60);
for(int i=0;i<100;++i){double g=gap(rng);audit({len(rng),len(rng),width(rng),g,std::min(25.0,g/3)});}
Layout previous;check(make({},&previous),"default failed");
for(auto bad:{Dimensions{79,150,36,24,8},Dimensions{180,601,36,24,8},Dimensions{180,150,61,24,8},Dimensions{180,150,36,24,12},Dimensions{180,150,36,24,0},Dimensions{std::numeric_limits<double>::quiet_NaN(),150,36,24,8}}){check(!make(bad,&previous),"invalid accepted");check(previous.bodies.size()==8,"failed plan changed output");}
check(!make({},nullptr),"null output accepted");std::cout<<"PASS Sprint34 robot layout: "<<count<<" assertions\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
