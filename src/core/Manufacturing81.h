#pragma once
#include "DrillPath48.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
namespace cad::manufacture81 {
using Vec=std::array<double,3>;
inline bool finite(Vec a){return std::all_of(a.begin(),a.end(),[](double v){return std::isfinite(v)&&std::abs(v)<=1e9;});}
// Orient a straight blend spine using the dominant component of its saved
// tangent. Reversed OCCT traversal does not reverse the authored radius law.
inline bool radii(Vec tangent,Vec first,Vec last,double savedLength,double low,double high,double* r1,double* r2){
 if(!r1||!r2||!finite(tangent)||!finite(first)||!finite(last)||!std::isfinite(savedLength)||savedLength<=1e-8||!std::isfinite(low)||!std::isfinite(high)||low<1e-5||high<1e-5||low>1e6||high>1e6)return false;
 const double norm=std::hypot(tangent[0],tangent[1],tangent[2]);if(std::abs(norm-1)>1e-6)return false;
 size_t k=0;for(size_t i=1;i<3;++i)if(std::abs(tangent[i])>std::abs(tangent[k]))k=i;
 if(tangent[k]<0)for(auto& a:tangent)a=-a;
 Vec d{last[0]-first[0],last[1]-first[1],last[2]-first[2]};const double len=std::hypot(d[0],d[1],d[2]);
 if(std::abs(len-savedLength)>std::max(1e-5,savedLength*1e-8)||len<=1e-8)return false;
 const double projection=d[0]*tangent[0]+d[1]*tangent[1]+d[2]*tangent[2];if(std::abs(std::abs(projection)/len-1)>1e-8)return false;
 *r1=projection>0?low:high;*r2=projection>0?high:low;return true;
}
struct Bore {int id=0;double x=0,y=0,diameter=0,bottom=0,top=0;bool through=false;};
struct BorePlan {neutral49::Plan path;std::vector<int> selected,excluded;};
// Geometry-derived nominal tool group, NOT a verified drilling cycle. Only
// full-envelope straight bores of matching diameter. Reject overlapping or
// stepped recognized features; no breakthrough allowance or tool tip model.
inline bool borePath(const std::vector<Bore>& bores,double x0,double y0,double bottom,double top,drill48::Input setup,BorePlan* out,std::string* error=nullptr){
 auto fail=[&](const char* why){if(error)*error=why;return false;};
 if(!out||bores.empty()||bores.size()>512||!finite({x0,y0,bottom})||!std::isfinite(top)||top<=bottom||std::abs(top-bottom-setup.thickness)>1e-5||!std::isfinite(setup.diameter)||setup.diameter<=0)return fail("Invalid recognized bore inventory or stock envelope.");
 BorePlan p;setup.holes.clear();std::vector<int> ids;
 for(const auto& b:bores){if(b.id<=0||std::find(ids.begin(),ids.end(),b.id)!=ids.end()||!finite({b.x,b.y,b.diameter})||!finite({b.bottom,b.top,0})||b.diameter<=0||b.top<=b.bottom)return fail("Invalid or duplicate bore evidence.");ids.push_back(b.id);}
 auto sorted=bores;std::sort(sorted.begin(),sorted.end(),[](const Bore& a,const Bore& b){if(a.x!=b.x)return a.x<b.x;if(a.y!=b.y)return a.y<b.y;return a.id<b.id;});
 for(const auto& b:sorted){if(!b.through||std::abs(b.diameter-setup.diameter)>1e-4||std::abs(b.top-top)>1e-3||std::abs(b.bottom-bottom)>1e-3){p.excluded.push_back(b.id);continue;}
  for(const auto& other:sorted)if(other.id!=b.id&&std::hypot(b.x-other.x,b.y-other.y)<(b.diameter+other.diameter)/2-1e-7)return fail("Overlapping or stepped recognized bore geometry; review separately.");
  setup.holes.push_back({b.x-x0,b.y-y0,setup.thickness});p.selected.push_back(b.id);
 }
 if(p.selected.empty())return fail("No matching full-envelope bores for this tool diameter.");
 if(!drill48::plan(setup,&p.path,error))return false;*out=std::move(p);if(error)error->clear();return true;
}
struct Comparison{double target=0,stock=0,common=0,missing=0,excess=0,tolerance=0;};
// Independent Boolean common and two differences must reconcile both volumes.
inline bool balance(double target,double stock,double common,double missing,double excess,Comparison* out){
 if(!out)return false;for(double v:{target,stock,common,missing,excess})if(!std::isfinite(v)||v<0)return false;
 if(target<=1e-12||stock<=1e-12)return false;
 const double tol=std::max(1e-7,std::max(target,stock)*1e-8);
 if(common>std::min(target,stock)+tol||std::abs(target-common-missing)>tol||std::abs(stock-common-excess)>tol)return false;
 *out={target,stock,common,missing,excess,tol};return true;
}
}
