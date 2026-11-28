#pragma once
// Nominal tool-centre paths. Shared modal move/clearance rules for future
// machining operations. No fixture/holder, engagement or machine certification.
#include "DrillPath48.h"
namespace cad::machining49 {
using Move=drill48::Move;using Plan=drill48::Plan;
using neutral49::audit;
struct Facing {double width=100,height=80,thickness=10,diameter=20,safeZ=10,depth=1,stepDown=.5,stepOver=10,feed=200,plunge=100,rapid=1000;};
inline bool face(const Facing& f,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};auto in=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
 if(!output||!in(f.width,1,100000)||!in(f.height,1,100000)||!in(f.thickness,.1,1000)||!in(f.diameter,.1,100)||!in(f.safeZ,1,1000)||!in(f.depth,.01,f.thickness)||!in(f.stepDown,.01,f.depth)||!in(f.stepOver,.01,.8*f.diameter)||!in(f.feed,1,100000)||!in(f.plunge,1,f.feed)||!in(f.rapid,f.feed,100000))return fail("Invalid stock, depth, feeds or stepover (max 80% tool diameter).");
 const double passes=std::ceil(f.depth/f.stepDown),intervals=std::ceil(f.height/f.stepOver);if(passes*(2*intervals+4)>20000)return fail("Facing path exceeds move budget.");
 const int n=static_cast<int>(intervals),layers=static_cast<int>(passes);std::vector<Move> moves;const double left=-f.diameter/2,right=f.width+f.diameter/2;
 for(int i=1;i<=layers;++i){const double z=-std::min(f.depth,i*f.stepDown);double x=left,y=0;moves.push_back({"RAPID_XY",x,y,f.safeZ,f.rapid});moves.push_back({"FEED_Z",x,y,z,f.plunge});for(int j=0;j<=n;++j){if(j){y=f.height*double(j)/n;moves.push_back({"FEED_XY",x,y,z,f.feed});}x=x==left?right:left;moves.push_back({"FEED_XY",x,y,z,f.feed});}moves.push_back({"RETRACT_Z",x,y,f.safeZ,f.rapid});}
 return audit(moves,f.safeZ,f.depth,output,error);
}
}
