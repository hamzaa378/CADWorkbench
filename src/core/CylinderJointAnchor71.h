#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace cad::joint71 {
using Vec=std::array<double,3>;
struct Cylinder{Vec point{},axis{};double radius=0;};
inline bool finite(Vec v){return std::all_of(v.begin(),v.end(),[](double x){return std::isfinite(x)&&std::abs(x)<=1e9;});}
inline double dot(Vec a,Vec b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline Vec sub(Vec a,Vec b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline Vec cross(Vec a,Vec b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline bool valid(const Cylinder& c){return finite(c.point)&&finite(c.axis)&&std::abs(dot(c.axis,c.axis)-1.)<=1e-8&&std::isfinite(c.radius)&&c.radius>1e-9&&c.radius<=1e9;}
// The witness is an analytic infinite axis, not a particular trimmed face.
// Multiple axial segments on the same line/radius are equivalent by design.
inline bool coaxial(const Cylinder& a,const Cylinder& b){if(!valid(a)||!valid(b))return false;const auto angular=cross(a.axis,b.axis),radial=cross(sub(a.point,b.point),a.axis);return dot(angular,angular)<=1e-14&&dot(radial,radial)<=1e-10;}
inline bool matches(const Cylinder& saved,const Cylinder& candidate){return coaxial(saved,candidate)&&coaxial(candidate,saved)&&std::abs(saved.radius-candidate.radius)<=std::max(1e-7,std::min(saved.radius,candidate.radius)*1e-9);}
inline Vec project(Vec point,const Cylinder& c){const double t=dot(sub(point,c.point),c.axis);return {c.point[0]+t*c.axis[0],c.point[1]+t*c.axis[1],c.point[2]+t*c.axis[2]};}
// Nominal external spur-gear relationship. Input axes are world unit vectors.
inline bool externalGearRatio(const Cylinder& a,const Cylinder& b,int leaderTeeth,int followerTeeth,double module,double tolerance,double* ratio,double* distance){
    if(!ratio||!distance||!valid(a)||!valid(b)||leaderTeeth<8||leaderTeeth>1000||followerTeeth<8||followerTeeth>1000||!std::isfinite(module)||module<=0||module>1000||!std::isfinite(tolerance)||tolerance<0||tolerance>module/4)return false;
    const auto angular=cross(a.axis,b.axis),offset=cross(sub(a.point,b.point),a.axis);
    const double actual=std::sqrt(dot(offset,offset)),nominal=module*(leaderTeeth+followerTeeth)/2.;
    const auto reverseOffset=cross(sub(b.point,a.point),b.axis);
    const double reverseDistance=std::sqrt(dot(reverseOffset,reverseOffset));
    if(dot(angular,angular)>1e-14||actual<=1e-7||reverseDistance<=1e-7||
       std::abs(actual-nominal)>tolerance+1e-9||std::abs(reverseDistance-nominal)>tolerance+1e-9||
       std::abs(actual-reverseDistance)>tolerance+1e-9)return false;
    *distance=actual;*ratio=(dot(a.axis,b.axis)>=0?-1.:1.)*leaderTeeth/followerTeeth;return true;
}
// Nominal rack pitch line and pinion axis. The supplied line must be the
// authored pitch line, not an arbitrary edge or a certified contact model.
inline bool rackPinionRatio(const Cylinder& pinion,Vec rackPoint,Vec rackDirection,int teeth,double module,double tolerance,double* ratio,double* distance){
    if(!ratio||!distance||!valid(pinion)||!finite(rackPoint)||!finite(rackDirection)||std::abs(dot(rackDirection,rackDirection)-1.)>1e-8||std::abs(dot(pinion.axis,rackDirection))>1e-7||teeth<8||teeth>1000||!std::isfinite(module)||module<=0||module>1000||!std::isfinite(tolerance)||tolerance<0||tolerance>module/4)return false;
    const auto normal=cross(pinion.axis,rackDirection);const double signedDistance=dot(sub(rackPoint,pinion.point),normal),radius=module*teeth/2.;
    if(std::abs(signedDistance)<=1e-7||std::abs(std::abs(signedDistance)-radius)>tolerance+1e-9)return false;
    // v = omega x r; normal = axis x direction, so positive normal means negative travel.
    *ratio=(signedDistance>0?-1.:1.)*radius*std::acos(-1.)/180.;*distance=std::abs(signedDistance);return true;
}

}
