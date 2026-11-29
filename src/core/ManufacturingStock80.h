#pragma once
#include "ManufacturingReview78.h"
namespace cad::stock80 {
using review78::Vec;
inline double dot(Vec a,Vec b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline Vec cross(Vec a,Vec b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
struct Frame{Vec origin,x,y,z;};
// Explicit right-handed orthogonal setup. Reject collinear/nonorthogonal input
// instead of silently choosing a different machining datum.
inline bool frame(Vec origin,Vec x,Vec z,Frame* out,std::string* error=nullptr){
 auto reject=[&](){return review78::fail(error,"Stock X and Z must be finite, nonzero and perpendicular.");};
 if(!out||!review78::finite(origin)||!review78::finite(x)||!review78::finite(z))return reject();
 const double nx=review78::norm(x),nz=review78::norm(z);if(nx<1e-9||nz<1e-9)return reject();
 for(auto& a:x)a/=nx;for(auto& a:z)a/=nz;if(std::abs(dot(x,z))>1e-8)return reject();
 auto y=cross(z,x);const double ny=review78::norm(y);if(ny<1e-9)return reject();for(auto& a:y)a/=ny;x=cross(y,z);*out={origin,x,y,z};if(error)error->clear();return true;
}
inline Vec local(const Frame& f,Vec p){for(size_t i=0;i<3;++i)p[i]-=f.origin[i];return {dot(p,f.x),dot(p,f.y),dot(p,f.z)};}
struct Sweep{Vec a,b;double radius;bool plunge;};
struct Plan{std::vector<Sweep> cuts;double width=0,length=0,thickness=0;};
// Actual cutter sweep geometry only, with a flat end and vertical axis. Every
// downward feed uses the bottom endpoint cylinder through the stock top. A
// constant-depth horizontal feed sweeps a disk along its entire XY segment.
inline bool plan(const std::vector<neutral49::Move>& moves,double safe,double depth,double width,double length,double thickness,double radius,double flute,Plan* out,std::string* error=nullptr){
 auto reject=[&](const char* s){return review78::fail(error,s);};
 if(!out||moves.size()>512)return reject("Stock preview is limited to 512 nominal moves.");
 for(double v:{width,length,thickness,radius,flute})if(!std::isfinite(v)||v<1e-4||v>1000)return reject("Invalid rectangular stock or cutter dimensions.");
 if(!std::isfinite(depth)||depth>=thickness-1e-4||flute<depth||radius>std::min(width,length)/2)return reject("Require a retained stock base, adequate flute length and a bounded cutter radius.");
 neutral49::Plan audited;if(!neutral49::audit(moves,safe,depth,&audited,error))return false;
 Plan p;p.width=width;p.length=length;p.thickness=thickness;Vec prior{0,0,safe};
 for(const auto& m:moves){Vec next{m.x,m.y,m.z};if(std::abs(m.x)>10000||std::abs(m.y)>10000)return reject("Stock preview move exceeds geometric extent.");
  if(m.kind=="FEED_Z")p.cuts.push_back({next,next,radius,true});
  else if(m.kind=="FEED_XY"&&std::hypot(next[0]-prior[0],next[1]-prior[1])>1e-7)p.cuts.push_back({prior,next,radius,false});
  else if(m.kind=="FEED_XY"&&next!=prior)return reject("Nonzero traverse below kernel modeling tolerance.");
  if(p.cuts.size()>256)return reject("Stock preview is limited to 256 cutting sweeps.");prior=next;
 }
 *out=std::move(p);if(error)error->clear();return true;
}
}
