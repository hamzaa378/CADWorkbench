#pragma once
#include "CylinderJointAnchor71.h"
#include <vector>
namespace cad::anchor75 {
using joint71::Cylinder;using joint71::Vec;
struct Frame {Vec origin{},direction{};bool axisChanged=false;};
// Analytically equivalent coaxial segments are interchangeable for an infinite
// axis witness. Different radii are ambiguous unless the unchanged saved radius is present.
inline bool uniqueSameAxis(const Cylinder& prior,const std::vector<Cylinder>& candidates,Cylinder* out){
    if(!out||!joint71::valid(prior)||candidates.size()>4096)return false;
    std::vector<const Cylinder*> same,exact;
    for(const auto& c:candidates){if(!joint71::valid(c))return false;if(!joint71::coaxial(prior,c)||!joint71::coaxial(c,prior))continue;
        same.push_back(&c);if(joint71::matches(prior,c)&&joint71::matches(c,prior))exact.push_back(&c);}
    const auto& group=exact.empty()?same:exact;if(group.empty())return false;
    // Tolerances are not transitive. Reject a chain of nearly equal radii/axes
    // rather than allowing the first traversal candidate to decide ambiguity.
    for(size_t i=0;i<group.size();++i)for(size_t j=i+1;j<group.size();++j)
        if(!joint71::matches(*group[i],*group[j])||!joint71::matches(*group[j],*group[i]))return false;
    const auto best=std::min_element(group.begin(),group.end(),[&](const Cylinder* a,const Cylinder* b){
        const double da=std::abs(a->radius-prior.radius),db=std::abs(b->radius-prior.radius);if(da!=db)return da<db;
        if(a->radius!=b->radius)return a->radius<b->radius;if(a->point!=b->point)return a->point<b->point;return a->axis<b->axis;});
    *out=**best;return true;
}
inline bool rebind(const Cylinder& prior,const Cylinder& parent,const Cylinder& child,bool zeroPose,Frame* out){
    if(!out||!joint71::valid(prior)||!joint71::coaxial(parent,child)||!joint71::coaxial(child,parent))return false;
    const bool changed=!joint71::coaxial(prior,parent)||!joint71::coaxial(parent,prior)||!joint71::coaxial(prior,child)||!joint71::coaxial(child,prior);
    if(changed&&!zeroPose)return false;
    auto direction=parent.axis;if(joint71::dot(direction,prior.axis)<0)for(auto& x:direction)x=-x;
    const auto origin=changed?joint71::project(prior.point,parent):prior.point;
    if(!joint71::finite(origin))return false;*out={origin,changed?direction:prior.axis,changed};return true;
}
}
