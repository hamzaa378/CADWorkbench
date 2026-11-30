#pragma once
// A nominal two-stage pocket job using the same ideal vertical flat-end cutter.
// Roughing leaves a radial allowance; finishing uses one full-depth wall pass.
#include "CircularPocket88.h"
namespace cad::pocket89 {
struct Result { job85::Job job; std::vector<job85::Prepared> stages; double roughRadius=0,finishSagitta=0; };
inline bool build(const pocket88::Input& f,double allowance,const std::vector<review78::Box>& fixtures,Result* out,std::string* error=nullptr){
    const auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!out||!job85::bounded(allowance,.001,f.radius)||allowance<=2*f.chordTolerance||f.pocketRadius-allowance<=f.radius+.001)
        return fail("Finishing allowance must exceed twice the chord tolerance, fit within the cutter radius and leave room for roughing.");
    // Validate the original pocket dimensions and feeds independently of roughing.
    // The original target must stay internal to the stock.
    if(!job85::bounded(f.pocketRadius,f.radius+.001,500)||f.cx-f.pocketRadius<=1e-6||f.cy-f.pocketRadius<=1e-6||f.cx+f.pocketRadius>=f.width-1e-6||f.cy+f.pocketRadius>=f.length-1e-6)
        return fail("Final pocket must be internal to rectangular stock.");
    auto roughInput=f;roughInput.pocketRadius-=allowance;
    pocket88::Result rough;if(!pocket88::build(roughInput,&rough,error))return false;
    const double r=f.pocketRadius-f.radius;
    const double half=std::asin(std::sqrt(std::min(1.,f.chordTolerance/(2*r))));
    const double wanted=std::ceil(std::numbers::pi/(2*half));
    // One centre plunge, one radial feed, n chords and retract. The inherited
    // cutter sweep budget remains authoritative; reserve two sweeps here.
    if(!std::isfinite(wanted)||wanted>254)return fail("Finish wall chord budget exceeded.");
    const int n=std::max(8,int(wanted));
    const double sag=2*r*std::pow(std::sin(std::numbers::pi/(2*n)),2);
    if(sag>f.chordTolerance+1e-10||allowance+sag>f.radius)return fail("Finish wall pass cannot conservatively overlap the roughed region.");
    auto job=std::move(rough.job);job.fixtures=fixtures;job.operations.front().id="pocket_rough";
    job85::Operation finish{"pocket_finish",f.safe,f.depth,f.radius,f.flute,f.envelopeRadius,f.envelopeHeight,f.margin,f.rapid,{}};
    finish.moves.push_back({"RAPID_XY",f.cx,f.cy,f.safe,f.rapid});
    finish.moves.push_back({"FEED_Z",f.cx,f.cy,-f.depth,f.plunge});
    finish.moves.push_back({"FEED_XY",f.cx+r,f.cy,-f.depth,f.feed});
    for(int j=1;j<=n;++j){const double t=2*std::numbers::pi*j/n;finish.moves.push_back({"FEED_XY",j==n?f.cx+r:f.cx+r*std::cos(t),j==n?f.cy:f.cy+r*std::sin(t),-f.depth,f.feed});}
    finish.moves.push_back({"RETRACT_Z",f.cx+r,f.cy,f.safe,f.rapid});
    job.operations.push_back(std::move(finish));
    Result candidate;candidate.roughRadius=roughInput.pocketRadius;candidate.finishSagitta=sag;candidate.job=std::move(job);
    if(!job85::preflight(candidate.job,&candidate.stages,error))return false;
    *out=std::move(candidate);if(error)error->clear();return true;
}
}
