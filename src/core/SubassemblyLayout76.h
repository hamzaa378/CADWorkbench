#pragma once
#include "PatternLayout72.h"
#include <vector>
namespace cad::subassembly76 {
using pattern72::Vec;using pattern72::Placement;
// Legacy three-coordinate translation; seven-coordinate circular layout.
inline bool valid(int count,const std::vector<double>& step){
    if(count<2||count>8)return false;
    if(step.size()==3){for(double v:step)if(!std::isfinite(v)||std::abs(v)*(count-1)>100000)return false;return std::hypot(step[0],step[1],step[2])>1e-6;}
    if(step.size()!=7)return false;Vec axis;
    return pattern72::validCircular(count,{step[0],step[1],step[2]},step[3])&&pattern72::axisDirection({step[4],step[5],step[6]},&axis);
}
inline bool pose(int count,const std::vector<double>& step,int ordinal,Placement original,Placement* result){
    if(!valid(count,step)||ordinal<0||ordinal>=count)return false;
    if(step.size()==3)return pattern72::placement(original,{step[0],step[1],step[2]},0.,ordinal,result);
    return pattern72::arbitraryPlacement(original,{step[0],step[1],step[2]},{step[4],step[5],step[6]},step[3],ordinal,result);
}
}
