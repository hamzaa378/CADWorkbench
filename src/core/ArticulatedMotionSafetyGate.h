#pragma once
// Sprint 22: provably conservative *broad-phase* motion review for articulated
// assemblies. Rotations are bounded by authored joint speed/reach envelopes;
// a POSSIBLE_CONTACT result is NOT an exact collision. Every time interval is
// covered continuously using Lipschitz bounds rather than point sampling.
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace cad::proximity {
enum class DriveKind { Revolute, Prismatic };
struct JointSpeedBound {
    std::string id;
    DriveKind kind=DriveKind::Revolute;
    double maximumSpeedPerSecond=0; // rad/s for revolute; mm/s for prismatic
    double maximumReachMm=0;        // bound on distance to joint axis for ALL points
};
struct ArticulatedBodyBound {
    std::string id;
    std::array<double,3> centerStartMm{},centerEndMm{};
    double boundingRadiusMm=0;     // radius about center for every intermediate pose
    double maximumCenterDeviationMm=0;
    double maximumRootSpeedMmPerS=0;
    std::vector<std::string> influencingJointIds;
};
struct ArticulatedInterval {
    double beginSeconds=0,endSeconds=0;
    std::vector<ArticulatedBodyBound> bodies;
};
struct ArticulatedPairFinding {
    std::string first,second;
    double conservativeGapLowerBoundMm=0;
    double sourceEndpointGapMm=0,destinationEndpointGapMm=0;
    double beginSeconds=0,endSeconds=0;
    bool requiresExactNarrowPhase=true;
};
struct ArticulatedMotionSafetyReport {
    bool broadPhaseClear=false;
    double requiredClearanceMm=0;
    std::size_t reviewedPairs=0,flaggedPairs=0;
    std::vector<ArticulatedPairFinding> findings;
};
namespace articulated_detail {
inline bool valid(double a){return std::isfinite(a)&&a>=0&&a<=1e9;}
inline bool coordinates(const std::array<double,3>& v){
    return std::all_of(v.begin(),v.end(),[](double a){return std::isfinite(a)&&std::abs(a)<=1e9;});
}
inline double separation(const std::array<double,3>& a,const std::array<double,3>& b){
    return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
}
}
// If a moving body is driven by a joint, its reach must bound the distance
// between ALL of its solid points and that joint axis throughout the interval.
// Consumers must obtain these limits from controlled joint definitions, not
// infer them from only two endpoint poses. Invalid or missing envelopes fail.
inline bool assessArticulatedMotionSafety(
    const std::vector<ArticulatedInterval>& segments,
    const std::vector<JointSpeedBound>& jointBounds,
    double clearanceMm,ArticulatedMotionSafetyReport* result,
    std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!result||segments.empty()||segments.size()>512||
       !articulated_detail::valid(clearanceMm))
        return fail("Require 1-512 intervals and a valid clearance requirement.");
    std::map<std::string,JointSpeedBound> catalog;
    for(const auto& j:jointBounds){
        if(j.id.empty()||j.id.size()>128||!articulated_detail::valid(j.maximumSpeedPerSecond)||
           !articulated_detail::valid(j.maximumReachMm)||
           !catalog.emplace(j.id,j).second)
            return fail("Invalid, duplicate or excessive joint drive speed/reach limit.");
        if(j.kind==DriveKind::Revolute&&j.maximumReachMm==0&&j.maximumSpeedPerSecond>0)
            return fail("Revolute drive requires explicit nonzero joint reach.");
    }
    ArticulatedMotionSafetyReport staged;
    staged.requiredClearanceMm=clearanceMm;
    std::set<std::string> firstIds;
    double lastEnd=-1;
    for(const auto& seg:segments){
        const double dt=seg.endSeconds-seg.beginSeconds;
        if(!std::isfinite(seg.beginSeconds)||!std::isfinite(seg.endSeconds)||
           seg.beginSeconds<0||dt<=0||dt>1e8||
           (lastEnd>=0&&std::abs(seg.beginSeconds-lastEnd)>1e-8)||
           seg.bodies.size()<2||seg.bodies.size()>32)
            return fail("Motion intervals must be continuous and contain 2-32 bodies.");
        lastEnd=seg.endSeconds;
        std::map<std::string,const ArticulatedBodyBound*> bodies;
        std::map<std::string,double> speeds;
        for(const auto& b:seg.bodies){
            if(b.id.empty()||b.id.size()>128||
               !articulated_detail::coordinates(b.centerStartMm)||
               !articulated_detail::coordinates(b.centerEndMm)||
               !articulated_detail::valid(b.boundingRadiusMm)||
               !articulated_detail::valid(b.maximumCenterDeviationMm)||
               !articulated_detail::valid(b.maximumRootSpeedMmPerS)||
               !bodies.emplace(b.id,&b).second)
                return fail("Missing, invalid or duplicated articulated body envelope.");
            std::set<std::string> used;
            double maxSpeed=b.maximumRootSpeedMmPerS;
            for(const auto& jointId:b.influencingJointIds){
                const auto it=catalog.find(jointId);
                if(it==catalog.end()||!used.insert(jointId).second)
                    return fail("Unknown or duplicate joint influence on a body.");
                const auto& joint=it->second;
                const double contribution=joint.kind==DriveKind::Revolute?
                    joint.maximumSpeedPerSecond*joint.maximumReachMm:
                    joint.maximumSpeedPerSecond;
                maxSpeed+=contribution;
            }
            if(!std::isfinite(maxSpeed)||maxSpeed>1e12)
                return fail("Body motion bound overflow.");
            if(articulated_detail::separation(b.centerStartMm,b.centerEndMm)>maxSpeed*dt+1e-7)
                return fail("Endpoint travel exceeds the declared joint/root speed limit.");
            speeds.emplace(b.id,maxSpeed);
        }
        std::set<std::string> ids;
        for(const auto& [id,_]:bodies)ids.insert(id);
        if(firstIds.empty())firstIds=ids;
        else if(firstIds!=ids)return fail("Body identity changed during articulated motion.");
        for(auto i=bodies.begin();i!=bodies.end();++i){
            for(auto j=std::next(i);j!=bodies.end();++j){
                const auto& a=*i->second;const auto& b=*j->second;
                const double envelope=a.boundingRadiusMm+b.boundingRadiusMm+
                    a.maximumCenterDeviationMm+b.maximumCenterDeviationMm;
                const double d0=articulated_detail::separation(a.centerStartMm,b.centerStartMm)-envelope;
                const double d1=articulated_detail::separation(a.centerEndMm,b.centerEndMm)-envelope;
                const double maxRelativeSpeed=speeds.at(a.id)+speeds.at(b.id);
                // d(t) is Lipschitz-L, hence the minimum is >= the
                // intersection of endpoint lower cones. This bound remains
                // valid for curved joint paths and hidden intermediate turns.
                if(std::abs(d1-d0)>maxRelativeSpeed*dt+1e-6)
                    return fail("Endpoint separation violates an authored motion bound.");
                const double lower=std::max({-envelope,
                    (d0+d1-maxRelativeSpeed*dt)*0.5,
                    std::min(d0,d1)-maxRelativeSpeed*dt*0.5});
                const bool suspect=lower<=clearanceMm;
                staged.findings.push_back({a.id,b.id,lower,d0,d1,
                    seg.beginSeconds,seg.endSeconds,suspect});
                ++staged.reviewedPairs;
                if(suspect)++staged.flaggedPairs;
            }
        }
    }
    staged.broadPhaseClear=staged.flaggedPairs==0;
    *result=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::proximity
