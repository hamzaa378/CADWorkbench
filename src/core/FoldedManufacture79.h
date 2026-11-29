#pragma once
#include "ManufacturingReview78.h"
#include <array>
#include <numbers>
namespace cad::sheet79 {
using V=std::array<double,2>;
inline V add(V a,V b){return {a[0]+b[0],a[1]+b[1]};}
inline V scale(V a,double s){return {a[0]*s,a[1]*s};}
inline V dir(double h){return {std::cos(h),std::sin(h)};}
inline V normal(double h){return {-std::sin(h),std::cos(h)};}
struct Segment{V a,mid,b;bool arc=false;};
struct Cutter{review78::Vec center,normal;double radius;review78::Vec direction{1,0,0};double span=0;};
struct Plan{review78::Layout flat;std::vector<Segment> outline;std::vector<Cutter> folded,developed;double foldedVolume=0,flatVolume=0,removedVolume=0;};
// Independent manufacturing geometry, not a persistent associative feature. The
// geometric mid-surface uses R+t/2; shop flat length uses each authored K-factor.
inline bool plan(const std::vector<double>& lengths,const std::vector<review78::Bend>& bends,double width,double t,const std::vector<review78::Hole>& holes,double edge,double bend,double web,Plan* out,std::string* error=nullptr){
 auto fail=[&](const char* m){return review78::fail(error,m);};
 if(!out||holes.empty()||holes.size()>32||edge<1e-4||bend<1e-4||web<1e-4||t<1e-4||width<1e-4)return fail("Provide 1–32 holes and positive physical edge, bend and web clearances.");
 Plan p;std::vector<review78::FlatHole> mapped;
 if(!review78::develop(lengths,bends,width,t,&p.flat,error)||!review78::holes(p.flat,holes,edge,bend,web,&mapped,error))return false;
 std::vector<Segment> sides[2];std::vector<V> starts;std::vector<double> headings;V point{0,0};double heading=0,midLength=0;
 for(size_t i=0;i<lengths.size();++i){
  starts.push_back(point);headings.push_back(heading);const V next=add(point,scale(dir(heading),lengths[i]));midLength+=lengths[i];
  for(int j=0;j<2;++j){const double offset=(j==0?1:-1)*t/2;const V n=scale(normal(heading),offset);sides[j].push_back({add(point,n),{},add(next,n),false});}
  point=next;if(i==bends.size())break;
  const auto& b=bends[i];const double a=b.angle*std::numbers::pi/180,sign=std::copysign(1.,a),r=b.radius+t/2;const V center=add(point,scale(normal(heading),sign*r));
  auto station=[&](double f,double offset){return add(center,scale(normal(heading+a*f),offset-sign*r));};
  for(int j=0;j<2;++j){const double offset=(j==0?1:-1)*t/2;sides[j].push_back({station(0,offset),station(.5,offset),station(1,offset),true});}
  point=station(1,0);heading+=a;midLength+=r*std::abs(a);
 }
 p.outline=sides[0];p.outline.push_back({sides[0].back().b,{},sides[1].back().b,false});for(auto i=sides[1].rbegin();i!=sides[1].rend();++i)p.outline.push_back({i->b,i->mid,i->a,i->arc});p.outline.push_back({sides[1].front().a,{},sides[0].front().a,false});
 for(const auto& s:p.outline)for(V v:{s.a,s.mid,s.b})for(double x:v)if(!std::isfinite(x)||std::abs(x)>1e6)return fail("Exact fold exceeds coordinate bounds.");
 for(size_t i=0;i<holes.size();++i){const auto& h=holes[i];if(h.diameter<1e-4)return fail("Hole diameter below modeling tolerance.");const V xy=add(starts[h.flange],scale(dir(headings[h.flange]),h.along)),n=normal(headings[h.flange]);const double a=review78::slotRadians(h.angle),u=std::cos(a),v=std::sin(a);const V tangent=dir(headings[h.flange]);p.folded.push_back({{xy[0],xy[1],h.across},{n[0],n[1],0},h.diameter/2,{tangent[0]*u,tangent[1]*u,v},h.span});p.developed.push_back({{mapped[i].x,mapped[i].y,t/2},{0,0,1},h.diameter/2,{u,v,0},h.span});p.removedVolume+=review78::cutArea(h.diameter,h.span)*t;}
 p.foldedVolume=midLength*width*t;p.flatVolume=p.flat.length*width*t;
 if(!std::isfinite(p.foldedVolume)||!std::isfinite(p.flatVolume)||p.removedVolume>=std::min(p.foldedVolume,p.flatVolume))return fail("Invalid sheet volume.");
 *out=std::move(p);if(error)error->clear();return true;
}
}
