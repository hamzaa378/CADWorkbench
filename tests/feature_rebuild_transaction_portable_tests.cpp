#include "core/FeatureRebuildTransaction.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace cad::dependency;
static int n=0;static void require(bool cond,const char* why){++n;if(!cond)throw std::runtime_error(why);}
int main(){try{
    const std::vector<FeatureRecord> old={{"left","extrude",{},false,{"@source:sketch"}},
        {"right","box",{},false,{"@base"}}, {"join","fuse",{},false,{"left","right"}}};
    auto proposed=old;
    const std::vector<SourceRevision> oldSource={{"sketch","s1"}},nextSource={{"sketch","s2"}};
    const std::vector<OutputIdentity> cache={{"left","old-left"},{"right","old-right"},{"join","old-join"}};
    StagedRebuild result;result.outputs={{"sentinel","keep"}};std::string error;
    int calls=0;
    FeatureExecutor compute=[&](const FeatureRecord& node,const std::vector<std::string>& tokens,
                                std::string* output,std::string*){
       ++calls;require(!tokens.empty(),"source dependency tokens");*output="new-"+node.id;return true;};
    require(stageFeatureRebuild(old,proposed,cache,"base","base",oldSource,nextSource,compute,{},&result,&error),"stage selective change");
    require(result.reused==1&&result.recomputed==2&&result.executedWaves==2,"branch reuse with join barrier");
    require(result.outputs[1].outputToken=="old-right","unaffected branch persisted");
    require(result.outputs[0].outputToken=="new-left"&&result.outputs[2].outputToken=="new-join","dependent recompute");
    require(result.journal.size()==3&&calls==2,"complete journal and calls");
    StagedRebuild prior=result;
    require(!stageFeatureRebuild(old,proposed,cache,"base","base",oldSource,nextSource,
       [&](const FeatureRecord& node,const std::vector<std::string>& deps,std::string* token,std::string*){
         if(node.id=="join")return false;
         *token=deps.at(0);
         return true;}, {},&result,&error),"failed callback stops transaction");
    require(result.outputs.size()==prior.outputs.size(),"transaction preserves output length");
    require(result.outputs[0].outputToken==prior.outputs[0].outputToken,"failed callback atomicity");
    require(!stageFeatureRebuild(old,proposed,cache,"base","base",oldSource,nextSource,compute,
        [](std::size_t wave){return wave==1;},&result,&error),"cancel stops second wave");
    require(result.outputs[0].outputToken==prior.outputs[0].outputToken,"cancel atomicity");
    require(!stageFeatureRebuild(old,proposed,cache,"base","base",oldSource,nextSource,
        [](const FeatureRecord&,const std::vector<std::string>&,std::string* t,std::string*){*t="";return true;},
        {},&result,&error),"empty opaque output refused");
    auto bad=cache;bad[1].featureId="wrong";
    require(!stageFeatureRebuild(old,proposed,bad,"base","base",oldSource,nextSource,compute,{},&result,&error),"cache ID mismatch refused");
    require(stageFeatureRebuild(old,old,cache,"base","base",oldSource,oldSource,compute,{},&result,&error),"unchanged graph reused");
    require(result.recomputed==0&&result.reused==3&&result.executedWaves==0,"unchanged graph no callbacks");
    std::cout<<n<<" staged rebuild assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
