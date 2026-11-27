#include "core/RigidTransferNarrowPhase.h"
#include <cassert>
#include <iostream>
#include <random>
#include <string>
using namespace cad::transfer;
using V=std::array<double,3>;
static BodyPath body(std::string id,V a,V b,double duration=1.,double uncertainty=0){
    return {std::move(id),{{0,a},{duration,b}},uncertainty};
}
static ExactPairMeasurement spheres(double radiusA,double radiusB){
    return [=](const std::string&,const std::string&,const V& a,const V& b,double,
            double* distance,double* overlap,std::string*){
        const double centers=std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
        *distance=std::max(0.,centers-radiusA-radiusB);
        *overlap=centers<radiusA+radiusB-1e-8?1.0:0.;
        return true;
    };
}
int main(){
    std::string error;
    Report result;
    Options o;o.maxEvaluationsPerPair=256;o.minimumRefinementSeconds=1e-6;
    // 1. Endpoints are safe, but swept solids collide halfway through.
    assert(reviewRigidTransfer({body("left",{-10,0,0},{10,0,0}),
                                body("right",{10,0,0},{-10,0,0})},o,spheres(1,1),&result,&error));
    assert(result.hasObservedConflict && !result.allPairsCertifiedClear);
    assert(result.pairs[0].verdict==Verdict::ObservedConflict);
    assert(result.pairs[0].earliestObservedConflictSeconds>=0);
    // 2. Independently parallel motion: exact zero relative speed, 2 samples.
    assert(reviewRigidTransfer({body("a",{0,0,0},{10,0,0}),body("b",{5,0,0},{15,0,0})},
                               o,spheres(1,1),&result,&error));
    assert(result.allPairsCertifiedClear && result.pairs[0].geometryEvaluations==2);
    assert(result.pairs[0].lowerBoundMm>=3-1e-8);
    // 3. Position uncertainty changes the clearance acceptance threshold.
    o.requiredClearanceMm=1.;
    assert(reviewRigidTransfer({body("a",{0,0,0},{10,0,0},1,0.8),
                                body("b",{5,0,0},{15,0,0},1,1.3)},
                               o,spheres(1,1),&result,&error));
    assert(result.pairs[0].verdict==Verdict::ObservedConflict);
    // 4. Piecewise path through a hidden contact. Explicit knot is sampled.
    o.requiredClearanceMm=0.;
    BodyPath a={"a",{{0,{-10,0,0}},{0.5,{0,0,0}},{1,{-10,0,0}}},0};
    BodyPath b=body("b",{0,0,0},{0,0,0});
    assert(reviewRigidTransfer({a,b},o,spheres(0.5,0.5),&result,&error));
    assert(result.pairs[0].verdict==Verdict::ObservedConflict);
    assert(result.pairs[0].earliestObservedConflictSeconds==0.5);
    // 5. Budget cannot turn an unknown intermediate interval into safety.
    o.maxEvaluationsPerPair=2;
    assert(reviewRigidTransfer({body("a",{-10,0,0},{10,0,0}),b},o,
                               spheres(1,1),&result,&error));
    assert(result.pairs[0].verdict==Verdict::ReviewRequired);
    assert(result.pairs[0].unresolvedIntervals>0);
    // 6. Bad geometry callback and malformed input never replace prior output.
    const int savedCount=result.totalGeometryEvaluations;
    const auto bad=[](const std::string&,const std::string&,const V&,const V&,double,
                      double* d,double* o,std::string*){*d=-4;*o=0;return true;};
    assert(!reviewRigidTransfer({body("a",{0,0,0},{0,0,0}),b},o,bad,&result,&error));
    assert(result.totalGeometryEvaluations==savedCount);
    assert(!reviewRigidTransfer({body("a",{0,0,0},{0,0,0}),
                                 body("a",{4,0,0},{4,0,0})},o,spheres(1,1),&result,&error));
    assert(result.totalGeometryEvaluations==savedCount);
    // 7. Zero-thickness bracket paths can be certified only above threshold.
    o.maxEvaluationsPerPair=128;o.requiredClearanceMm=0.1;
    assert(reviewRigidTransfer({body("a",{0,0,0},{1,0,0}),
                                body("b",{8,0,0},{9,0,0})},o,spheres(1,1),&result,&error));
    assert(result.allPairsCertifiedClear);
    // 8. 400 deterministic randomized linear paths: a CERTIFIED_CLEAR result
    // must never hide an analytical mid-path violation. This only tests the
    // pure-translational/analytic sphere abstraction of the portable kernel.
    std::mt19937_64 gen(0x241824);std::uniform_real_distribution<double> d(-20,20);
    o.requiredClearanceMm=0.2;o.maxEvaluationsPerPair=64;o.minimumRefinementSeconds=1e-4;
    for(int k=0;k<400;++k){
        auto aa=body("a",{d(gen),d(gen),d(gen)},{d(gen),d(gen),d(gen)});
        auto bb=body("b",{d(gen),d(gen),d(gen)},{d(gen),d(gen),d(gen)});
        assert(reviewRigidTransfer({aa,bb},o,spheres(1,1),&result,&error));
        if(result.allPairsCertifiedClear){
            for(int i=0;i<=1000;++i){
                double t=double(i)/1000;
                V pa=cad::transfer::detail::poseAt(aa,t);
                V pb=cad::transfer::detail::poseAt(bb,t);
                double gap=std::max(0.,std::hypot(pa[0]-pb[0],pa[1]-pb[1],pa[2]-pb[2])-2.);
                assert(gap>o.requiredClearanceMm-1e-7);
            }
        }
    }
    std::cout<<"PASS: rigid transfer exact-path proof, contact, uncertainty, invalid inputs, 400 random paths\n";
}
