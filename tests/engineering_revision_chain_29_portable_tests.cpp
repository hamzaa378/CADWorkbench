#include "core/EngineeringRevisionChain29.h"
#include <iostream>
#include <stdexcept>
using namespace cad::history29;
namespace {int count=0;void check(bool v,const char* why){++count;if(!v)throw std::runtime_error(why);}}
int main(){try{
    Snapshot first;
    first.sequence=0;first.savedFingerprint="save0";
    first.inventory.designId="engineering-product";
    first.inventory.parts={{"part","g0","R0","group","",{}}};
    first.inventory.drawings={{"drawing","D0","f0",{"part"}}};
    std::vector<Snapshot> revisions{first};std::vector<Hop> proofs;
    for(int i=1;i<=32;++i){
        auto next=revisions.back();next.sequence=i;
        next.savedFingerprint="save"+std::to_string(i);
        next.inventory.parts[0].geometryToken="g"+std::to_string(i);
        next.inventory.parts[0].partRevision="R"+std::to_string(i);
        next.inventory.drawings[0].revision="D"+std::to_string(i);
        next.inventory.drawings[0].sourceGeometryToken="f"+std::to_string(i);
        Hop hop;
        hop.evidence.bodies.push_back({"part","g"+std::to_string(i-1),"g"+std::to_string(i),true,true});
        hop.evidence.acknowledgedDrawings={"drawing"};
        hop.evidence.acknowledgedAssemblies={"group"};
        proofs.push_back(std::move(hop));revisions.push_back(std::move(next));
    }
    Result report;
    check(review(revisions,proofs,&report),"Valid 32-revision chain rejected");
    check(report.eligibleForIndependentReview&&report.reviewedTransitions==32,
          "Valid chain was not eligible for independent review");
    check(report.affectedDrawings==std::vector<std::string>{"drawing"},"Drawing chain lost");
    auto missing=proofs;missing[13].evidence.bodies[0].exactKernelLineageVerified=false;
    check(review(revisions,missing,&report)&&!report.eligibleForIndependentReview,
          "Missing topology evidence passed 32-revision chain");
    check(!report.blockers.empty(),"Blocker not localized to failed hop");
    missing=proofs;missing[3].evidence.acknowledgedAssemblies.clear();
    check(review(revisions,missing,&report)&&!report.eligibleForIndependentReview,
          "Missing assembly review did not block multi-revision chain");
    auto broken=revisions;broken[21].sequence=200;
    check(!review(broken,proofs,&report),"Skipped revision accepted");
    broken=revisions;broken[6].savedFingerprint=broken[5].savedFingerprint;
    check(!review(broken,proofs,&report),"Repeated saved revision accepted");
    broken=revisions;broken[6].inventory.parts[0].partRevision="R5";
    check(review(broken,proofs,&report)&&!report.eligibleForIndependentReview,
          "Unchanged part revision passed");
    check(!review(revisions,proofs,nullptr),"Null review output accepted");
    std::cout<<"PASS Sprint29 32-hop revision audit; "<<count<<" assertions\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
