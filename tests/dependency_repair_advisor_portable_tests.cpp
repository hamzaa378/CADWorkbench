#include "core/DependencyRepairAdvisor.h"
#include <stdexcept>
#include <iostream>
using namespace cad::repair28;
namespace {int assertions=0;void check(bool b,const char* why){++assertions;if(!b)throw std::runtime_error(why);}
cad::dependency::FeatureRecord feature(std::string name,std::vector<std::string> inputs={}){
    cad::dependency::FeatureRecord f;f.id=std::move(name);f.type="Extrude";
    f.parameters={{"depth",10.0}};f.inputs=std::move(inputs);return f;
}
bool contains(const Report& r,Kind kind){for(const auto& issue:r.issues)if(issue.kind==kind)return true;return false;}
}
int main(){try{
    std::vector<cad::dependency::FeatureRecord> graph={feature("sketch",{"@source:sketchA"}),
        feature("pocket",{"sketch"}),feature("fillet",{"pocket"}),feature("independent",{"@base"})};
    std::vector<cad::dependency::SourceRevision> sources={{"sketchA","rev-1"}};
    Report report;check(diagnose(graph,sources,{}, {},&report),"Valid graph rejected");
    check(report.graphValid&&!report.requiresManualIntervention&&report.blockedFeatures.empty(),"Healthy graph diagnosed incorrectly");
    check(diagnose(graph,sources,{{"pocket","kernel: face lost"}},{},&report),"Geometry failure rejected");
    check(report.graphValid&&contains(report,Kind::GeometryFailure),"Geometry failure not reported");
    check(report.blockedFeatures.size()==2&&report.blockedFeatures[0]=="pocket"&&
          report.blockedFeatures[1]=="fillet","Damage failed to reach downstream consumers");
    check(report.issues[0].affected.size()==2,"Causal impact not attached to initial error");
    check(diagnose(graph,sources,{}, {"sketch"},&report)&&contains(report,Kind::MissingCache),"Missing cache not flagged");
    check(report.blockedFeatures.size()==3,"Cache invalidation did not flow downstream");
    auto bad=graph;bad[1].inputs={"deleted-parent"};
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::MissingParent),"Dangling parent not diagnosed");
    bad=graph;bad[0].inputs={"fillet"};
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::ForwardParent)&&
         contains(report,Kind::DependencyCycle),"Feature DAG cycle not detected");
    bad=graph;bad[1].inputs={"pocket"};
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::SelfReference),"Self-cycle not diagnosed");
    bad=graph;bad[1].id="sketch";
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::DuplicateId),"Duplicate ID not detected");
    bad=graph;bad[2].parameters={{"depth",1.0},{"depth",2.0}};
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::InvalidParameter),"Duplicate dimension not diagnosed");
    bad=graph;bad[0].inputs={"@source:missing"};
    check(diagnose(bad,sources,{}, {},&report)&&contains(report,Kind::MissingSource),"Missing sketch source not detected");
    check(diagnose(graph,{{"sketchA",""}}, {}, {},&report)&&contains(report,Kind::UnverifiedSource),
          "Missing source token not detected");
    const auto saved=report;
    check(!diagnose(graph,sources,{{"not-in-graph","bad"}},{},&report),"Unknown failed node accepted");
    check(report.issues.size()==saved.issues.size(),"Invalid diagnostic clobbered the prior report");
    // 1024-feature chain with a broken root: reach ALL dependents and generate
    // a deterministic sorted incident trace without performing geometry.
    std::vector<cad::dependency::FeatureRecord> deep;
    for(int i=0;i<1024;++i){
        const auto id="node"+std::to_string(i);
        deep.push_back(feature(id,i?std::vector<std::string>{"node"+std::to_string(i-1)}:
                                  std::vector<std::string>{"@base"}));
    }
    check(diagnose(deep,{},{{"node0","invalid sketch"}}, {},&report),"Deep dependency history failed");
    check(report.blockedFeatures.size()==1024&&report.issues[0].affected.size()==1024,
          "Deep transitive damage not reported");
    std::cout<<"PASS: Sprint28 dependency repair advisor; "<<assertions<<" checks, 1024-node chain\n";
    return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<" after "<<assertions<<" checks\n";return 1;}}
