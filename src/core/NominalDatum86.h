#pragma once
// Nominal three-plane datum coordinate construction, not datum simulation of
// manufactured surfaces. Exact orthogonal plane geometry is required; no
// least-squares fitting, material boundary modifiers, or GD&T certification.
#include <algorithm>
#include <cmath>
#include <string>
namespace cad::datum86 {
struct Vec {double x=0,y=0,z=0;};
inline Vec add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec mul(Vec a,double t){return {a.x*t,a.y*t,a.z*t};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double norm(Vec a){return std::hypot(a.x,a.y,a.z);}
inline bool finite(Vec a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z)&&std::max({std::abs(a.x),std::abs(a.y),std::abs(a.z)})<=1e9;}
struct Plane {Vec point,normal;};
struct Frame {Vec origin,x,y,z;double residual=0;int tertiarySense=0;};
inline bool build(Plane primary,Plane secondary,Plane tertiary,Frame* output,std::string* error=nullptr){
    const auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!output)return fail("Missing output frame.");
    for(auto* p:{&primary,&secondary,&tertiary}){
        if(!finite(p->point)||!finite(p->normal))return fail("Nonfinite or out-of-range plane.");
        const auto length=norm(p->normal);if(length<1e-12)return fail("Zero plane normal.");p->normal=mul(p->normal,1/length);
    }
    const auto a=primary.normal,b=secondary.normal,c=tertiary.normal;
    if(std::max({std::abs(dot(a,b)),std::abs(dot(a,c)),std::abs(dot(b,c))})>1e-7)return fail("Primary, secondary and tertiary planes must be mutually perpendicular.");
    const double det=dot(a,cross(b,c));if(std::abs(det)<0.999999)return fail("Unstable datum-plane intersection.");
    // Solve relative to primary point to avoid subtracting large world offsets.
    const double db=dot(b,sub(secondary.point,primary.point)),dc=dot(c,sub(tertiary.point,primary.point));
    Frame f;f.origin=add(primary.point,mul(add(mul(cross(c,a),db),mul(cross(a,b),dc)),1/det));
    f.z=a;const Vec x=sub(b,mul(a,dot(a,b)));f.x=mul(x,1/norm(x));f.y=cross(f.z,f.x);
    f.tertiarySense=dot(f.y,c)>0?1:-1;
    if(!finite(f.origin))return fail("Datum origin exceeds supported coordinate range.");
    f.residual=std::max({std::abs(dot(a,sub(f.origin,primary.point))),std::abs(dot(b,sub(f.origin,secondary.point))),std::abs(dot(c,sub(f.origin,tertiary.point)))});
    if(!std::isfinite(f.residual)||f.residual>1e-5)return fail("Datum intersection residual exceeds 0.00001 mm.");
    *output=f;if(error)error->clear();return true;
}
inline Vec coordinates(const Frame& f,Vec p){const auto d=sub(p,f.origin);return {dot(d,f.x),dot(d,f.y),dot(d,f.z)};}
}
