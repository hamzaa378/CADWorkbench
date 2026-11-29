#pragma once
#include <array>
#include <vector>
#include <cmath>
namespace cad::trajectory74 {
// t, world XYZ (mm), world RPY offsets (deg). Home is implicitly t=0.
using Waypoint=std::array<double,7>;
inline bool valid(const std::vector<Waypoint>& points,int samples){
    if(points.empty()||points.size()>6||samples<9||samples>17)return false;
    double prior=0;
    for(const auto& p:points){for(double v:p)if(!std::isfinite(v))return false;
        if(p[0]-prior<0.001||p[0]>3600)return false;
        for(int i=1;i<=3;++i)if(std::abs(p[i])>2000)return false;
        for(int i=4;i<=6;++i)if(std::abs(p[i])>180)return false;
        prior=p[0];
    }return true;
}
}
