#pragma once
// User-supplied shop planning limits, not a manufacturing certificate.
// A development is non-publishable until the CAD application's own OCCT
// folded and flattened geometry passes independent consistency checks.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::sheet30 {
struct Bend {double angleDegrees=0,radiusMm=0,kFactor=0;};
struct Job {std::string id,sourceRevision,flatRevision;
    std::vector<double> straightFlangesMm;std::vector<Bend> bends;
    double thicknessMm=0,widthMm=0,reliefWidthMm=0,reliefDepthMm=0;
    double minimumStraightMm=0,minimumRadiusToThickness=0;};
struct Review {std::map<std::string,double> developedLengthsMm;
    std::vector<std::string> blockers;bool readyForUnissuedReview=false;};
inline bool inspect(const std::vector<Job>& jobs,Review* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||jobs.empty()||jobs.size()>128)return fail("Invalid sheet-metal job count.");
    std::set<std::string> ids;Review next;
    for(const auto& job:jobs){
        if(job.id.empty()||!ids.insert(job.id).second||job.sourceRevision.empty()||
           job.flatRevision.empty()||job.straightFlangesMm.size()<2||
           job.straightFlangesMm.size()>128||
           job.bends.size()+1!=job.straightFlangesMm.size()||
           !std::isfinite(job.thicknessMm)||job.thicknessMm<=0||
           !std::isfinite(job.widthMm)||job.widthMm<=0||
           !std::isfinite(job.reliefWidthMm)||job.reliefWidthMm<0||
           !std::isfinite(job.reliefDepthMm)||job.reliefDepthMm<0||
           !std::isfinite(job.minimumStraightMm)||job.minimumStraightMm<0||
           !std::isfinite(job.minimumRadiusToThickness)||job.minimumRadiusToThickness<0)
            return fail("Invalid sheet-metal dimensions, revision, or flange count.");
        if((job.reliefWidthMm==0)!=(job.reliefDepthMm==0))
            next.blockers.push_back(job.id+": relief width and depth must both be defined.");
        if(job.reliefWidthMm>=job.widthMm)
            next.blockers.push_back(job.id+": bend relief consumes the full sheet width.");
        double length=0;
        for(double flange:job.straightFlangesMm){
            if(!std::isfinite(flange)||flange<=0)return fail("Invalid neutral straight flange.");
            if(flange<job.minimumStraightMm)
                next.blockers.push_back(job.id+": flange violates user-supplied minimum straight length.");
            length+=flange;
        }
        for(const auto& bend:job.bends){
            if(!std::isfinite(bend.angleDegrees)||std::abs(bend.angleDegrees)<1e-9||
               std::abs(bend.angleDegrees)>180||!std::isfinite(bend.radiusMm)||
               bend.radiusMm<=0||!std::isfinite(bend.kFactor)||
               bend.kFactor<0||bend.kFactor>0.5)return fail("Invalid bend radius, angle or K-factor.");
            if(bend.radiusMm/job.thicknessMm<job.minimumRadiusToThickness)
                next.blockers.push_back(job.id+": bend radius violates shop constraint.");
            length+=std::abs(bend.angleDegrees)*3.14159265358979323846/180.0*
                (bend.radiusMm+bend.kFactor*job.thicknessMm);
        }
        if(!std::isfinite(length)||length>1e9)return fail("Invalid developed sheet length.");
        next.developedLengthsMm[job.id]=length;
        if(job.sourceRevision!=job.flatRevision)
            next.blockers.push_back(job.id+": flat pattern revision is stale.");
    }
    next.readyForUnissuedReview=next.blockers.empty();
    *output=std::move(next);if(error)error->clear();return true;
}
} // namespace cad::sheet30
