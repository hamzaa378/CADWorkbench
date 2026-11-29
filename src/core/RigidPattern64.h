#pragma once
#include <array>
#include <vector>
#include <cmath>
namespace cad::pattern64 {
using Point=std::array<double,3>;
struct Placement {double angle=0;Point offset{};};
inline bool valid(const Point& origin,const Point& axis,const std::vector<Placement>& placements){
    if(placements.empty()||placements.size()>32)return false;
    for(double v:origin)if(!std::isfinite(v)||std::abs(v)>1e6)return false;
    for(double v:axis)if(!std::isfinite(v)||std::abs(v)>1e6)return false;
    if(std::hypot(std::hypot(axis[0],axis[1]),axis[2])<1e-8)return false;
    for(const auto& p:placements){if(!std::isfinite(p.angle)||std::abs(p.angle)>360)return false;for(double v:p.offset)if(!std::isfinite(v)||std::abs(v)>1e6)return false;
        if(std::abs(std::remainder(p.angle,360.0))<1e-8&&std::hypot(std::hypot(p.offset[0],p.offset[1]),p.offset[2])<1e-6)return false;}
    return true;
}
}
