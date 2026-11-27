#pragma once
// Sprint 24: independent, deterministic read-only continuous clearance review
// for RIGID PIECEWISE-LINEAR TRANSLATIONS ONLY. True OCCT distances are supplied
// by the native adapter. Exact translation speed gives a certified Lipschitz
// bound for distance at every time, including hidden intermediate contact.
// Does not validate articulated rotation, deformation, shape changes or
// manufacturing acceptance. Invalid geometry callbacks never mutate output.
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <numeric>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cad::transfer {
struct Keyframe {
    double seconds=0;
    std::array<double,3> translationMm{};
};
struct BodyPath {
    std::string id;
    std::vector<Keyframe> poses;
    // Independent upper bound on translation-position uncertainty (mm).
    double positionalUncertaintyMm=0;
};
struct Options {
    double requiredClearanceMm=0;
    int maxEvaluationsPerPair=256;
    double minimumRefinementSeconds=1e-4;
};
enum class Verdict { CertifiedClear, ObservedConflict, ReviewRequired };
struct PairReport {
    std::string first,second;
    Verdict verdict=Verdict::ReviewRequired;
    double smallestObservedDistanceMm=std::numeric_limits<double>::infinity();
    double lowerBoundMm=std::numeric_limits<double>::infinity();
    double earliestObservedConflictSeconds=-1;
    int geometryEvaluations=0;
    int unresolvedIntervals=0;
    bool observedSolidOverlap=false;
};
struct Report {
    std::vector<PairReport> pairs;
    int totalGeometryEvaluations=0;
    bool allPairsCertifiedClear=false;
    bool hasObservedConflict=false;
    bool reviewRequired=true;
};
// Must return the true OCCT minimum separation and overlap volume (mm^3)
// of the two translated *unchanged* solids. This is a trusted geometry
// callback, not a statistical confidence score or signed approval.
using ExactPairMeasurement=std::function<bool(
    const std::string&,const std::string&,
    const std::array<double,3>&,const std::array<double,3>&,
    double,double*,double*,std::string*)>;
namespace detail {
inline bool finite(double x){return std::isfinite(x);}
inline bool coordinates(const std::array<double,3>& v){
    return std::all_of(v.begin(),v.end(),[](double d){return finite(d)&&std::abs(d)<=1e8;});
}
inline double norm(const std::array<double,3>& x){return std::hypot(x[0],x[1],x[2]);}
inline std::array<double,3> minus(const std::array<double,3>& a,const std::array<double,3>& b){
    return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};
}
inline bool valid(const BodyPath& path){
    if(path.id.empty()||path.id.size()>128||path.poses.size()<2||path.poses.size()>64||
       !finite(path.positionalUncertaintyMm)||path.positionalUncertaintyMm<0||
       path.positionalUncertaintyMm>1e6)return false;
    for(std::size_t i=0;i<path.poses.size();++i){
        const auto& p=path.poses[i];
        if(!finite(p.seconds)||p.seconds<0||p.seconds>3600||!coordinates(p.translationMm)||
           (i&&p.seconds<=path.poses[i-1].seconds))return false;
    }
    return true;
}
inline std::array<double,3> poseAt(const BodyPath& path,double t){
    const auto end=std::lower_bound(path.poses.begin(),path.poses.end(),t,
        [](const Keyframe& x,double value){return x.seconds<value;});
    if(end==path.poses.begin())return end->translationMm;
    if(end==path.poses.end())return path.poses.back().translationMm;
    if(end->seconds==t)return end->translationMm;
    const auto& before=*(end-1);
    const double f=(t-before.seconds)/(end->seconds-before.seconds);
    std::array<double,3> out{};
    for(int c=0;c<3;++c)out[c]=before.translationMm[c]+f*(end->translationMm[c]-before.translationMm[c]);
    return out;
}
inline double relativeSpeed(const BodyPath& a,const BodyPath& b,double t0,double t1){
    const auto a0=poseAt(a,t0),a1=poseAt(a,t1),b0=poseAt(b,t0),b1=poseAt(b,t1);
    const auto d0=minus(a0,b0),d1=minus(a1,b1);
    return norm(minus(d1,d0))/(t1-t0);
}
struct Measurement {double distance=0,overlap=0;};
inline double lowerBound(double d0,double d1,double v,double duration){
    // Distance between rigid translated solids is Lipschitz in the relative
    // translation vector. The two cones give a valid lower envelope.
    return std::max(0.0,(d0+d1-v*duration)*0.5);
}
} // namespace detail

inline bool reviewRigidTransfer(const std::vector<BodyPath>& paths,const Options& options,
       const ExactPairMeasurement& measure,Report* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||!measure||paths.size()<2||paths.size()>12||
       !detail::finite(options.requiredClearanceMm)||options.requiredClearanceMm<0||
       options.requiredClearanceMm>1e6||options.maxEvaluationsPerPair<2||
       options.maxEvaluationsPerPair>1024||
       !detail::finite(options.minimumRefinementSeconds)||
       options.minimumRefinementSeconds<=0||options.minimumRefinementSeconds>3600)
        return fail("Invalid rigid transfer options, paths, or geometry evaluator.");
    std::set<std::string> ids;
    for(const auto& path:paths){
        if(!detail::valid(path)||!ids.insert(path.id).second)
            return fail("Invalid or duplicate rigid transfer body/path.");
        if(path.poses.front().seconds!=paths.front().poses.front().seconds||
           path.poses.back().seconds!=paths.front().poses.back().seconds)
            return fail("All rigid transfer paths must share exact start/end timestamps.");
    }
    Report staged;
    staged.allPairsCertifiedClear=true;
    staged.reviewRequired=false;
    for(std::size_t ai=0;ai<paths.size();++ai){
        for(std::size_t bi=ai+1;bi<paths.size();++bi){
            const auto& a=paths[ai];const auto& b=paths[bi];
            const double threshold=options.requiredClearanceMm+
                  a.positionalUncertaintyMm+b.positionalUncertaintyMm;
            std::set<double> knots;
            for(const auto& p:a.poses)knots.insert(p.seconds);
            for(const auto& p:b.poses)knots.insert(p.seconds);
            if(knots.size()>static_cast<std::size_t>(options.maxEvaluationsPerPair))
                return fail("Too many mandatory transfer keyframes for geometry evaluation budget.");
            std::map<double,detail::Measurement> observations;
            PairReport pair;pair.first=a.id;pair.second=b.id;
            const auto eval=[&](double t)->bool{
                if(observations.contains(t))return true;
                if(observations.size()>=static_cast<std::size_t>(options.maxEvaluationsPerPair))return false;
                double distance=0,overlap=0;std::string why;
                if(!measure(a.id,b.id,detail::poseAt(a,t),detail::poseAt(b,t),t,
                            &distance,&overlap,&why)){
                    if(error)*error="Exact geometry evaluation failed for "+a.id+"/"+b.id+": "+why;
                    return false;
                }
                if(!detail::finite(distance)||!detail::finite(overlap)||distance<0||overlap<0||
                   distance>1e12||overlap>1e18||(overlap>1e-6&&distance>1e-5)){
                    if(error)*error="Exact geometry callback returned contradictory/invalid measurements.";
                    return false;
                }
                observations.emplace(t,detail::Measurement{distance,overlap});
                pair.smallestObservedDistanceMm=std::min(pair.smallestObservedDistanceMm,distance);
                pair.observedSolidOverlap|=overlap>1e-6;
                if(distance<=threshold+1e-8||overlap>1e-6){
                    if(pair.earliestObservedConflictSeconds<0||t<pair.earliestObservedConflictSeconds)
                        pair.earliestObservedConflictSeconds=t;
                }
                return true;
            };
            for(const double t:knots)if(!eval(t))
                return fail(error&&!error->empty()?*error:"Missing mandatory geometry observation.");
            // Refine only intervals that are not yet certified above the
            // required clearance. Ties are deterministic by earliest time.
            while(observations.size()<static_cast<std::size_t>(options.maxEvaluationsPerPair)&&
                  pair.earliestObservedConflictSeconds<0){
                double targetA=0,targetB=0,largest=0;
                bool found=false;
                for(auto it=observations.begin();it!=observations.end();++it){
                    const auto next=std::next(it);if(next==observations.end())break;
                    const double width=next->first-it->first;
                    if(width<=options.minimumRefinementSeconds)continue;
                    const double mid=std::midpoint(it->first,next->first);
                    if(mid<=it->first||mid>=next->first)continue;
                    const double speed=detail::relativeSpeed(a,b,it->first,next->first);
                    const double bound=detail::lowerBound(it->second.distance,next->second.distance,speed,width);
                    if(bound>threshold+1e-8)continue;
                    if(!found||width>largest){found=true;largest=width;targetA=it->first;targetB=next->first;}
                }
                if(!found)break;
                if(!eval(std::midpoint(targetA,targetB)))
                    return fail(error&&!error->empty()?*error:"Refined geometry observation failed.");
            }
            pair.geometryEvaluations=static_cast<int>(observations.size());
            if(pair.earliestObservedConflictSeconds>=0)pair.verdict=Verdict::ObservedConflict;
            for(auto it=observations.begin();it!=observations.end();++it){
                const auto next=std::next(it);if(next==observations.end())break;
                const double speed=detail::relativeSpeed(a,b,it->first,next->first);
                const double width=next->first-it->first;
                if(!detail::finite(speed)||speed>1e12||
                   std::abs(next->second.distance-it->second.distance)>speed*width+1e-6)
                    return fail("Observed CAD distances contradict the rigid-transfer motion envelope.");
                const double bound=detail::lowerBound(it->second.distance,next->second.distance,speed,width);
                pair.lowerBoundMm=std::min(pair.lowerBoundMm,bound-
                    a.positionalUncertaintyMm-b.positionalUncertaintyMm);
                if(bound<=threshold+1e-8)++pair.unresolvedIntervals;
            }
            if(pair.verdict!=Verdict::ObservedConflict)
                pair.verdict=pair.unresolvedIntervals==0?Verdict::CertifiedClear:Verdict::ReviewRequired;
            staged.totalGeometryEvaluations+=pair.geometryEvaluations;
            staged.allPairsCertifiedClear&=pair.verdict==Verdict::CertifiedClear;
            staged.hasObservedConflict|=pair.verdict==Verdict::ObservedConflict;
            staged.reviewRequired|=pair.verdict==Verdict::ReviewRequired;
            staged.pairs.push_back(std::move(pair));
        }
    }
    *output=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::transfer
