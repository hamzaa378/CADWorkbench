#pragma once
#include "CylinderJointAnchor71.h"
#include <vector>
namespace cad::anchor75 {
using joint71::Cylinder;using joint71::Vec;
struct Frame {Vec origin{},direction{};bool axisChanged=false;};
// Analytically equivalent coaxial segments are interchangeable for an infinite
// axis witness. Different radii are ambiguous, so require explicit selection.
inline bool uniqueSameAxis(const Cylinder& prior,const std::vector<Cylinder>& candidates,Cylinder* out){
    if(!out||!joint71::valid(prior)||candidates.size()>4096)return false;
    Cylinder found;bool matched=false;
    for(const auto& c:candidates){if(!joint71::valid(c))return false;if(!joint71::coaxial(prior,c))continue;
        if(matched&&!joint71::matches(found,c))return false;
        if(!matched){found=c;matched=true;}}
    if(!matched)return false;*out=found;return true;
}
inline bool rebind(const Cylinder& prior,const Cylinder& parent,const Cylinder& child,bool zeroPose,Frame* out){
    if(!out||!joint71::valid(prior)||!joint71::coaxial(parent,child))return false;
    const bool changed=!joint71::coaxial(prior,parent);
    if(changed&&!zeroPose)return false;
    auto direction=parent.axis;if(joint71::dot(direction,prior.axis)<0)for(auto& x:direction)x=-x;
    const auto origin=changed?joint71::project(prior.point,parent):prior.point;
    if(!joint71::finite(origin))return false;*out={origin,changed?direction:prior.axis,changed};return true;
}
}
