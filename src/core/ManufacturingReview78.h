#pragma once
// Portable, bounded review mathematics. No stock-removal, machine or tooling certification.
#include "NeutralPath49.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <sstream>
#include <locale>
#include <iomanip>
#include <string>
#include <vector>
namespace cad::review78 {
using Vec=std::array<double,3>;
inline bool finite(const Vec& v){return std::all_of(v.begin(),v.end(),[](double x){return std::isfinite(x)&&std::abs(x)<=1e9;});}
inline double norm(const Vec& v){return std::hypot(v[0],v[1],v[2]);}
inline bool fail(std::string* e,const char* message){if(e)*e=message;return false;}
struct SeamSample{Vec a,b,normalA,normalB;};
struct SeamReview{double gap=0,angle=0;bool positional=false,tangent=false;};
// Tangent-plane continuity, independent of normal sign; does not prove G1 over the full edge.
inline bool seam(const std::vector<SeamSample>& samples,double gapLimit,double angleLimit,SeamReview* out,std::string* e=nullptr){
 if(!out||samples.size()<3||samples.size()>101||!std::isfinite(gapLimit)||gapLimit<=0||gapLimit>1||!std::isfinite(angleLimit)||angleLimit<0||angleLimit>90)return fail(e,"Invalid seam sampling limits.");
 SeamReview r;
 for(const auto& s:samples){if(!finite(s.a)||!finite(s.b)||!finite(s.normalA)||!finite(s.normalB))return fail(e,"Nonfinite seam witness.");const double na=norm(s.normalA),nb=norm(s.normalB);if(na<1e-15||nb<1e-15)return fail(e,"Singular seam normal.");Vec delta{},a{},b{};for(int i=0;i<3;++i){delta[i]=s.a[i]-s.b[i];a[i]=s.normalA[i]/na;b[i]=s.normalB[i]/nb;}double dot=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];const Vec cross{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};r.gap=std::max(r.gap,norm(delta));r.angle=std::max(r.angle,std::atan2(norm(cross),std::abs(dot))*180/std::numbers::pi);}
 r.positional=r.gap<=gapLimit;r.tangent=r.positional&&r.angle<=angleLimit;*out=r;if(e)e->clear();return true;
}
struct Bend{double angle,radius,k;};
struct Zone{double start,end;bool bend;size_t index;};
struct Layout{double length=0,width=0;std::vector<Zone> zones;};
inline bool develop(const std::vector<double>& flanges,const std::vector<Bend>& bends,double width,double thickness,Layout* out,std::string* e=nullptr){
 auto valid=[](double x){return std::isfinite(x)&&x>0&&x<=1e6;};if(!out||bends.empty()||bends.size()>50||flanges.size()!=bends.size()+1||!valid(width)||!valid(thickness))return fail(e,"Invalid folded sheet inventory.");Layout r;r.width=width;
 for(size_t i=0;i<flanges.size();++i){if(!valid(flanges[i]))return fail(e,"Invalid straight flange length.");double end=r.length+flanges[i];r.zones.push_back({r.length,end,false,i});r.length=end;if(i<bends.size()){const auto& b=bends[i];if(!std::isfinite(b.angle)||std::abs(b.angle)<15||std::abs(b.angle)>165||!valid(b.radius)||!std::isfinite(b.k)||b.k<0||b.k>1)return fail(e,"Invalid bend allowance inputs.");end=r.length+std::abs(b.angle)*std::numbers::pi/180*(b.radius+b.k*thickness);r.zones.push_back({r.length,end,true,i});r.length=end;}}
 if(!std::isfinite(r.length)||r.length>1e8)return fail(e,"Developed sheet exceeds review bounds.");*out=std::move(r);if(e)e->clear();return true;
}
struct Hole{size_t flange;double along,across,diameter;double span=0,angle=0;};
struct FlatHole{double x,y,diameter;size_t flange;double span=0,angle=0;};
// Span is the distance between semicircular end centres, not overall length.
inline double cutArea(double diameter,double span){return std::numbers::pi*diameter*diameter/4+diameter*span;}
inline double slotRadians(double angle){return std::remainder(angle,360.)*std::numbers::pi/180;}
// Exact capsule centre-segment distance in the developed sheet plane. Use
// conservative numerical padding for near-contact, and preserve circle behavior.
inline double envelopeRadius(const FlatHole& h){return (h.diameter+h.span)/2;}
using P2=std::array<double,2>;
inline P2 sub2(P2 a,P2 b){return {a[0]-b[0],a[1]-b[1]};}
inline double dot2(P2 a,P2 b){return a[0]*b[0]+a[1]*b[1];}
inline double cross2(P2 a,P2 b){return a[0]*b[1]-a[1]*b[0];}
inline double pointSegment2(P2 p,P2 a,P2 b){auto d=sub2(b,a),v=sub2(p,a);double den=dot2(d,d);double t=den>0?std::clamp(dot2(v,d)/den,0.,1.):0.;return std::hypot(v[0]-t*d[0],v[1]-t*d[1]);}
inline double centreDistance(const FlatHole& a,const FlatHole& b){
    const double t=slotRadians(a.angle),u=slotRadians(b.angle);
    // Translate to the first centre to reduce cancellation in large layouts.
    const P2 p{-a.span/2*std::cos(t),-a.span/2*std::sin(t)},q{-p[0],-p[1]},r{b.x-a.x-b.span/2*std::cos(u),b.y-a.y-b.span/2*std::sin(u)},s{b.x-a.x+b.span/2*std::cos(u),b.y-a.y+b.span/2*std::sin(u)};
    const auto v=sub2(q,p),w=sub2(s,r),k=sub2(r,p);const double den=cross2(v,w);
    if(den!=0){const double x=cross2(k,w)/den,y=cross2(k,v)/den;if(x>=0&&x<=1&&y>=0&&y<=1)return 0.;}
    return std::min({pointSegment2(p,r,s),pointSegment2(q,r,s),pointSegment2(r,p,q),pointSegment2(s,p,q)});
}
inline bool sufficientWeb(const FlatHole& a,const FlatHole& b,double web){
    if(a.span==0&&b.span==0)return std::hypot(a.x-b.x,a.y-b.y)>=a.diameter/2+b.diameter/2+web;
    const double pad=1e-8+1e-12*std::max({std::abs(a.x),std::abs(a.y),std::abs(b.x),std::abs(b.y),a.span,b.span});
    return std::min(centreDistance(a,b),centreDistance(b,a))>=a.diameter/2+b.diameter/2+web+pad;
}
inline bool holes(const Layout& layout,const std::vector<Hole>& input,double edgeMargin,double bendMargin,double web,std::vector<FlatHole>* out,std::string* e=nullptr){
 if(!out||layout.zones.empty()||layout.zones.size()>101||!std::isfinite(layout.width)||layout.width<=0||!std::isfinite(layout.length)||layout.length<=0||input.size()>200)return fail(e,"Invalid hole review inventory.");for(double v:{edgeMargin,bendMargin,web})if(!std::isfinite(v)||v<0||v>1e6)return fail(e,"Invalid hole margins.");
 double last=0;for(size_t i=0;i<layout.zones.size();++i){const auto& z=layout.zones[i];if(!std::isfinite(z.start)||!std::isfinite(z.end)||z.start!=last||z.end<=z.start||z.bend!=(i%2==1)||z.index!=i/2)return fail(e,"Invalid developed station map.");last=z.end;}if(last!=layout.length||layout.zones.back().bend)return fail(e,"Invalid developed sheet extent.");
 std::vector<FlatHole> result;for(const auto& h:input){if(h.flange>=((layout.zones.size()+1)/2)||!std::isfinite(h.along)||!std::isfinite(h.across)||!std::isfinite(h.diameter)||h.diameter<=0||h.diameter>1e6||!std::isfinite(h.span)||h.span<0||h.span>1e6||(h.span>0&&h.span<1e-4)||!std::isfinite(h.angle)||std::abs(h.angle)>360)return fail(e,"Invalid flange cut profile.");const size_t i=2*h.flange;const auto& z=layout.zones[i];double r=h.diameter/2,left=i?bendMargin:edgeMargin,right=i+1<layout.zones.size()?bendMargin:edgeMargin;const double a=slotRadians(h.angle),rx=r+h.span/2*std::abs(std::cos(a)),ry=r+h.span/2*std::abs(std::sin(a));if(h.along<rx+left||h.along>z.end-z.start-rx-right||h.across<ry+edgeMargin||h.across>layout.width-ry-edgeMargin)return fail(e,"Hole violates sheet edge or bend-zone clearance.");FlatHole f{z.start+h.along,h.across,h.diameter,h.flange,h.span,h.angle};for(const auto& p:result)if(!sufficientWeb(f,p,web))return fail(e,"Hole or slot profiles overlap or violate minimum web.");result.push_back(f);}
 *out=std::move(result);if(e)e->clear();return true;
}
// Review-only DXF in mm, straight blank and circular proposed holes.
inline bool flatDxf(const Layout& layout,const std::vector<Hole>& input,double edge,double bend,double web,std::string* out,std::string* e=nullptr){
 if(!out)return fail(e,"Missing DXF output.");std::vector<FlatHole> mapped;if(!holes(layout,input,edge,bend,web,&mapped,e))return false;
 std::ostringstream d;d.imbue(std::locale::classic());d<<std::setprecision(17)<<"0\nSECTION\n2\nHEADER\n9\n$ACADVER\n1\nAC1015\n9\n$INSUNITS\n70\n4\n0\nENDSEC\n0\nSECTION\n2\nTABLES\n0\nTABLE\n2\nLTYPE\n5\n100\n70\n1\n0\nLTYPE\n2\nCONTINUOUS\n70\n0\n3\nSolid line\n72\n65\n73\n0\n40\n0.0\n0\nENDTAB\n0\nTABLE\n2\nLAYER\n5\n101\n70\n4\n";
 for(const auto& layer:std::array<const char*,4>{"REVIEW_OUTLINE","BEND_ZONE","BEND_CENTER","REVIEW_HOLES"})d<<"0\nLAYER\n2\n"<<layer<<"\n70\n0\n62\n7\n6\nCONTINUOUS\n";
 d<<"0\nENDTAB\n0\nENDSEC\n0\nSECTION\n2\nENTITIES\n";
 auto line=[&](const char* layer,double x,double y,double u,double v){d<<"0\nLINE\n8\n"<<layer<<"\n10\n"<<x<<"\n20\n"<<y<<"\n30\n0\n11\n"<<u<<"\n21\n"<<v<<"\n31\n0\n";};
 line("REVIEW_OUTLINE",0,0,layout.length,0);line("REVIEW_OUTLINE",layout.length,0,layout.length,layout.width);line("REVIEW_OUTLINE",layout.length,layout.width,0,layout.width);line("REVIEW_OUTLINE",0,layout.width,0,0);
 for(const auto& z:layout.zones)if(z.bend){line("BEND_ZONE",z.start,0,z.start,layout.width);line("BEND_ZONE",z.end,0,z.end,layout.width);line("BEND_CENTER",(z.start+z.end)/2,0,(z.start+z.end)/2,layout.width);}
 for(const auto& h:mapped){if(h.span==0){d<<"0\nCIRCLE\n8\nREVIEW_HOLES\n10\n"<<h.x<<"\n20\n"<<h.y<<"\n30\n0\n40\n"<<h.diameter/2<<"\n";continue;}
  const double a=slotRadians(h.angle),r=h.diameter/2,ux=std::cos(a),uy=std::sin(a),nx=-uy*r,ny=ux*r;
  const double ax=h.x-ux*h.span/2,ay=h.y-uy*h.span/2,bx=h.x+ux*h.span/2,by=h.y+uy*h.span/2;
  line("REVIEW_HOLES",ax+nx,ay+ny,bx+nx,by+ny);line("REVIEW_HOLES",bx-nx,by-ny,ax-nx,ay-ny);
  auto angle360=[](double v){v=std::fmod(v,360.);return v<0?v+360:v;};
  auto arc=[&](double x,double y,double from){d<<"0\nARC\n8\nREVIEW_HOLES\n10\n"<<x<<"\n20\n"<<y<<"\n30\n0\n40\n"<<r<<"\n50\n"<<angle360(from)<<"\n51\n"<<angle360(from+180)<<"\n";};
  arc(bx,by,h.angle-90);arc(ax,ay,h.angle+90);
 }
 d<<"0\nENDSEC\n0\nEOF\n";*out=d.str();if(e)e->clear();return true;
}
struct Box{Vec lo,hi;};
struct Hit{size_t move,fixture;double fraction;};
// Continuous segment versus expanded fixture AABB. Expansion is conservative
// for a cylindrical vertical tool envelope; touching is classified as a hit.
inline bool segmentBox(const Vec& a,const Vec& b,const Box& box,double* t){double lo=0,hi=1;for(int i=0;i<3;++i){const double d=b[i]-a[i];if(d==0){if(a[i]<box.lo[i]||a[i]>box.hi[i])return false;continue;}double x=(box.lo[i]-a[i])/d,y=(box.hi[i]-a[i])/d;if(x>y)std::swap(x,y);lo=std::max(lo,x);hi=std::min(hi,y);if(lo>hi)return false;}*t=lo;return true;}
inline bool fixtures(const std::vector<neutral49::Move>& moves,double safeZ,double depth,double radius,double height,double margin,const std::vector<Box>& boxes,std::vector<Hit>* out,std::string* e=nullptr){
 if(!out||boxes.empty()||boxes.size()>64||!std::isfinite(radius)||radius<=0||radius>1000||!std::isfinite(height)||height<=0||height>1000||!std::isfinite(margin)||margin<0||margin>1000)return fail(e,"Invalid tool or fixture envelope.");neutral49::Plan p;if(!neutral49::audit(moves,safeZ,depth,&p,e))return false;std::vector<Box> expanded;for(auto b:boxes){if(!finite(b.lo)||!finite(b.hi))return fail(e,"Nonfinite fixture coordinates.");for(int i=0;i<3;++i)if(b.lo[i]>=b.hi[i])return fail(e,"Invalid fixture box extents.");for(int i=0;i<2;++i){b.lo[i]-=radius+margin;b.hi[i]+=radius+margin;}b.lo[2]-=height+margin;b.hi[2]+=margin;for(int i=0;i<3;++i){const double pad=1e-7+1e-12*std::max(std::abs(b.lo[i]),std::abs(b.hi[i]));b.lo[i]-=pad;b.hi[i]+=pad;}expanded.push_back(b);}
 Vec a{0,0,safeZ};std::vector<Hit> result;for(size_t i=0;i<moves.size();++i){const auto& m=moves[i];Vec b{m.x,m.y,m.z};for(size_t j=0;j<expanded.size();++j){double t;if(segmentBox(a,b,expanded[j],&t)){if(result.size()>=20000)return fail(e,"Fixture hit report exceeds bounded budget.");result.push_back({i+1,j+1,t});}}a=b;}*out=std::move(result);if(e)e->clear();return true;
}
}
