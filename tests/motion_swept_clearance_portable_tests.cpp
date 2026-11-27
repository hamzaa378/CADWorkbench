#include "core/MotionSweptClearance.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
using namespace cad::proximity;
static int n=0;
static void check(bool yes,const char* why){++n;if(!yes)throw std::runtime_error(why);}
static Bounds box(double x,double y,double z,double width=1){return {x,y,z,x+width,y+width,z+width};}
static Bounds lerp(const Bounds& a,const Bounds& b,double t){
    return {a.x0+(b.x0-a.x0)*t,a.y0+(b.y0-a.y0)*t,a.z0+(b.z0-a.z0)*t,
            a.x1+(b.x1-a.x1)*t,a.y1+(b.y1-a.y1)*t,a.z1+(b.z1-a.z1)*t};
}
int main(){try{
    std::string error;LinearSweepResult report;
    auto a0=box(0,0,0),a1=box(10,0,0);
    auto b0=box(10,0,0),b1=box(0,0,0);
    check(analyzeLinearBoxSweep(a0,a1,b0,b1,0,&report,&error),"crossing sweep valid");
    check(report.everAabbContact&&report.belowSpecifiedClearance,"between-pose collision detected");
    check(std::abs(report.firstContactFraction-.45)<1e-12,"exact entry at .45");
    check(std::abs(report.lastContactFraction-.55)<1e-12,"exact exit at .55");
    check(report.minimumGapMm==0,"zero swept gap");
    SweptProximityTracker stream(.5);
    check(stream.observe(0,{{"A",a0},{"B",b0}},&error),"initial pose");
    check(stream.observe(2,{{"A",a1},{"B",b1}},&error),"moving pose");
    check(stream.pairs().size()==1&&stream.pairs()[0].contactSegments==1,"transient collision in history");
    check(stream.pairs()[0].closestAbsoluteTime>=.9&&stream.pairs()[0].closestAbsoluteTime<=1.1,"absolute contact time");
    auto oldCount=stream.sampleCount(),oldContact=stream.pairs()[0].contactSegments;
    check(!stream.observe(2,{{"A",a1},{"B",b1}},&error),"duplicate timestamp rejected");
    check(!stream.observe(3,{{"B",b1},{"A",a1}},&error),"identity order error rejected");
    check(!stream.observe(3,{{"A",box(11,0,0,2)},{"B",b1}},&error),"deformed AABB rejected");
    check(stream.sampleCount()==oldCount&&stream.pairs()[0].contactSegments==oldContact,"transactional failure");
    check(analyzeLinearBoxSweep(box(0,0,0),box(0,0,0),box(10,0,0),box(10,0,0),10,&report,&error),"stationary sweep");
    check(!report.everAabbContact&&report.minimumGapMm==9,"stationary gap");
    check(report.belowSpecifiedClearance,"threshold violation without contact");
    check(analyzeLinearBoxSweep(box(0,0,0),box(0,0,0),box(10,0,0),box(10,0,0),8,&report,&error),"stationary below threshold");
    check(!report.belowSpecifiedClearance,"stationary safe clearance");
    auto previous=report;
    check(!analyzeLinearBoxSweep(box(0,0,0),box(0,0,0),box(5,0,0),box(5,0,0,2),0,&report,&error),"non-rigid endpoints rejected");
    check(previous.minimumGapMm==report.minimumGapMm&&previous.belowSpecifiedClearance==report.belowSpecifiedClearance,"invalid unchanged");
    std::mt19937 generator(431);
    std::uniform_real_distribution<double> d(-5,5);
    for(int k=0;k<2500;++k){
        const auto x0=box(d(generator),d(generator),d(generator));
        const auto y0=box(d(generator),d(generator),d(generator));
        const auto x1=box(x0.x0+d(generator),x0.y0+d(generator),x0.z0+d(generator));
        const auto y1=box(y0.x0+d(generator),y0.y0+d(generator),y0.z0+d(generator));
        check(analyzeLinearBoxSweep(x0,x1,y0,y1,.5,&report,&error),"random sweep accepted");
        for(int j=0;j<=10;++j){
            const double t=j/10.0;
            const auto witness=aabbGap(lerp(x0,x1,t),lerp(y0,y1,t));
            check(report.minimumGapMm<=witness+1e-8,"continuous minimum no worse than a sample");
        }
        if(report.everAabbContact){
            check(report.firstContactFraction<=report.lastContactFraction,"ordered contact interval");
            check(report.firstContactFraction>=0&&report.lastContactFraction<=1,"interval within segment");
            check(aabbGap(lerp(x0,x1,(report.firstContactFraction+report.lastContactFraction)*.5),
                           lerp(y0,y1,(report.firstContactFraction+report.lastContactFraction)*.5))<1e-7,
                  "contact interval witness");
        }
    }
    // Sprint 19: conservative clearance envelope for multiple timed poses.
    MotionEnvelopeReview envelope;
    const std::vector<MotionPose> crossing={
        {0,{{"B",b0},{"A",a0}}},
        {2,{{"A",a1},{"B",b1}}}};
    check(reviewAssemblyMotionEnvelope(crossing,0,{{"B",0},{"A",0}},&envelope,&error),
          "Valid reordered crossing poses rejected");
    check(envelope.pairs.size()==1&&envelope.segmentCount==1&&
          envelope.nominalContactPairs==1,"Transient nominal collision lost");
    check(envelope.pairs[0].disposition==MotionDisposition::NominalAabbContact,
          "Wrong nominal collision classification");
    check(std::abs(envelope.pairs[0].firstNominalContactSeconds-.9)<1e-10,
          "Contact entry time not derived from swept slab interval");
    check(std::abs(envelope.pairs[0].firstPossibleContactSeconds-.9)<1e-10,
          "Conservative zero-uncertainty contact entry differs");
    const std::vector<MotionPose> staticGap={
       {0,{{"A",box(0,0,0)},{"B",box(1.4,0,0)}}},
       {2,{{"B",box(1.4,0,0)},{"A",box(0,0,0)}}}};
    check(reviewAssemblyMotionEnvelope(staticGap,0,{{"A",.25},{"B",.25}},&envelope,&error),
          "Uncertain stationary gap was rejected");
    check(envelope.pairs[0].disposition==MotionDisposition::PossibleAabbContact&&
          envelope.possibleContactPairs==1&&envelope.nominalContactPairs==0,
          "Possible contact misclassified as definite overlap");
    check(std::abs(envelope.pairs[0].closestNominalGapMm-.4)<1e-8&&
          envelope.pairs[0].closestConservativeGapMm==0,
          "Nominal and uncertainty-inflated distances not distinguished");
    check(reviewAssemblyMotionEnvelope(staticGap,.25,{{"A",.05},{"B",.05}},&envelope,&error),
          "Safe clearance screening rejected");
    check(envelope.pairs[0].disposition==MotionDisposition::Clear,
          "Clearly separated bodies marked risky");
    check(reviewAssemblyMotionEnvelope(staticGap,.35,{{"A",.05},{"B",.05}},&envelope,&error),
          "Risk screening rejected");
    check(envelope.pairs[0].disposition==MotionDisposition::BelowSpecifiedClearance&&
          envelope.clearanceRiskPairs==1&&envelope.possibleContactPairs==0,
          "Below-threshold clearance not distinguished from possible overlap");
    const auto oldEnvelope=envelope;
    auto invalid=staticGap;
    invalid[1].timeSeconds=0;
    check(!reviewAssemblyMotionEnvelope(invalid,0,{{"A",0},{"B",0}},&envelope,&error),
          "Duplicate motion time accepted");
    check(envelope.pairs[0].disposition==oldEnvelope.pairs[0].disposition&&
          envelope.segmentCount==oldEnvelope.segmentCount,
          "Rejected motion observation overwrote old review");
    invalid=staticGap;
    invalid[1].bodies[0].bodyId="unknown";
    check(!reviewAssemblyMotionEnvelope(invalid,0,{{"A",0},{"B",0}},&envelope,&error),
          "Changed body identity accepted");
    invalid=staticGap;
    invalid[1].bodies[0].bounds=box(1.4,0,0,3);
    check(!reviewAssemblyMotionEnvelope(invalid,0,{{"A",0},{"B",0}},&envelope,&error),
          "Changed AABB extents accepted");
    check(!reviewAssemblyMotionEnvelope(staticGap,0,{{"A",0},{"A",0}},&envelope,&error),
          "Duplicate uncertainty body accepted");
    check(!reviewAssemblyMotionEnvelope(staticGap,0,{{"A",0},{"B",NAN}},&envelope,&error),
          "Nonfinite uncertainty accepted");
    check(!reviewAssemblyMotionEnvelope(staticGap,0,{{"A",0}},&envelope,&error),
          "Missing uncertainty accepted");
    check(!reviewAssemblyMotionEnvelope(staticGap,-1,{{"A",0},{"B",0}},&envelope,&error),
          "Negative clearance accepted");
    check(!reviewAssemblyMotionEnvelope(staticGap,0,{{"A",0},{"B",0}},nullptr,&error),
          "Null review output accepted");
    std::cout<<n<<" continuous-motion broad-phase checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
