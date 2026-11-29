#pragma once
#include <cmath>
#include <vector>
#include <limits>
#include <algorithm>
namespace cad::motion76 {
struct Key {double time=0,coordinate=0;};
struct Track {bool prismatic=false;double axisLength=1;std::vector<Key> keys;};
// Each driven prismatic ancestor contributes its entire speed to a body.
// Summing over ALL tracks bounds each body's speed; twice that sum bounds
// relative speeds for every pair, including descendants and fixed fixtures.
// Reject every rotating track, even if its endpoints happen to coincide.
inline bool relativeSpeed(const std::vector<Track>& tracks,double* result){
    if(!result||tracks.empty()||tracks.size()>500)return false;
    double total=0;
    for(const auto& t:tracks){
        if(!t.prismatic||!std::isfinite(t.axisLength)||std::abs(t.axisLength-1.)>1e-8||t.keys.size()<2||t.keys.size()>200)return false;
        double rate=0;
        for(size_t i=0;i<t.keys.size();++i){const auto& k=t.keys[i];
            if(!std::isfinite(k.time)||k.time<0||k.time>3600||!std::isfinite(k.coordinate)||std::abs(k.coordinate)>1e6)return false;
            if(i){const auto& p=t.keys[i-1];if(k.time<=p.time)return false;const double v=std::abs(k.coordinate-p.coordinate)/(k.time-p.time);if(!std::isfinite(v))return false;rate=std::max(rate,v);}
        }
        total+=rate*std::max(1.,t.axisLength);
        if(!std::isfinite(total)||total>5e11)return false;
    }
    // Small outward rounding allowance for accumulated floating-point error.
    *result=total==0?0:std::nextafter(2.*total*(1.+1e-10),std::numeric_limits<double>::infinity());return true;
}
}
