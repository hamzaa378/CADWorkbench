#include "core/AssemblyConfigurationSafetyMatrix.h"
#include <iostream>
#include <stdexcept>
using namespace cad::assembly_config;
int checks=0;void req(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
int main(){try{
    Variant a{"Light","R1",{{"chassis","g1"},{"lid","g2"}},
      {{"chassis","lid","g1","g2","evidence-a",2.5,true}}};
    Variant b=a;b.name="Heavy";b.designRevision="R2";
    b.pairs[0].evidenceId="evidence-b";
    MatrixResult output;std::string err;
    req(assessConfigurationSafetyMatrix({a,b},1,&output,&err),"two variants valid");
    req(output.allReady,"both variants independently supported");
    auto saved=output;
    b.pairs[0].evidenceId="evidence-a";
    req(!assessConfigurationSafetyMatrix({a,b},1,&output,&err),"cross-config evidence reuse prohibited");
    req(output.allReady==saved.allReady,"bad matrix leaves output unchanged");
    b.pairs[0].evidenceId="evidence-b";
    b.pairs[0].conservativeMinimumClearanceMm=0.5;
    req(assessConfigurationSafetyMatrix({a,b},1,&output,&err),"low-clearance report valid");
    req(!output.allReady&&output.variants[0].ready&&!output.variants[1].ready,"variant-specific blocking");
    b.pairs[0].conservativeMinimumClearanceMm=2;
    b.pairs[0].fullyCertified=false;
    req(assessConfigurationSafetyMatrix({a,b},1,&output,&err),"uncertified variant reported");
    req(!output.variants[1].ready,"uncertified motion not accepted");
    b.pairs[0].fullyCertified=true;
    b.pairs[0].secondGeometryToken="stale";
    req(!assessConfigurationSafetyMatrix({a,b},1,&output,&err),"variant geometry token mismatch rejected");
    b.pairs[0].secondGeometryToken="g2";
    b.bodies.push_back({"sensor","g3"});
    req(assessConfigurationSafetyMatrix({a,b},1,&output,&err),"incomplete pairs report valid");
    req(!output.variants[1].ready,"missing pair checks blocked");
    std::cout<<checks<<" assembly config assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
