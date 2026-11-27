#pragma once
// Sprint 21: multi-body continuous AABB broad-phase, not sampled-only motion
// and NOT an exact OCCT narrow-phase / rotational CCD certification.
// Imported intervals must be in a common world coordinate frame. Pose boxes
// must represent translation-only with unchanged extents across each segment.
#include "MotionSweptClearance.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::proximity {
struct TrajectoryUncertainty {std::string bodyId;double maximumPositionDeviationMm=0;};
struct TrajectoryPairRisk {
    std::string first,second;
    double minimumConservativeGapMm=0;
    double timeAtClosestSeconds=0;
    double earliestClearanceBreachSeconds=0;
    double earliestAabbContactSeconds=0;
    bool belowRequiredClearance=false;
    bool possibleAabbContact=false;
};
struct AssemblyTrajectoryRisk {
    std::vector<TrajectoryPairRisk> pairs;
    double startSeconds=0,endSeconds=0,requiredClearanceMm=0;
    std::size_t clearanceBreaches=0,possibleContactPairs=0;
    bool allPairsHaveRequiredBroadPhaseSeparation=false;
};
namespace detail {
inline bool motionBox(const Bounds& b){return supported(b);}
inline Bounds widen(const Bounds& b,double radius){
    return {b.x0-radius,b.y0-radius,b.z0-radius,b.x1+radius,b.y1+radius,b.z1+radius};
}
inline double gap(const Bounds& a,const Bounds& b){
    const double x=std::max({0.,b.x0-a.x1,a.x0-b.x1});
    const double y=std::max({0.,b.y0-a.y1,a.y0-b.y1});
    const double z=std::max({0.,b.z0-a.z1,a.z0-b.z1});
    return std::hypot(x,y,z);
}
inline bool breachAt(const Bounds& a0,const Bounds& a1,const Bounds& b0,const Bounds& b1,
    double t,double clearance){
    auto move=[&](const Bounds& s,const Bounds& e){
        const double x=t*(e.x0-s.x0),y=t*(e.y0-s.y0),z=t*(e.z0-s.z0);
        return Bounds{s.x0+x,s.y0+y,s.z0+z,s.x1+x,s.y1+y,s.z1+z};
    };
    return gap(move(a0,a1),move(b0,b1))<=clearance;
}
}
// Returns an analysis with precise continuous first-contact intervals for
// AABBs and a conservative distance-based clearance breach estimate. AABB
// overlap is a possible (not certain) solid collision. Rotations, deformation
// or non-linear motion between keyframes must be rejected by the caller.
inline bool assessAssemblyTrajectoryRisk(
    const std::vector<MotionPose>& timeline,
    const std::vector<TrajectoryUncertainty>& uncertainties,
    double requiredClearanceMm,
    const std::vector<std::pair<std::string,std::string>>& excludedPairs,
    AssemblyTrajectoryRisk* out,std::string* error=nullptr){
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!out||timeline.size()<2||timeline.size()>256||
       !std::isfinite(requiredClearanceMm)||requiredClearanceMm<0||requiredClearanceMm>1e6)
        return fail("Trajectory requires 2-256 increasing poses and valid clearance.");
    std::vector<std::map<std::string,Bounds>> frames;
    frames.reserve(timeline.size());
    std::set<std::string> canonical;
    double last=-1;
    for(const auto& frame:timeline){
        if(!std::isfinite(frame.timeSeconds)||frame.timeSeconds<0||frame.timeSeconds<=last||
           frame.bodies.size()<2||frame.bodies.size()>24)
            return fail("Motion timestamps must increase and contain 2-24 bodies.");
        last=frame.timeSeconds;
        std::map<std::string,Bounds> bodies;
        for(const auto& b:frame.bodies){
            if(b.bodyId.empty()||b.bodyId.size()>128||!detail::motionBox(b.bounds)||
               !bodies.emplace(b.bodyId,b.bounds).second)
                return fail("Invalid or duplicate body in motion frame.");
        }
        std::set<std::string> ids;
        for(const auto& [id,b]:bodies)ids.insert(id);
        if(frames.empty())canonical=ids;
        else if(ids!=canonical)return fail("Every motion frame must contain the same body IDs.");
        frames.push_back(std::move(bodies));
    }
    std::map<std::string,double> deviation;
    if(uncertainties.size()!=canonical.size())
        return fail("Provide a positional uncertainty for every moving body.");
    for(const auto& u:uncertainties){
        if(!canonical.contains(u.bodyId)||!std::isfinite(u.maximumPositionDeviationMm)||
           u.maximumPositionDeviationMm<0||u.maximumPositionDeviationMm>1e6||
           !deviation.emplace(u.bodyId,u.maximumPositionDeviationMm).second)
            return fail("Malformed or duplicate positional uncertainty.");
    }
    std::set<std::pair<std::string,std::string>> excluded;
    for(auto p:excludedPairs){
        if(p.first==p.second||!canonical.contains(p.first)||!canonical.contains(p.second))
            return fail("Excluded contact pair must contain two known, distinct bodies.");
        if(p.first>p.second)std::swap(p.first,p.second);
        if(!excluded.insert(p).second)return fail("Duplicate excluded motion pair.");
    }
    // Reject non-translating extents: avoids pretending rotational AABB
    // snapshots are exact continuous motion evidence.
    for(std::size_t i=1;i<frames.size();++i)
        for(const auto& [id,box]:frames[i])
            if(!detail::constantExtent(box,frames[i-1].at(id)))
                return fail("Changing box extents: only piecewise translation is supported.");
    AssemblyTrajectoryRisk result;
    result.startSeconds=timeline.front().timeSeconds;
    result.endSeconds=timeline.back().timeSeconds;
    result.requiredClearanceMm=requiredClearanceMm;
    for(auto a=canonical.begin();a!=canonical.end();++a){
        for(auto b=std::next(a);b!=canonical.end();++b){
            if(excluded.contains({*a,*b}))continue;
            TrajectoryPairRisk pair;
            pair.first=*a;pair.second=*b;
            pair.minimumConservativeGapMm=1e30;
            pair.earliestAabbContactSeconds=-1;
            pair.earliestClearanceBreachSeconds=-1;
            for(std::size_t i=1;i<frames.size();++i){
                const double t0=timeline[i-1].timeSeconds,t1=timeline[i].timeSeconds;
                const auto a0=detail::widen(frames[i-1].at(*a),deviation.at(*a));
                const auto a1=detail::widen(frames[i].at(*a),deviation.at(*a));
                const auto b0=detail::widen(frames[i-1].at(*b),deviation.at(*b));
                const auto b1=detail::widen(frames[i].at(*b),deviation.at(*b));
                LinearSweepResult segment;std::string cause;
                if(!analyzeLinearBoxSweep(a0,a1,b0,b1,requiredClearanceMm,&segment,&cause))
                    return fail("Continuous motion sweep rejected a segment.");
                if(segment.minimumGapMm<pair.minimumConservativeGapMm){
                    pair.minimumConservativeGapMm=segment.minimumGapMm;
                    pair.timeAtClosestSeconds=t0+(t1-t0)*segment.fractionAtMinimum;
                }
                if(segment.everAabbContact){
                    pair.possibleAabbContact=true;
                    if(pair.earliestAabbContactSeconds<0)
                        pair.earliestAabbContactSeconds=t0+(t1-t0)*segment.firstContactFraction;
                }
                if(segment.belowSpecifiedClearance||
                   segment.minimumGapMm<=requiredClearanceMm){
                    pair.belowRequiredClearance=true;
                    if(pair.earliestClearanceBreachSeconds<0){
                        // First point on the decreasing convex-gap interval
                        // that crosses the clearance limit. Bisection is
                        // conservative to the chosen numeric tolerance.
                        if(detail::breachAt(a0,a1,b0,b1,0,requiredClearanceMm))
                            pair.earliestClearanceBreachSeconds=t0;
                        else{
                            double l=0,r=segment.fractionAtMinimum;
                            // Convex minimum from sweep may shift numerically.
                            if(!detail::breachAt(a0,a1,b0,b1,r,requiredClearanceMm)){
                                r=std::min(1.,r+1e-7);
                            }
                            for(int k=0;k<72;++k){
                                const double m=(l+r)*0.5;
                                if(detail::breachAt(a0,a1,b0,b1,m,requiredClearanceMm))r=m;
                                else l=m;
                            }
                            pair.earliestClearanceBreachSeconds=t0+(t1-t0)*r;
                        }
                    }
                }
            }
            if(pair.belowRequiredClearance)++result.clearanceBreaches;
            if(pair.possibleAabbContact)++result.possibleContactPairs;
            result.pairs.push_back(std::move(pair));
        }
    }
    if(result.pairs.empty())return fail("No motion pairs remain after exclusions.");
    result.allPairsHaveRequiredBroadPhaseSeparation=result.clearanceBreaches==0;
    *out=std::move(result);
    if(error)error->clear();
    return true;
}
} // namespace cad::proximity
