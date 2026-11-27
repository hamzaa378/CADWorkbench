#pragma once
// Sprint 25: read-only continuous separation review for articulated paths.
// The caller MUST supply independently certified relative speed bounds (mm/s)
// valid on the entire interval, including joint rotations and rigid offsets.
// No geometry is modified. OCCT distance callbacks are provided by the native
// adapter. Endpoints alone NEVER certify intermediate clearance.
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <numeric>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::articulated_review {
struct Pair {
    std::string first,second;
    double maximumRelativeSurfaceSpeedMmPerSecond=0;
    double positionalErrorMm=0;
};
struct Settings {
    std::vector<double> requiredTimesSeconds;
    double requiredClearanceMm=0;
    int maximumEvaluationsPerPair=128;
    double minimumIntervalSeconds=1e-5;
    bool independentlyCertifiedSpeedBounds=false;
};
enum class Verdict { CertifiedClear, ObservedConflict, ReviewRequired };
struct Finding {
    std::string first,second;
    Verdict verdict=Verdict::ReviewRequired;
    double smallestObservedDistanceMm=std::numeric_limits<double>::infinity();
    double conservativeLowerClearanceMm=std::numeric_limits<double>::infinity();
    double earliestObservedConflictSeconds=-1;
    int observations=0,unresolvedIntervals=0;
};
struct Report {std::vector<Finding> findings;bool everyPairClear=false;int totalObservations=0;};
// Callback returns exact nonnegative minimum OCCT distance in mm and actual
// solid intersection volume in mm^3 at a time from the authored joint path.
using ExactDistance=std::function<bool(const std::string&,const std::string&,double,
                                     double*,double*,std::string*)>;
inline bool assessExactArticulatedPath(const std::vector<Pair>& pairs,
        const Settings& settings,const ExactDistance& measure,
        Report* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||!measure||!settings.independentlyCertifiedSpeedBounds||
       pairs.empty()||pairs.size()>496||
       settings.requiredTimesSeconds.size()<2||settings.requiredTimesSeconds.size()>128||
       !std::isfinite(settings.requiredClearanceMm)||settings.requiredClearanceMm<0||
       settings.maximumEvaluationsPerPair<static_cast<int>(settings.requiredTimesSeconds.size())||
       settings.maximumEvaluationsPerPair>4096||
       !std::isfinite(settings.minimumIntervalSeconds)||settings.minimumIntervalSeconds<=0)
        return fail("Articulated review requires bounded inputs, certified speeds and exact geometry callback.");
    double prior=-1;
    for(double t:settings.requiredTimesSeconds){
        if(!std::isfinite(t)||t<0||t>86400||t<=prior)return fail("Invalid motion timeline.");
        prior=t;
    }
    std::set<std::pair<std::string,std::string>> unique;
    for(const auto& p:pairs){
        if(p.first.empty()||p.second.empty()||p.first==p.second||p.first.size()>128||p.second.size()>128||
           !std::isfinite(p.maximumRelativeSurfaceSpeedMmPerSecond)||p.maximumRelativeSurfaceSpeedMmPerSecond<0||
           p.maximumRelativeSurfaceSpeedMmPerSecond>1e10||
           !std::isfinite(p.positionalErrorMm)||p.positionalErrorMm<0||p.positionalErrorMm>1e6||
           !unique.insert(std::minmax(p.first,p.second)).second)
            return fail("Malformed, duplicate or uncertified collision pair.");
    }
    Report staged;
    for(const auto& p:pairs){
        Finding finding;finding.first=p.first;finding.second=p.second;
        const double target=settings.requiredClearanceMm+p.positionalErrorMm;
        struct Sample {double distance,overlap;};
        std::map<double,Sample> observations;
        const auto sample=[&](double t)->bool{
            if(observations.contains(t))return true;
            if(static_cast<int>(observations.size())>=settings.maximumEvaluationsPerPair)
                return fail("Articulated exact evaluation budget exhausted.");
            double distance=-1,volume=-1;std::string reason;
            if(!measure(p.first,p.second,t,&distance,&volume,&reason))
                return fail("Exact articulated geometry evaluation failed: "+reason);
            if(!std::isfinite(distance)||!std::isfinite(volume)||distance<0||volume<0||
               distance>1e12||volume>1e18||(distance>1e-5&&volume>1e-6))
                return fail("Contradictory exact geometry measurements.");
            observations[t]={distance,volume};
            finding.smallestObservedDistanceMm=std::min(finding.smallestObservedDistanceMm,distance);
            if(volume>1e-6||distance<=target+1e-9){
                if(finding.earliestObservedConflictSeconds<0||t<finding.earliestObservedConflictSeconds)
                    finding.earliestObservedConflictSeconds=t;
            }
            return true;
        };
        for(double t:settings.requiredTimesSeconds)if(!sample(t))return false;
        const auto lower=[&](double t1,Sample a,double t2,Sample b){
            // Distance is L-Lipschitz. The sharp lower envelope of two
            // endpoint cones is (da+db-L*dt)/2, clamped by min endpoint.
            const double L=p.maximumRelativeSurfaceSpeedMmPerSecond;
            return std::min({a.distance,b.distance,(a.distance+b.distance-L*(t2-t1))/2.});
        };
        while(finding.earliestObservedConflictSeconds<0&&
              static_cast<int>(observations.size())<settings.maximumEvaluationsPerPair){
            double bestWidth=0,start=0,end=0;
            for(auto it=observations.begin();it!=observations.end();++it){
                auto next=std::next(it);if(next==observations.end())break;
                double w=next->first-it->first;
                if(w<=settings.minimumIntervalSeconds||w<=bestWidth)continue;
                if(lower(it->first,it->second,next->first,next->second)>target+1e-9)continue;
                bestWidth=w;start=it->first;end=next->first;
            }
            if(bestWidth==0)break;
            double mid=std::midpoint(start,end);
            if(mid<=start||mid>=end)break;
            if(!sample(mid))return false;
        }
        for(auto it=observations.begin();it!=observations.end();++it){
            auto next=std::next(it);if(next==observations.end())break;
            const double duration=next->first-it->first;
            const double displacement=std::abs(next->second.distance-it->second.distance);
            const double maximum=p.maximumRelativeSurfaceSpeedMmPerSecond*duration;
            if(displacement>maximum+1e-6)
                return fail("Exact CAD distances contradict the independently certified speed envelope.");
            double minGap=lower(it->first,it->second,next->first,next->second)-p.positionalErrorMm;
            finding.conservativeLowerClearanceMm=std::min(finding.conservativeLowerClearanceMm,minGap);
            if(minGap<=settings.requiredClearanceMm+1e-9)++finding.unresolvedIntervals;
        }
        finding.observations=static_cast<int>(observations.size());
        finding.verdict=finding.earliestObservedConflictSeconds>=0?Verdict::ObservedConflict:
            (finding.unresolvedIntervals==0?Verdict::CertifiedClear:Verdict::ReviewRequired);
        staged.totalObservations+=finding.observations;
        staged.findings.push_back(std::move(finding));
    }
    staged.everyPairClear=std::all_of(staged.findings.begin(),staged.findings.end(),
        [](const auto& f){return f.verdict==Verdict::CertifiedClear;});
    *output=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::articulated_review
