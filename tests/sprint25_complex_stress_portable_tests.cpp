#include "core/FeatureRebuildTransaction.h"
#include "core/AssemblyConfigurationSafetyMatrix.h"
#include "core/PersistentTopologyRevisionLedger.h"
#include <iostream>
#include <stdexcept>
using namespace cad;
int checks=0;void req(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
int main(){try{
  const int n=512;
  std::vector<dependency::FeatureRecord> old,updated;
  std::vector<dependency::OutputIdentity> original;
  for(int i=0;i<n;++i){
    dependency::FeatureRecord item;item.id="feature-"+std::to_string(i);
    item.type="extrude";item.parameters={{"depth",10}};
    old.push_back(item);
    original.push_back({item.id,"cached-"+std::to_string(i)});
  }
  updated=old;updated[256].parameters={{"depth",11}};
  dependency::StagedRebuild result;std::string why;
  int invocations=0;
  const dependency::FeatureExecutor build=[&](const auto& item,const auto& inputs,
      std::string* token,std::string* error){
    ++invocations;if(inputs.empty()){if(error)*error="missing dependencies";return false;}
    *token="new-"+item.id;return true;
  };
  req(dependency::stageFeatureRebuild(old,updated,original,"base-A","base-A",{},{},build,{},&result,&why),"512 feature wave staging");
  req(result.recomputed==256&&result.reused==256&&invocations==256,"correct incremental invalidation");
  auto before=result;
  req(!dependency::stageFeatureRebuild(old,updated,original,"base-A","base-A",{},{},build,
      [](std::size_t i){return i>=7;},&result,&why),"cancel long history");
  req(result.outputs.size()==before.outputs.size()&&result.outputs[256].outputToken==before.outputs[256].outputToken,"cancel preserves original output identities");
  auto bad=updated;bad[350].inputs={"nonexistent"};
  req(!dependency::stageFeatureRebuild(old,bad,original,"base-A","base-A",{},{},build,{},&result,&why),"unknown dependency rejected");
  req(result.recomputed==before.recomputed,"failure preserves journal");
  for(int i=1;i<=16;++i){
    auto local=old;
    local[n-i].parameters={{"depth",11}};
    req(dependency::stageFeatureRebuild(old,local,original,"base-A","base-A",{},{},build,{},&result,&why),"repeat long history");
    req(result.recomputed==static_cast<std::size_t>(i),"causal recompute length");
  }
  // A supported high-cardinality configuration: 16 bodies / 120 unique pairs.
  assembly_config::Variant variant;variant.name="Fixture-Set-A";variant.designRevision="B";
  for(int i=0;i<16;++i)variant.bodies.push_back({"part-"+std::to_string(i),"g"+std::to_string(i)});
  for(int i=0;i<16;++i)for(int j=i+1;j<16;++j)variant.pairs.push_back({
      variant.bodies[i].id,variant.bodies[j].id,variant.bodies[i].geometryToken,
      variant.bodies[j].geometryToken,"fit-"+std::to_string(i)+"-"+std::to_string(j),1.5,true});
  assembly_config::MatrixResult matrix;
  req(assembly_config::assessConfigurationSafetyMatrix({variant},0.5,&matrix,&why),"full 120-pair matrix");
  req(matrix.allReady,"full matrix complete");
  variant.pairs.pop_back();
  req(assembly_config::assessConfigurationSafetyMatrix({variant},0.5,&matrix,&why),"incomplete matrix report");
  req(!matrix.allReady,"incomplete matrix blocked");
  std::cout<<checks<<" complex history and assembly assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
