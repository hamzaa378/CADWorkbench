#include "core/EngineeringRevisionCascade.h"
#include <iostream>
#include <stdexcept>
using namespace cad::cascade28;
namespace {int assertions=0;void check(bool b,const char* why){++assertions;if(!b)throw std::runtime_error(why);}
PartRecord part(std::string id,std::string token,std::string rev,std::string assembly,std::string definition={},
    std::vector<std::string> parents={}){
    return {std::move(id),std::move(token),std::move(rev),std::move(assembly),std::move(definition),std::move(parents)};
}
}
int main(){try{
    Inventory before{"project-1",
        {part("sketch","G1","A","chassis"),
         part("cut","C1","A","chassis","",{"sketch"}),
         part("bolt1","B1","A","frame","fastener"),
         part("bolt2","B2","A","lid","fastener")},
        {{"dwg-100","A","oldFp",{"sketch","cut"}}}};
    Inventory after=before;
    Result report;std::string error;
    check(analyze(before,after,&report,&error),"Unchanged saved design rejected");
    check(!report.reviewRequired&&report.blockers.empty(),"Unchanged design falsely flagged");
    after.parts[0].geometryToken="G2";after.parts[0].partRevision="B";
    after.parts[1].geometryToken="C2";after.parts[1].partRevision="B";
    after.drawings[0].revision="B";after.drawings[0].sourceGeometryToken="newFp";
    check(analyze(before,after,&report,&error),"Full changed design rejected");
    check(report.changedParts.size()==2,"Part change inventory incomplete");
    check(report.affectedAssemblies.size()==1&&report.affectedAssemblies[0]=="chassis",
          "Assembly workstream impact incorrect");
    check(report.affectedDrawings.size()==1&&report.affectedDrawings[0].updatedRevision,
          "Drawing impact/revision not reported");
    check(report.readyForIndependentReview,"Complete revision incorrectly blocked");
    auto stale=after;stale.drawings[0].revision="A";
    check(analyze(before,stale,&report,&error)&&!report.readyForIndependentReview,
          "Unchanged drawing revision accepted");
    stale=after;stale.drawings[0].sourceGeometryToken="oldFp";
    check(analyze(before,stale,&report,&error)&&!report.readyForIndependentReview,
          "Unchanged drawing source fingerprint accepted");
    stale=after;stale.parts[0].partRevision="A";
    check(analyze(before,stale,&report,&error)&&!report.readyForIndependentReview,
          "Geometry revision without increment accepted");
    stale=after;stale.parts[1].geometryToken="C1";stale.parts[1].partRevision="A";
    check(analyze(before,stale,&report,&error)&&!report.readyForIndependentReview,
          "Unrecomputed linked child passed the release review");
    bool sawLinked=false;for(const auto& p:report.changedParts)
        if(p.id=="cut"&&p.cause=="DEPENDENT_REVIEW")sawLinked=true;
    check(sawLinked,"Linked child not marked for rebuild review");
    // Change shared component definition and verify all occurrence assembly
    // groups are included, even when only one instance changed.
    stale=before;stale.parts[2].geometryToken="B1-new";stale.parts[2].partRevision="B";
    check(analyze(before,stale,&report,&error),"Definition-change scenario invalid");
    check(report.affectedAssemblies.size()==2,"Shared definition occurrences not propagated");
    stale=after;stale.parts[1].dependsOn={"missing"};
    check(analyze(before,stale,&report,&error)&&!report.blockers.empty(),
          "Missing saved dependency silently accepted");
    stale=after;stale.parts[1].dependsOn={"sketch","sketch"};
    check(!analyze(before,stale,&report,&error),"Duplicate linked source accepted");
    stale=after;stale.designId="other project";
    check(!analyze(before,stale,&report,&error),"Unrelated scene paired without identity gate");
    // 300 parts, long dependency chain, 75 saved drawing records.
    Inventory longBefore{"complex",{},{}},longAfter{"complex",{},{}};
    for(int i=0;i<300;++i){
        const auto id="p"+std::to_string(i);
        auto p=part(id,"token"+std::to_string(i),"A","assembly"+std::to_string(i%6),"",
            i?std::vector<std::string>{"p"+std::to_string(i-1)}:std::vector<std::string>{});
        longBefore.parts.push_back(p);longAfter.parts.push_back(p);
    }
    for(int i=0;i<75;++i){
        DrawingRecord d{"sheet"+std::to_string(i),"A","fp"+std::to_string(i),
            {"p"+std::to_string(i*4)}};
        longBefore.drawings.push_back(d);longAfter.drawings.push_back(d);
    }
    longAfter.parts[0].geometryToken="changed";longAfter.parts[0].partRevision="B";
    check(analyze(longBefore,longAfter,&report,&error),"Deep revision cascade invalid");
    check(report.changedParts.size()==300,"300-body linked dependency propagation failed");
    check(report.affectedAssemblies.size()==6,"Large assembly propagation missed groups");
    check(!report.readyForIndependentReview,"Unrebuilt long chain allowed to release");
    std::cout<<"PASS: Sprint28 engineering revision cascade; "<<assertions<<" checks, 300 dependent bodies\n";
    return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<" after "<<assertions<<" checks\n";return 1;}}
