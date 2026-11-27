#include "core/SketchTopologyRevisionPolicy.h"
#include <stdexcept>
#include <iostream>
using namespace cad::sketch_topology;
namespace {int checks=0;void expect(bool result){++checks;if(!result)throw std::runtime_error("Sketch topology test #"+std::to_string(checks));}}
Ledger rectangle(){
    Ledger g;
    for(const auto* point:{"A","B","C","D"})g.oldEntities.push_back({point,"point",{}});
    for(const auto& e:std::vector<Entity>{{"ab","segment",{"A","B"}},{"bc","segment",{"B","C"}},
                      {"cd","segment",{"C","D"}},{"da","segment",{"D","A"}}})g.oldEntities.push_back(e);
    g.newEntities=g.oldEntities;g.oldBoundary={"A","B","C","D"};g.newBoundary=g.oldBoundary;return g;
}
int main(){try{
    auto base=rectangle();Resolution result;std::string message;
    expect(validate(base,&result,&message));expect(result.survivingSketchEntityIds.size()==8);
    expect(!result.occtSubshapeWitnessesValidated);
    const auto unchanged=result;
    auto changed=base;changed.newEntities[4].anchors={"A","C"};
    expect(!validate(changed,&result,&message));expect(result.survivingSketchEntityIds==unchanged.survivingSketchEntityIds);
    changed=base;changed.newEntities.push_back({"E","point",{}});expect(!validate(changed,&result));
    changed=base;changed.newEntities.pop_back();expect(!validate(changed,&result));
    changed=base;changed.newEntities[0].id="B";expect(!validate(changed,&result));
    changed=base;changed.newEntities[6].kind="arc";expect(!validate(changed,&result));
    changed=base;changed.newBoundary={"B","A","C","D"};expect(!validate(changed,&result));
    changed=base;changed.newBoundary={"A","B","B","D"};expect(!validate(changed,&result));
    changed=base;changed.newEntities[4].anchors={"A","A"};expect(!validate(changed,&result));
    changed=base;changed.newEntities[4].anchors={"A","unknown"};expect(!validate(changed,&result));
    changed=base;changed.oldEntities[4].id="cd";expect(!validate(changed,&result));
    changed=base;changed.oldEntities.push_back({"circle","circle",{"A"}});
    changed.newEntities.push_back({"circle","circle",{"A"}});expect(validate(changed,&result));
    changed.newEntities.back().anchors={"C"};expect(!validate(changed,&result));
    for(int i=0;i<1000;++i){
        auto mutation=base;
        mutation.newEntities[4+i%4].anchors[0]=i%2?"C":"notfound";
        expect(!validate(mutation,&result));
    }
    std::cout<<checks<<" stable sketch entity/route checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
