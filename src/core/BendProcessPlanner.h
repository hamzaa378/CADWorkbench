#pragma once
// Sprint 20: minimum-setup bend-operation ordering subject to explicitly
// supplied process precedence, tool approach, angle and grip constraints.
// Optimizes abstract setups only. NO physical collision, punch/die selection,
// springback, press tonnage, back-gauge or press-brake feasibility certification.
#include "SheetMetalBendSequenceAudit.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <vector>
namespace cad::sheet {
struct BendOperationConstraint {
    std::size_t stationNumber=0;                  // 1-based flat-development station
    unsigned allowedApproachMask=3;              // 1=front 2=rear 3=either
    std::vector<std::size_t> requiredBefore;       // 1-based bend station IDs
};
struct BendProcessLimit {
    double minimumGrippableFlangeMm=0;
    double maximumSupportedAngleDegrees=165;
};
struct PlannedBendStep {
    std::size_t stationNumber=0;
    unsigned chosenApproach=0;                    // 1 front, 2 rear
    bool requiresSetupChange=false;
};
struct BendProcessPlan {
    bool feasible=false;
    std::vector<PlannedBendStep> steps;
    std::vector<std::size_t> stationsOutsideToolingLimits;
    std::size_t approachChanges=0;
};
inline bool planBendProcess(const BendSequenceReport& development,
    const std::vector<BendOperationConstraint>& operations,
    const BendProcessLimit& limit,BendProcessPlan* result,
    std::string* error=nullptr){
    const auto fail=[&](const char* msg){if(error)*error=msg;return false;};
    const std::size_t n=development.stations.size();
    if(!result||n==0||n>12||operations.size()!=n||
       development.flatFlanges.size()!=n+1||
       !std::isfinite(limit.minimumGrippableFlangeMm)||limit.minimumGrippableFlangeMm<0||
       !std::isfinite(limit.maximumSupportedAngleDegrees)||
       limit.maximumSupportedAngleDegrees<=0||limit.maximumSupportedAngleDegrees>180)
        return fail("Provide 1-12 developed bends, aligned operations, and finite shop limits.");
    std::map<std::size_t,std::size_t> byStation;
    for(std::size_t i=0;i<n;++i){
        const auto& station=development.stations[i];
        if(station.number!=i+1||!std::isfinite(station.signedDegrees)||
           !std::isfinite(station.flatTangentStartMm)||
           !std::isfinite(station.flatTangentEndMm)||
           !std::isfinite(development.flatFlanges[i].straightLengthMm)||
           !std::isfinite(development.flatFlanges[i+1].straightLengthMm)||
           development.flatFlanges[i].straightLengthMm<=0||
           development.flatFlanges[i+1].straightLengthMm<=0)
            return fail("Malformed flat development station or flange.");
    }
    for(std::size_t i=0;i<n;++i){
        if(operations[i].stationNumber<1||operations[i].stationNumber>n||
           (operations[i].allowedApproachMask&~3U)!=0||
           !byStation.emplace(operations[i].stationNumber,i).second)
            return fail("Bend constraints need unique stations and valid approach masks.");
    }
    std::vector<std::uint32_t> prerequisites(n,0);
    for(std::size_t i=0;i<n;++i){
        for(const auto before:operations[i].requiredBefore){
            if(before==operations[i].stationNumber||!byStation.contains(before)||
               (prerequisites[i]&(1U<<byStation[before])))
                return fail("Bend precedence references self, duplicate, or unknown station.");
            prerequisites[i]|=1U<<byStation[before];
        }
    }
    BendProcessPlan staged;
    for(std::size_t i=0;i<n;++i){
        const auto number=operations[i].stationNumber;
        const auto& station=development.stations[number-1];
        const double left=development.flatFlanges[number-1].straightLengthMm;
        const double right=development.flatFlanges[number].straightLengthMm;
        const bool fit=(operations[i].allowedApproachMask!=0)&&
            std::abs(station.signedDegrees)<=limit.maximumSupportedAngleDegrees&&
            std::max(left,right)>=limit.minimumGrippableFlangeMm;
        if(!fit)staged.stationsOutsideToolingLimits.push_back(number);
    }
    if(!staged.stationsOutsideToolingLimits.empty()){
        *result=std::move(staged);if(error)error->clear();
        return true;
    }
    struct State {int changes=std::numeric_limits<int>::max();
                  std::vector<PlannedBendStep> path;};
    const std::size_t states=std::size_t{1}<<n;
    std::vector<State> dp(states*2);
    for(std::size_t i=0;i<n;++i){
        if(prerequisites[i]!=0)continue;
        for(unsigned orientation=0;orientation<2;++orientation){
            if(!(operations[i].allowedApproachMask&(1U<<orientation)))continue;
            auto& state=dp[(1U<<i)*2+orientation];
            state.changes=0;
            state.path={{operations[i].stationNumber,1U<<orientation,false}};
        }
    }
    for(std::size_t mask=1;mask<states;++mask){
        for(unsigned last=0;last<2;++last){
            const auto& current=dp[mask*2+last];
            if(current.changes==std::numeric_limits<int>::max())continue;
            for(std::size_t i=0;i<n;++i){
                const std::size_t bit=std::size_t{1}<<i;
                if((mask&bit)||(prerequisites[i]&mask)!=prerequisites[i])continue;
                for(unsigned orientation=0;orientation<2;++orientation){
                    if(!(operations[i].allowedApproachMask&(1U<<orientation)))continue;
                    const int changes=current.changes+(last!=orientation?1:0);
                    auto& next=dp[((mask|bit)*2)+orientation];
                    if(changes<next.changes){
                        next.changes=changes;next.path=current.path;
                        next.path.push_back({operations[i].stationNumber,1U<<orientation,last!=orientation});
                    }
                }
            }
        }
    }
    const auto& front=dp[(states-1)*2],&rear=dp[(states-1)*2+1];
    const auto& best=front.changes<=rear.changes?front:rear;
    if(best.changes!=std::numeric_limits<int>::max()){
        staged.feasible=true;
        staged.approachChanges=static_cast<std::size_t>(best.changes);
        staged.steps=best.path;
    }
    *result=std::move(staged);
    if(error)error->clear();
        return true;
}
} // namespace cad::sheet
