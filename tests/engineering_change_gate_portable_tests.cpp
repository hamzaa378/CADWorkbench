#include "core/EngineeringChangeGate.h"
#include <iostream>
#include <stdexcept>
using namespace cad;
namespace {int assertions=0;void check(bool b,const char* why){++assertions;if(!b)throw std::runtime_error(why);}}
int main(){try{
    cascade28::Inventory old{"project",{{"base","r1","A","main","",{}},
        {"child","c1","A","main","",{"base"}}},
        {{"sheet","A","f1",{"base","child"}}}};
    auto now=old;
    now.parts[0].geometryToken="r2";now.parts[0].partRevision="B";
    now.parts[1].geometryToken="c2";now.parts[1].partRevision="B";
    now.drawings[0].revision="B";now.drawings[0].sourceGeometryToken="f2";
    cascade28::Result changes;
    check(cascade28::analyze(old,now,&changes),"Change inventory failed");
    check(changes.blockers.empty(),"Valid revisions incorrectly blocked");
    review28::Request req;
    req.bodies={{"base","r1","r2",true,true},{"child","c1","c2",true,true}};
    req.acknowledgedDrawings={"sheet"};req.acknowledgedAssemblies={"main"};
    review28::Result result;
    check(review28::assess(changes,req,&result)&&result.readyForUnissuedReview,
          "Complete review evidence not ready for unissued review");
    auto missing=req;missing.bodies[0].exactKernelLineageVerified=false;
    check(review28::assess(changes,missing,&result)&&!result.readyForUnissuedReview,
          "Unmapped face allowed through combined gate");
    missing=req;missing.bodies[1].dependentRebuildVerified=false;
    check(review28::assess(changes,missing,&result)&&!result.readyForUnissuedReview,
          "Unverified linked rebuild allowed through combined gate");
    missing=req;missing.acknowledgedDrawings.clear();
    check(review28::assess(changes,missing,&result)&&!result.readyForUnissuedReview,
          "Drawing review not required");
    missing=req;missing.acknowledgedAssemblies={"unrelated"};
    check(review28::assess(changes,missing,&result)&&!result.readyForUnissuedReview,
          "Unknown assembly acknowledgment accepted");
    missing=req;missing.bodies[1].currentGeometryToken="c-stale";
    check(review28::assess(changes,missing,&result)&&!result.readyForUnissuedReview,
          "Stale geometry token accepted");
    missing=req;missing.bodies.push_back(missing.bodies.front());
    check(!review28::assess(changes,missing,&result),"Duplicate body evidence accepted");
    now.drawings[0].revision="A";
    check(cascade28::analyze(old,now,&changes),"Stale drawing inventory rejected");
    check(review28::assess(changes,req,&result)&&!result.readyForUnissuedReview,
          "Stale drawing revision cleared by hand acknowledgements");
    std::cout<<"PASS: Sprint28 unified engineering change gate; "<<assertions<<" assertions\n";
    return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<" after "<<assertions<<" checks\n";return 1;}}
