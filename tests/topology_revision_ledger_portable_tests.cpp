#include "core/PersistentTopologyRevisionLedger.h"
#include <iostream>
#include <stdexcept>
using namespace cad::topology_revision;
int checks=0;void req(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
int main(){try{
    Stage first{"token-0","token-1",{{"e1","e2"},{"f1","f2"}},true};
    Stage second{"token-1","token-2",{{"e2","e3"},{"f2","f3"}},true};
    Result out;std::string err;
    req(resolveWitnessesAcrossRevisions({"e1","f1"},{first,second},&out,&err),"2-stage trace");
    req(out.resolved[0].currentId=="e3"&&out.resolved[1].lineage.size()==3,"persistent lineage");
    auto prior=out;
    second.matches.push_back({"branch","e3"});
    req(!resolveWitnessesAcrossRevisions({"e1"},{first,second},&out,&err),"merge ambiguity rejected");
    req(out.resolved[0].currentId==prior.resolved[0].currentId,"transaction preserved on ambiguous merge");
    second.matches.pop_back();
    second.exactGeometricWitnessesVerified=false;
    req(!resolveWitnessesAcrossRevisions({"e1"},{first,second},&out,&err),"unverified witness rejected");
    second.exactGeometricWitnessesVerified=true;
    second.matches.clear();
    req(!resolveWitnessesAcrossRevisions({"e1"},{first,second},&out,&err),"deleted witness fails closed");
    second.matches={{"e2","e3"},{"f2","f3"}};
    second.beforeGeometryToken="wrong";
    req(!resolveWitnessesAcrossRevisions({"e1"},{first,second},&out,&err),"revision discontinuity rejected");
    second.beforeGeometryToken="token-1";
    req(!resolveWitnessesAcrossRevisions({"e1","e1"},{first,second},&out,&err),"duplicate selection rejected");
    // Large sequential feature history, deterministic and bounded.
    std::vector<Stage> stages;
    for(int i=0;i<128;++i)stages.push_back({"r"+std::to_string(i),
        "r"+std::to_string(i+1),{{"edge","edge"}},true});
    req(resolveWitnessesAcrossRevisions({"edge"},stages,&out,&err),"long witnessed chain");
    req(out.resolved[0].lineage.size()==129,"all 128 transitions preserved");
    std::cout<<checks<<" topology lineage assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
