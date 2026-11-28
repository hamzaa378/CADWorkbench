#pragma once
#include "NeutralMachining49.h"
#include <algorithm>
namespace cad::machining52 {
using neutral49::Plan;using neutral49::Move;
// External rectangular profile in oversize stock. Square tool-centre turns;
// no tabs, lead-in arc, compensation, fixtures or engagement simulation.
struct Contour {double width=100,height=80,thickness=10,x=20,y=20,partWidth=60,partHeight=40,diameter=10,safeZ=10,depth=3,stepDown=1,feed=200,plunge=100,rapid=1000;bool clockwise=true;};
inline bool contour(const Contour& f,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
 if(!output||!in(f.width,1,100000)||!in(f.height,1,100000)||!in(f.thickness,.1,1000)||!in(f.diameter,.1,100)||!in(f.x,f.diameter,f.width)||!in(f.y,f.diameter,f.height)||!in(f.partWidth,.01,f.width-f.x-f.diameter)||!in(f.partHeight,.01,f.height-f.y-f.diameter)||!in(f.safeZ,1,1000)||!in(f.depth,.01,f.thickness)||f.depth>=f.thickness||!in(f.stepDown,.01,f.depth)||!in(f.feed,1,100000)||!in(f.plunge,1,f.feed)||!in(f.rapid,f.feed,100000))return fail("Invalid blind profile, stock allowance (one tool diameter on each side), depth or feed.");
 const double layers=std::ceil(f.depth/f.stepDown);if(layers*7>20000)return fail("Contour exceeds move budget.");
 const double r=f.diameter/2,left=f.x-r,right=f.x+f.partWidth+r,bottom=f.y-r,top=f.y+f.partHeight+r;std::vector<Move> moves;
 for(int i=1;i<=static_cast<int>(layers);++i){const double z=-std::min(f.depth,i*f.stepDown);moves.push_back({"RAPID_XY",left,bottom,f.safeZ,f.rapid});moves.push_back({"FEED_Z",left,bottom,z,f.plunge});
  if(f.clockwise){moves.push_back({"FEED_XY",left,top,z,f.feed});moves.push_back({"FEED_XY",right,top,z,f.feed});moves.push_back({"FEED_XY",right,bottom,z,f.feed});}else{moves.push_back({"FEED_XY",right,bottom,z,f.feed});moves.push_back({"FEED_XY",right,top,z,f.feed});moves.push_back({"FEED_XY",left,top,z,f.feed});}moves.push_back({"FEED_XY",left,bottom,z,f.feed});moves.push_back({"RETRACT_Z",left,bottom,f.safeZ,f.rapid});}
 return neutral49::audit(moves,f.safeZ,f.depth,output,error);
}
}
