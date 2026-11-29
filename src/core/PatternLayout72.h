#pragma once
#include <array>
#include <cmath>
#include <numbers>
#include "ArticulatedFrameEuler.h"
namespace cad::pattern72 {
using Vec=std::array<double,3>;
struct Placement { Vec position{}; double yaw=0,pitch=0,roll=0; };
inline bool bounded(double x,double limit=1e6){return std::isfinite(x)&&std::abs(x)<=limit;}
inline bool validCircular(int count,Vec center,double step){
    if(count<2||count>32||!bounded(step,360)||std::abs(step)<1e-7)return false;
    for(double x:center)if(!bounded(x))return false;
    // No ordinal may revisit the source or another ordinal modulo a turn.
    for(int i=1;i<count;++i)if(std::abs(std::remainder(i*step,360.))<1e-7)return false;
    return true;
}
inline bool placement(Placement source,Vec v,double step,int ordinal,Placement* out){
    if(!out||ordinal<0||ordinal>=32||!bounded(source.yaw,36000)||!bounded(step,360))return false;
    for(int i=0;i<3;++i)if(!bounded(source.position[i])||!bounded(v[i]))return false;
    Placement p=source;
    if(step==0){for(int i=0;i<3;++i)p.position[i]+=ordinal*v[i];}
    else{const double angle=ordinal*step*std::numbers::pi/180.,c=std::cos(angle),s=std::sin(angle),x=source.position[0]-v[0],y=source.position[1]-v[1];p.position[0]=v[0]+c*x-s*y;p.position[1]=v[1]+s*x+c*y;p.yaw+=ordinal*step;}
    for(double x:p.position)if(!bounded(x))return false;
    if(!bounded(p.yaw,36000))return false;
    *out=p;return true;
}
// A world-axis rotation acts on both the occurrence origin and its orientation.
inline bool axisDirection(Vec raw,Vec* out){
    if(!out)return false;for(double v:raw)if(!bounded(v))return false;
    const double length=std::hypot(raw[0],raw[1],raw[2]);if(length<1e-9)return false;
    for(auto& v:raw)v/=length;*out=raw;return true;
}
inline bool arbitraryPlacement(Placement source,Vec center,Vec rawAxis,double step,int ordinal,Placement* out){
    Vec a;if(!out||!axisDirection(rawAxis,&a)||ordinal<0||ordinal>=32||!bounded(step,360)||std::abs(step)<1e-7)return false;
    for(int i=0;i<3;++i)if(!bounded(source.position[i])||!bounded(center[i]))return false;
    if(!bounded(source.yaw,36000)||!bounded(source.pitch,36000)||!bounded(source.roll,36000))return false;
    constexpr double rad=std::numbers::pi/180.;const double t=ordinal*step*rad,c=std::cos(t),s=std::sin(t),k=1-c,x=a[0],y=a[1],z=a[2];
    const std::array<double,9> rot{c+x*x*k,x*y*k-z*s,x*z*k+y*s,y*x*k+z*s,c+y*y*k,y*z*k-x*s,z*x*k-y*s,z*y*k+x*s,c+z*z*k};
    // Authored occurrence Euler angles need not be in canonical ranges.
    const double cy=std::cos(source.yaw*rad),sy=std::sin(source.yaw*rad),cp=std::cos(source.pitch*rad),sp=std::sin(source.pitch*rad),cr=std::cos(source.roll*rad),sr=std::sin(source.roll*rad);
    const std::array<double,9> base{cy*cp,cy*sp*sr-sy*cr,cy*sp*cr+sy*sr,sy*cp,sy*sp*sr+cy*cr,sy*sp*cr-cy*sr,-sp,cp*sr,cp*cr};
    std::array<double,9> result{};Placement p{};
    for(int i=0;i<3;++i){p.position[i]=center[i];for(int j=0;j<3;++j){p.position[i]+=rot[3*i+j]*(source.position[j]-center[j]);for(int l=0;l<3;++l)result[3*i+l]+=rot[3*i+j]*base[3*j+l];}if(!bounded(p.position[i]))return false;}
    joint_frame::Euler e;if(!joint_frame::toEuler(result,&e))return false;p.yaw=e.yaw/rad;p.pitch=e.pitch/rad;p.roll=e.roll/rad;*out=p;return true;
}
} // namespace cad::pattern72
