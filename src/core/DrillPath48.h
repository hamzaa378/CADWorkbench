#pragma once
// Neutral, nominal 3-axis drilling planner. No controller code, fixture model,
// cutter engagement simulation or stock-removal certification.
#include "NeutralPath49.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <string>
#include <vector>
namespace cad::drill48 {
struct Hole {double x=0,y=0,depth=0;};
struct Input {double width=100,height=80,thickness=10,diameter=5,safeZ=10,feed=100,rapid=1000,peck=3;std::vector<Hole> holes;};
using neutral49::Move;using neutral49::Plan;
inline bool plan(const Input& a,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 auto within=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
 if(!output||!within(a.width,1,100000)||!within(a.height,1,100000)||!within(a.thickness,.1,1000)||!within(a.diameter,.1,100)||!within(a.safeZ,1,1000)||!within(a.feed,1,100000)||!within(a.rapid,a.feed,100000)||!within(a.peck,.1,1000)||a.holes.empty()||a.holes.size()>200)return fail("Invalid stock, tool, feed, clearance or hole count.");
 const double radius=a.diameter/2;
 for(size_t i=0;i<a.holes.size();++i){const auto& h=a.holes[i];if(!within(h.x,radius,a.width-radius)||!within(h.y,radius,a.height-radius)||!within(h.depth,.1,a.thickness))return fail("Hole tool envelope exceeds stock or blind depth limit.");for(size_t j=0;j<i;++j)if(std::hypot(h.x-a.holes[j].x,h.y-a.holes[j].y)<a.diameter-1e-9)return fail("Hole tool envelopes overlap.");}
 Plan p;
 auto appendMove=[&](const char* kind,double nx,double ny,double nz,double rate){p.moves.push_back({kind,nx,ny,nz,rate});};
 // Preserve explicitly authored order. XY rapids only at safe Z; all descents
 // use cutting feed, including re-entry, to avoid plunging into unknown chips.
 for(const auto& h:a.holes){if(std::ceil(h.depth/a.peck)>2000||p.moves.size()+2*std::ceil(h.depth/a.peck)+1>20000)return fail("Peck path exceeds the bounded move budget.");appendMove("RAPID_XY",h.x,h.y,a.safeZ,a.rapid);int n=static_cast<int>(std::ceil(h.depth/a.peck));for(int i=1;i<=n;++i){appendMove("FEED_Z",h.x,h.y,-std::min(h.depth,i*a.peck),a.feed);appendMove("RETRACT_Z",h.x,h.y,a.safeZ,a.rapid);}}
 return neutral49::audit(p.moves,a.safeZ,a.thickness,output,error);
}
}
