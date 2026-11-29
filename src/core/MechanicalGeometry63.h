#pragma once
// Kernel-independent machining envelopes, convex pocket and edge flange datum.
#include "PlanarEngineering60.h"
#include <array>
namespace cad::mechanical63 {
using planar60::Point;
inline bool fail(std::string* error,const char* why){if(error)*error=why;return false;}
inline bool in(double n,double lo,double hi){return std::isfinite(n)&&n>=lo&&n<=hi;}
enum class Fastener { Simple, Counterbore, Countersink };
struct Hole {double diameter=4,depth=5,headDiameter=0,headDepth=0,angle=90;Fastener style=Fastener::Simple;};
struct Envelope {double radius=0,removedVolume=0,recessDepth=0;};
inline bool envelope(const Hole& h,Envelope* out,std::string* error=nullptr){
 if(!out||!in(h.diameter,.01,10000)||!in(h.depth,.01,100000))return fail(error,"Invalid blind hole dimensions.");
 const double pi=std::acos(-1.),r=h.diameter/2;Envelope e{r,pi*r*r*h.depth,0};
 if(h.style!=Fastener::Simple){
  if(!in(h.headDiameter,.01,10000)||h.headDiameter<=h.diameter)return fail(error,"Head diameter must exceed drill diameter.");
  const double R=h.headDiameter/2; e.radius=R;
  if(h.style==Fastener::Counterbore){e.recessDepth=h.headDepth;if(!in(e.recessDepth,.01,h.depth))return fail(error,"Counterbore recess must fit within blind depth.");e.removedVolume+=pi*(R*R-r*r)*e.recessDepth;}
  else if(h.style==Fastener::Countersink){if(!in(h.angle,1.01,178.99))return fail(error,"Invalid included angle.");e.recessDepth=(R-r)/std::tan(h.angle*pi/360);if(!in(e.recessDepth,.01,h.depth))return fail(error,"Countersink recess must fit within blind depth.");e.removedVolume+=pi*e.recessDepth*(R*R+R*r-2*r*r)/3;}
  else return fail(error,"Unknown hole style.");
 }
 if(!std::isfinite(e.removedVolume)||e.removedVolume<=0)return fail(error,"Invalid removed volume.");*out=e;if(error)error->clear();return true;
}
inline bool spacing(const std::vector<planar60::Hole>& holes,double ligament,std::string* error=nullptr){
 if(holes.empty()||holes.size()>200||!in(ligament,0,10000))return fail(error,"Invalid hole count or web.");
 for(size_t i=0;i<holes.size();++i){auto h=holes[i];if(!planar60::bounded(h.at)||!in(h.radius,.005,5000))return fail(error,"Invalid hole envelope.");for(size_t j=0;j<i;++j)if(planar60::length(h.at-holes[j].at)<=h.radius+holes[j].radius+ligament+1e-6)return fail(error,"Hole head envelopes violate minimum web.");}if(error)error->clear();return true;
}
// Clip a convex polygon by inward shifted halfplanes, not an outward miter.
inline bool inset(const std::vector<Point>& input,double radius,std::vector<Point>* out,std::string* error=nullptr){
 std::vector<Point> p;if(!out||!in(radius,.001,1000)||!planar60::convex(input,&p,error))return false;const auto boundary=p;
 for(size_t i=0;i<boundary.size();++i){const auto a=boundary[i],e=boundary[(i+1)%boundary.size()]-a;const double l=planar60::length(e);auto dist=[&](Point q){return planar60::cross(e,q-a)/l-radius;};std::vector<Point> next;
  for(size_t j=0;j<p.size();++j){auto u=p[j],v=p[(j+1)%p.size()];double du=dist(u),dv=dist(v);if(du>=0)next.push_back(u);if((du>=0)!=(dv>=0))next.push_back(u+(v-u)*(du/(du-dv)));}
  p.clear();for(auto q:next)if(p.empty()||planar60::length(q-p.back())>1e-7)p.push_back(q);if(p.size()>1&&planar60::length(p.front()-p.back())<=1e-7)p.pop_back();if(p.size()<3)return fail(error,"Cutter does not fit inside pocket.");
 }
 std::vector<Point> checked;if(!planar60::convex(p,&checked,error))return false;for(auto q:checked)if(planar60::clearance(boundary,q)<radius-1e-7)return fail(error,"Inset numerical clearance failed.");*out=std::move(checked);if(error)error->clear();return true;
}
struct Pocket {planar60::Contour settings;double stepover=2;};
inline bool pocket(const Pocket& f,neutral49::Plan* output,std::string* error=nullptr){
 const auto& s=f.settings; if(!output||!in(s.stockWidth,1,1e5)||!in(s.stockHeight,1,1e5)||!in(s.thickness,.1,1000)||!in(s.diameter,.1,100)||!in(s.safeZ,1,1000)||!in(s.depth,.01,s.thickness)||s.depth>=s.thickness||!in(s.stepDown,.01,s.depth)||!in(f.stepover,.01,s.diameter/2)||!in(s.feed,1,1e5)||!in(s.plunge,1,s.feed)||!in(s.rapid,s.feed,1e5))return fail(error,"Invalid blind pocket inputs.");
 std::vector<Point> path;if(!inset(s.profile,s.diameter/2,&path,error))return false;for(auto q:s.profile)if(q.x<0||q.y<0||q.x>s.stockWidth||q.y>s.stockHeight)return fail(error,"Pocket lies outside stock.");
 double lo=path.front().y,hi=lo;for(auto q:path){lo=std::min(lo,q.y);hi=std::max(hi,q.y);}const double rows=std::ceil((hi-lo)/f.stepover),layers=std::ceil(s.depth/s.stepDown);if(rows<1||layers*(rows*2+path.size()+5)>20000)return fail(error,"Pocket move budget exceeded.");
 std::vector<std::pair<Point,Point>> raster;for(int i=0;i<static_cast<int>(rows);++i){const double y=lo+(hi-lo)*(i+.5)/rows;std::vector<double> xs;for(size_t j=0;j<path.size();++j){auto a=path[j],b=path[(j+1)%path.size()];if((a.y<=y&&b.y>y)||(b.y<=y&&a.y>y))xs.push_back(a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y));}if(xs.size()!=2)return fail(error,"Ambiguous pocket scanline.");std::sort(xs.begin(),xs.end());if(xs[1]-xs[0]<1e-7)return fail(error,"Degenerate pocket scanline.");Point a{xs[0],y},b{xs[1],y};if(i%2)std::swap(a,b);raster.emplace_back(a,b);}
 if(s.clockwise)std::reverse(path.begin(),path.end());std::vector<neutral49::Move> moves;const auto start=raster.front().first;
 for(int layer=1;layer<=static_cast<int>(layers);++layer){double z=-std::min(s.depth,layer*s.stepDown);moves.push_back({"RAPID_XY",start.x,start.y,s.safeZ,s.rapid});moves.push_back({"FEED_Z",start.x,start.y,z,s.plunge});for(auto row:raster){moves.push_back({"FEED_XY",row.first.x,row.first.y,z,s.feed});moves.push_back({"FEED_XY",row.second.x,row.second.y,z,s.feed});}for(auto q:path)moves.push_back({"FEED_XY",q.x,q.y,z,s.feed});moves.push_back({"FEED_XY",path.front().x,path.front().y,z,s.feed});moves.push_back({"RETRACT_Z",path.front().x,path.front().y,s.safeZ,s.rapid});}
 return neutral49::audit(moves,s.safeZ,s.depth,output,error);
}
// Single full-width edge flange, folded to the negative side of the source plane.
// Cross section is exactly two concentric circular arcs plus straight tangents.
struct Flange {double thickness=1.5,radius=2,length=15,angle=90,k=.33;};
struct FlangeSection {Point outerStart,outerMid,outerEnd,outerTip,innerTip,innerEnd,innerMid,innerStart;double area=0,allowance=0;};
inline bool flange(const Flange& f,FlangeSection* out,std::string* error=nullptr){
 if(!out||!in(f.thickness,.01,100)||!in(f.radius,.01,1000)||!in(f.length,.01,10000)||!in(f.angle,1,90)||!in(f.k,0,1))return fail(error,"Invalid flange dimensions (1–90 degrees).");
 const double a=f.angle*std::acos(-1.)/180,R=f.radius+f.thickness;auto arc=[&](double r,double theta){return Point{r*std::sin(theta),-R+r*std::cos(theta)};};const Point tangent{std::cos(a),-std::sin(a)};FlangeSection s;
 s.outerStart=arc(R,0);s.outerMid=arc(R,a/2);s.outerEnd=arc(R,a);s.outerTip=s.outerEnd+tangent*f.length;s.innerStart=arc(f.radius,0);s.innerMid=arc(f.radius,a/2);s.innerEnd=arc(f.radius,a);s.innerTip=s.innerEnd+tangent*f.length;s.area=f.thickness*f.length+a*f.thickness*(f.radius+f.thickness/2);s.allowance=a*(f.radius+f.k*f.thickness);*out=s;if(error)error->clear();return true;
}
}
