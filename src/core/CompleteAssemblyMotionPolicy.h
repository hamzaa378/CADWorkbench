#pragma once
// Sprint 26: complete unordered pair construction for a saved assembly.
// A subset of collision pairs must not masquerade as a full assembly review.
#include "ArticulatedPathNarrowPhase.h"
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::complete_motion {
struct BodyEnvelope {
    std::string bodyId,geometryToken;
    double certifiedAbsoluteSurfaceSpeedMmPerSecond=0;
    double maximumPositionErrorMm=0;
};
inline bool generateAllPairs(const std::vector<BodyEnvelope>& bodies,
         std::vector<articulated_review::Pair>* result,std::string* error=nullptr){
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!result||bodies.size()<2||bodies.size()>32)
        return fail("Complete motion review requires two to 32 bodies.");
    std::set<std::string> seen;
    for(const auto& b:bodies){
        if(b.bodyId.empty()||b.bodyId.size()>128||b.geometryToken.empty()||
           b.geometryToken.size()>256||!seen.insert(b.bodyId).second||
           !std::isfinite(b.certifiedAbsoluteSurfaceSpeedMmPerSecond)||
           b.certifiedAbsoluteSurfaceSpeedMmPerSecond<0||
           b.certifiedAbsoluteSurfaceSpeedMmPerSecond>5e9||
           !std::isfinite(b.maximumPositionErrorMm)||
           b.maximumPositionErrorMm<0||b.maximumPositionErrorMm>5e5)
            return fail("Duplicate, missing or uncertified assembly body envelope.");
    }
    auto ordered=bodies;
    std::sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.bodyId<b.bodyId;});
    std::vector<articulated_review::Pair> staged;
    staged.reserve(ordered.size()*(ordered.size()-1)/2);
    for(std::size_t i=0;i<ordered.size();++i)
        for(std::size_t j=i+1;j<ordered.size();++j){
            const auto& a=ordered[i];const auto& b=ordered[j];
            staged.push_back({a.bodyId,b.bodyId,
                a.certifiedAbsoluteSurfaceSpeedMmPerSecond+
                b.certifiedAbsoluteSurfaceSpeedMmPerSecond,
                a.maximumPositionErrorMm+b.maximumPositionErrorMm});
        }
    *result=std::move(staged);if(error)error->clear();
    return true;
}
} // namespace cad::complete_motion
