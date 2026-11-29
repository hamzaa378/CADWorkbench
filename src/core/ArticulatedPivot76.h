#pragma once
#include "ArticulatedAssemblyNetwork.h"
#include <cmath>
namespace cad::pivot76 {
inline mates::Vec3 direction(const mates::Transform& t,mates::Vec3 v){const auto& r=t.rotation;return {r[0]*v.x+r[1]*v.y+r[2]*v.z,r[3]*v.x+r[4]*v.y+r[5]*v.z,r[6]*v.x+r[7]*v.y+r[8]*v.z};}
// Rotation around a point in the parent correction frame (not the world origin).
inline mates::Transform delta(articulated::JointKind kind,mates::Vec3 axis,mates::Vec3 pivot,double q){
    mates::Transform d;
    if(kind==articulated::JointKind::Prismatic)d.translation={axis.x*q,axis.y*q,axis.z*q};
    if(kind==articulated::JointKind::Revolute){
        const auto [x,y,z]=axis;const double c=std::cos(q),s=std::sin(q),v=1-c;
        d.rotation={{c+x*x*v,x*y*v-z*s,x*z*v+y*s,y*x*v+z*s,c+y*y*v,y*z*v-x*s,z*x*v-y*s,z*y*v+x*s,c+z*z*v}};
        const auto p=direction(d,pivot);d.translation={pivot.x-p.x,pivot.y-p.y,pivot.z-p.z};
    }return d;
}
// Preserve the current relative correction at the current joint coordinate
// while changing the pivot/axis. The zero transform is re-derived, not guessed.
inline mates::Transform zeroForCurrent(articulated::JointKind kind,mates::Vec3 axis,mates::Vec3 pivot,double q,const mates::Transform& relative){return mates::multiply(mates::inverseRigid(delta(kind,axis,pivot,q)),relative);}
}
