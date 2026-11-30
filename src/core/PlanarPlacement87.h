#pragma once
// Explicit three-coordinate planar placement. Not a persistent joint, contact
// simulator, continuous collision proof or solver for arbitrary closed loops.
#include "GeometryWitness74.h"
#include "NominalDatum86.h"
#include "ArticulatedFrameEuler.h"
#include <array>
#include <limits>
#include <string>
namespace cad::planar87 {
using datum86::Vec;
using datum86::add; using datum86::sub; using datum86::mul;
using datum86::dot; using datum86::cross; using datum86::norm; using datum86::finite;
struct Result { Vec pivot,u,v,n,translation; std::array<double,9> rotation{}; };
struct Schedule { double shortestAngleDegrees=0; int intervals=0; };
inline bool schedule(double du,double dv,double degrees,Schedule* out,std::string* error=nullptr){
    const auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!out||!std::isfinite(du)||!std::isfinite(dv)||!std::isfinite(degrees)||std::abs(degrees)>3600)return fail("Invalid planar motion inputs.");
    const double angle=std::remainder(degrees,360.0);
    const double needed=std::ceil(std::max(std::hypot(du,dv)/5.0,std::abs(angle)/15.0));
    if(!std::isfinite(needed)||needed>32)return fail("Planar motion exceeds the 32-interval sample budget; divide the movement into smaller reviewed placements.");
    *out={angle,int(needed)};if(error)error->clear();return true;
}
// Upper bound on travel of any point from one sampled endpoint.  A box
// encloses the initial solid; its farthest corner bounds pivot radius.
// Used only for separated swept envelopes, not a contact constraint proof.
inline double intervalTravelBound(Vec low,Vec high,Vec pivot,double du,double dv,double degrees,int intervals){
    if(!finite(low)||!finite(high)||!finite(pivot)||!std::isfinite(du)||!std::isfinite(dv)||!std::isfinite(degrees)||intervals<1||intervals>32||low.x>high.x||low.y>high.y||low.z>high.z)return std::numeric_limits<double>::infinity();
    const double radius=norm({std::max(std::abs(low.x-pivot.x),std::abs(high.x-pivot.x)),std::max(std::abs(low.y-pivot.y),std::abs(high.y-pivot.y)),std::max(std::abs(low.z-pivot.z),std::abs(high.z-pivot.z))});
    const double travel=(std::hypot(du,dv)+radius*std::abs(std::remainder(degrees,360.0))*std::acos(-1.)/180.)/intervals;
    return travel+1e-6+1e-12*(radius+travel+norm(pivot));
}
inline Vec asVec(joint71::Vec v){return {v[0],v[1],v[2]};}
inline Vec rotate(const Result& p,Vec v){const auto& r=p.rotation;return {r[0]*v.x+r[1]*v.y+r[2]*v.z,r[3]*v.x+r[4]*v.y+r[5]*v.z,r[6]*v.x+r[7]*v.y+r[8]*v.z};}
inline Vec apply(const Result& p,Vec v){return add(rotate(p,v),p.translation);}
inline bool build(const witness74::Plane& parent,const witness74::Plane& child,Vec childOrigin,Vec reference,double du,double dv,double degrees,Result* out,std::string* error=nullptr){
    const auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!out||!witness74::coplanar(parent,child)||!witness74::coplanar(child,parent))return fail("Require two mutually coplanar analytic face witnesses.");
    if(!finite(childOrigin)||!finite(reference)||!std::isfinite(du)||!std::isfinite(dv)||!std::isfinite(degrees)||std::abs(du)>1e5||std::abs(dv)>1e5||std::abs(degrees)>3600)return fail("Invalid planar displacement or reference direction.");
    Result r; const auto p=asVec(parent.point),n0=asVec(parent.normal);r.n=mul(n0,1/norm(n0));
    // Explicit world direction projected into the plane. Reject ambiguous axis
    // input rather than silently swapping the user's requested U direction.
    const double rn=norm(reference);if(rn<1e-9)return fail("Reference direction is zero.");
    const auto ref=mul(reference,1/rn);r.u=sub(ref,mul(r.n,dot(ref,r.n)));
    if(norm(r.u)<1e-6)return fail("Reference direction is parallel to plane normal.");
    r.u=mul(r.u,1/norm(r.u));r.v=cross(r.n,r.u);
    r.pivot=sub(childOrigin,mul(r.n,dot(sub(childOrigin,p),r.n)));
    const auto [x,y,z]=r.n;const double angle=std::remainder(degrees,360.0)*std::acos(-1.)/180.0,c=std::cos(angle),s=std::sin(angle),k=1-c;
    r.rotation={c+x*x*k,x*y*k-z*s,x*z*k+y*s,y*x*k+z*s,c+y*y*k,y*z*k-x*s,z*x*k-y*s,z*y*k+x*s,c+z*z*k};
    r.translation=add(sub(r.pivot,rotate(r,r.pivot)),add(mul(r.u,du),mul(r.v,dv)));
    joint_frame::Euler e;
    if(!finite(r.pivot)||!finite(r.translation)||!joint_frame::toEuler(r.rotation,&e))return fail("Planar pose cannot be represented by a proper rigid transform.");
    // Verify the signed normal and the transformed child witness, not just the
    // authored movement. Large, nearly coplanar frames fail conservatively.
    const auto cp=apply(r,asVec(child.point)),cn=rotate(r,asVec(child.normal));
    const witness74::Plane moved{{cp.x,cp.y,cp.z},{cn.x,cn.y,cn.z}};
    if(!witness74::coplanar(parent,moved)||!witness74::coplanar(moved,parent))return fail("Transformed plane exceeds coplanarity tolerance.");
    *out=r;if(error)error->clear();return true;
}
}
