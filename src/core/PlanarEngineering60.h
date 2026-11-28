#pragma once
// Shared conservative straight-sided convex-profile geometry, millimetres.
// Deliberately no Qt or OCCT dependencies. Reject rather than infer concave offsets.
#include "NeutralPath49.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>
namespace cad::planar60 {
struct Point {double x=0,y=0;};
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y};}
inline Point operator*(Point a,double s){return {a.x*s,a.y*s};}
inline double cross(Point a,Point b){return a.x*b.y-a.y*b.x;}
inline double dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline double length(Point a){return std::hypot(a.x,a.y);}
inline bool bounded(Point p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::abs(p.x)<=1e5&&std::abs(p.y)<=1e5;}
inline bool fail(std::string* error,const char* text){if(error)*error=text;return false;}
inline bool convex(const std::vector<Point>& input,std::vector<Point>* out,std::string* error=nullptr){
 if(!out||input.size()<3||input.size()>128)return fail(error,"Need 3-128 ordered polygon vertices.");
 double twiceArea=0;for(std::size_t i=0;i<input.size();++i){auto a=input[i],b=input[(i+1)%input.size()];if(!bounded(a)||length(b-a)<1e-5)return fail(error,"Invalid or duplicate vertex.");twiceArea+=cross(a,b);}
 if(!std::isfinite(twiceArea)||std::abs(twiceArea)<1e-8)return fail(error,"Degenerate polygon.");
 auto v=input;if(twiceArea<0)std::reverse(v.begin(),v.end());
 // Every other vertex must be strictly on the inside of each directed edge.
 // This also rejects self-intersecting and repeated-vertex polygons.
 for(std::size_t i=0;i<v.size();++i){auto e=v[(i+1)%v.size()]-v[i];for(std::size_t j=0;j<v.size();++j){if(j==i||j==(i+1)%v.size())continue;if(cross(e,v[j]-v[i])/length(e)<=1e-6)return fail(error,"Profile must be strictly convex, simple and non-collinear.");}}
 *out=std::move(v);if(error)error->clear();return true;
}
inline double clearance(const std::vector<Point>& v,Point p){double d=std::numeric_limits<double>::infinity();for(std::size_t i=0;i<v.size();++i){auto e=v[(i+1)%v.size()]-v[i];d=std::min(d,cross(e,p-v[i])/length(e));}return d;}
struct Hole {Point at;double radius=0;};
inline bool holes(const std::vector<Point>& outline,const std::vector<Hole>& list,double ligament,std::string* error=nullptr){
 std::vector<Point> v;if(!convex(outline,&v,error))return false;if(list.empty()||list.size()>200||!std::isfinite(ligament)||ligament<0||ligament>1e4)return fail(error,"Invalid hole count or ligament.");
 for(std::size_t i=0;i<list.size();++i){const auto h=list[i];if(!bounded(h.at)||!std::isfinite(h.radius)||h.radius<1e-5||h.radius>1e4||clearance(v,h.at)<h.radius+ligament+1e-6)return fail(error,"Hole envelope reaches profile boundary.");for(std::size_t j=0;j<i;++j)if(length(h.at-list[j].at)<h.radius+list[j].radius+ligament+1e-6)return fail(error,"Hole envelopes overlap or violate minimum web.");}if(error)error->clear();return true;
}
// Outward offset of convex supporting lines; mitered tool centre corners.
inline bool offset(const std::vector<Point>& input,double radius,std::vector<Point>* out,std::string* error=nullptr){
 std::vector<Point> v;if(!out||!std::isfinite(radius)||radius<=0||radius>1e3)return fail(error,"Invalid cutter radius.");if(!convex(input,&v,error))return false;std::vector<Point> result;
 for(std::size_t i=0;i<v.size();++i){auto a=v[i]-v[(i+v.size()-1)%v.size()],b=v[(i+1)%v.size()]-v[i];a=a*(1/length(a));b=b*(1/length(b));double det=cross(a,b);if(det<1e-4)return fail(error,"Offset corner is ill-conditioned.");Point p=v[i]+Point{a.y,-a.x}*radius,q=v[i]+Point{b.y,-b.x}*radius;Point c=p+a*(cross(q-p,b)/det);if(!bounded(c)||length(c-v[i])>20*radius)return fail(error,"Excessive miter extension.");result.push_back(c);}
 std::vector<Point> checked;if(!convex(result,&checked,error))return false;*out=std::move(result);return true;
}
struct Contour {std::vector<Point> profile;double stockWidth=100,stockHeight=80,thickness=10,diameter=10,safeZ=10,depth=3,stepDown=1,feed=200,plunge=100,rapid=1000;bool clockwise=true;};
inline bool contour(const Contour& f,neutral49::Plan* out,std::string* error=nullptr){
 auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
 if(!out||!in(f.stockWidth,1,1e5)||!in(f.stockHeight,1,1e5)||!in(f.thickness,.1,1000)||!in(f.diameter,.1,100)||!in(f.safeZ,1,1000)||!in(f.depth,.01,f.thickness)||f.depth>=f.thickness||!in(f.stepDown,.01,f.depth)||!in(f.feed,1,1e5)||!in(f.plunge,1,f.feed)||!in(f.rapid,f.feed,1e5))return fail(error,"Invalid blind contour inputs.");
 std::vector<Point> path;if(!offset(f.profile,f.diameter/2,&path,error))return false;const double r=f.diameter/2;
 for(auto p:path)if(p.x<r||p.y<r||p.x>f.stockWidth-r||p.y>f.stockHeight-r)return fail(error,"Tool envelope exceeds rectangular stock.");
 if(f.clockwise)std::reverse(path.begin(),path.end());const double layers=std::ceil(f.depth/f.stepDown);if(layers*(path.size()+3)>20000)return fail(error,"Contour move budget exceeded.");
 std::vector<neutral49::Move> moves;const auto p=path.front();for(int i=1;i<=static_cast<int>(layers);++i){double z=-std::min(f.depth,i*f.stepDown);moves.push_back({"RAPID_XY",p.x,p.y,f.safeZ,f.rapid});moves.push_back({"FEED_Z",p.x,p.y,z,f.plunge});for(std::size_t j=1;j<=path.size();++j){auto q=path[j%path.size()];moves.push_back({"FEED_XY",q.x,q.y,z,f.feed});}moves.push_back({"RETRACT_Z",p.x,p.y,f.safeZ,f.rapid});}return neutral49::audit(moves,f.safeZ,f.depth,out,error);
}
// A straight bend band on a convex flat blank. Neutral-axis allowance, actual
// line/blank intersections, overall perpendicular extent and hole-to-band clearance.
// Not a folded shape, relief design, press brake or springback simulation.
struct Bend {Point a,b;double thickness=1.5,radius=1.5,k=.33,angle=90,minExtent=3;};
struct BendResult {double allowance=0,lineLength=0,sideA=0,sideB=0;Point start,end;};
inline bool bend(const std::vector<Point>& outline,const std::vector<Hole>& cutouts,const Bend& f,BendResult* out,std::string* error=nullptr){
 std::vector<Point> v;if(!out||!convex(outline,&v,error))return false;auto in=[](double n,double lo,double hi){return std::isfinite(n)&&n>=lo&&n<=hi;};
 if(!bounded(f.a)||!bounded(f.b)||length(f.b-f.a)<1e-5||!in(f.thickness,.01,100)||!in(f.radius,.01,1000)||!in(f.k,0,1)||!in(std::abs(f.angle),.01,179)||!in(f.minExtent,0,1e4))return fail(error,"Invalid bend datum or rule.");
 if(!cutouts.empty()&&!holes(outline,cutouts,0,error))return false;
 const auto d=(f.b-f.a)*(1/length(f.b-f.a));const double allowance=std::abs(f.angle)*std::acos(-1.)/180*(f.radius+f.k*f.thickness);double lo=std::numeric_limits<double>::infinity(),hi=-lo;std::vector<double> hit;
 for(std::size_t i=0;i<v.size();++i){auto p=v[i],q=v[(i+1)%v.size()];double a=cross(d,p-f.a),b=cross(d,q-f.a);lo=std::min(lo,a);hi=std::max(hi,a);if(std::abs(a)<1e-6)return fail(error,"Bend line hits a polygon vertex; choose an unambiguous datum.");if((a<0)!=(b<0))hit.push_back(dot(p+(q-p)*(a/(a-b))-f.a,d));}
 if(hit.size()!=2||-lo<allowance/2+f.minExtent||hi<allowance/2+f.minExtent)return fail(error,"Bend does not cross blank with required perpendicular extent.");
 for(auto h:cutouts)if(std::abs(cross(d,h.at-f.a))<=allowance/2+h.radius+1e-6)return fail(error,"Cutout crosses bend allowance band.");
 std::sort(hit.begin(),hit.end());*out={allowance,hit[1]-hit[0],-lo-allowance/2,hi-allowance/2,f.a+d*hit[0],f.a+d*hit[1]};if(error)error->clear();return true;
}
}
