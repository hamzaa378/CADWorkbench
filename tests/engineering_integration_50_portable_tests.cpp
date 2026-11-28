#include "core/NeutralPocket50.h"
#include "core/MotionRelations49.h"
#include <random>
#include <iostream>
#include <stdexcept>
#include <limits>
static int checks=0;
static void req(bool b){++checks;if(!b)throw std::runtime_error("S50 assertion "+std::to_string(checks));}
static bool near(double a,double b){return std::abs(a-b)<=1e-8*std::max({1.,std::abs(a),std::abs(b)});}
using namespace cad::machining50;
static void inspect(const Pocket& f,const Plan& p){
 double x=0,y=0,z=f.safeZ,low=0,dist=0,sec=0;int plunges=0,retracts=0;
 const double r=f.diameter/2;
 for(const auto& m:p.moves){const auto d=std::hypot(std::hypot(m.x-x,m.y-y),m.z-z);dist+=d;sec+=60*d/m.rate;
  req(m.x>=f.x+r-1e-8&&m.x<=f.x+f.pocketWidth-r+1e-8&&m.y>=f.y+r-1e-8&&m.y<=f.y+f.pocketHeight-r+1e-8);
  if(m.kind=="RAPID_XY")req(z==f.safeZ&&m.z==f.safeZ);
  if(m.kind=="FEED_Z"){++plunges;req(near(m.z,-std::min(f.depth,plunges*f.stepDown))&&near(x,m.x)&&near(y,m.y));}
  if(m.kind=="RETRACT_Z"){++retracts;req(m.z==f.safeZ&&near(x,m.x)&&near(y,m.y));}
  if(m.kind=="FEED_XY")req(m.z==z&&z<0&&(near(x,m.x)||near(y,m.y)));
  x=m.x;y=m.y;z=m.z;low=std::min(low,z);
 }
 req(near(low,-f.depth)&&z==f.safeZ);req(plunges==retracts&&plunges==int(std::ceil(f.depth/f.stepDown)));req(near(dist,p.distance)&&near(sec,p.seconds));
}
int main(){Pocket f;Plan p;std::string error;req(pocket(f,&p,&error));inspect(f,p);std::cout<<"Default pocket: "<<p.moves.size()<<" moves; "<<p.distance<<" mm; "<<p.seconds<<" s\n";
 const auto original=p;auto reject=[&](Pocket bad){req(!pocket(bad,&p,&error)&&!error.empty());req(p.distance==original.distance&&p.moves.size()==original.moves.size());};auto b=f;b.depth=b.thickness;reject(b);b=f;b.diameter=40;reject(b);b=f;b.x=0;reject(b);b=f;b.x=40;reject(b);b=f;b.stepOver=8.1;reject(b);b=f;b.width=std::numeric_limits<double>::infinity();reject(b);b=f;b.stepDown=.01;b.depth=9;b.stepOver=.01;reject(b);b=f;b.rapid=99;reject(b);
 cad::machining49::Facing facing;Plan face,merged;req(cad::machining49::face(facing,&face));req(combine({face,p},10,3,&merged));req(merged.moves.size()==face.moves.size()+p.moves.size());const auto& end=face.moves.back();const auto& start=p.moves.front();req(near(merged.distance,face.distance+p.distance-std::hypot(start.x,start.y)+std::hypot(start.x-end.x,start.y-end.y)));auto saved=merged;req(!combine({face,p},9,3,&merged)&&near(merged.distance,saved.distance));req(!combine({face,p},10,2,&merged)&&near(merged.distance,saved.distance));auto broken=p;broken.moves.pop_back();req(!combine({face,broken},10,3,&merged)&&near(merged.distance,saved.distance));
 std::mt19937 rng(50);std::uniform_real_distribution<double> u(0.,1.);
 for(int i=0;i<1000;++i){f.diameter=2+18*u(rng);f.pocketWidth=f.diameter+5+70*u(rng);f.pocketHeight=f.diameter+5+50*u(rng);f.x=1+20*u(rng);f.y=1+20*u(rng);f.width=f.x+f.pocketWidth+10;f.height=f.y+f.pocketHeight+10;f.stepOver=.5*f.diameter;f.depth=.5+4*u(rng);f.stepDown=.5;req(pocket(f,&p));inspect(f,p);req(combine({p,p},10,f.depth,&merged));req(merged.moves.size()==2*p.moves.size());}
 using namespace cad::relations49;std::vector<Joint> joints{{"a",0,-180,180},{"b",0,-50,50},{"c",0,-100,100}};std::vector<Link> links{{"a","b",{0,0,.2}},{"b","c",{0,0,-2}}};std::map<std::string,double> out;
 for(int i=0;i<1000;++i){double a=-180+360*u(rng);req(resolve(joints,links,{{"a",a}},&out));req(near(out.at("b"),.2*a)&&near(out.at("c"),-.4*a));auto before=out;req(!resolve(joints,links,{{"b",0}},&out)&&out==before);}
 std::cout<<checks<<" S50 assertions passed (1000 pocket layouts and 1000 linked poses)\n";
}
