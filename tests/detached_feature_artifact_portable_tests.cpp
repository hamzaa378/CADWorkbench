#include "core/DetachedFeatureArtifactBuild.h"
#include <iostream>
#include <stdexcept>
using namespace cad::dependency;
static int count=0;
static void test(bool x,const char* s){++count;if(!x)throw std::runtime_error(s);}
using A=std::string;
static ArtifactBuilder<A> build=[](const FeatureRecord& f,const std::vector<std::reference_wrapper<const A>>& in,A* out,std::string* token,std::string*){
    *out=f.id+"(";for(const auto& v:in)*out+=v.get()+",";*out+=")";
    *token=f.id+"_v"+(f.parameters.empty()?"1":std::to_string(int(f.parameters[0].second)))+"_"+*out;
    return true;
};
static ArtifactInspector<A> inspect=[](const A& a,std::string* e){if(a.empty()){if(e)*e="empty geometry";return false;}return true;};
int main(){try{
    const std::vector<FeatureRecord> old={{"A","extrude",{},false,{"@base"}},{"B","fillet",{},false,{"A"}},{"C","hole",{},false,{"@base"}},{"D","join",{},false,{"B","C"}}};
    auto now=old;now[0].parameters={{"height",2}};
    std::vector<FeatureArtifact<A>> cache={{"A","A_v1","old-A"},{"B","B_v1","old-B"},{"C","C_v1","old-C"},{"D","D_v1","old-D"}};
    DetachedArtifactBatch<A> result;std::string error;
    test(stageDetachedFeatureArtifacts<A>(old,now,cache,"base1","base1","base-body",{},{},{},build,inspect,{},&result,&error),"rebuild graph");
    test(result.outputs.size()==4,"four outputs");
    test(result.planning.recomputed==3&&result.planning.reused==1,"only changed branch and join recompute");
    test(result.outputs[2].artifact=="old-C","unaffected C reused");
    test(result.outputs[3].artifact.find("old-C")!=std::string::npos,"new join takes reused C");
    auto prior=result;
    auto failBuild=build;
    failBuild=[](const FeatureRecord& f,const std::vector<std::reference_wrapper<const A>>& in,A* out,std::string* token,std::string* err){
       if(f.id=="D"){if(err)*err="kernel exception";return false;}return build(f,in,out,token,err);
    };
    test(!stageDetachedFeatureArtifacts<A>(old,now,cache,"base1","base1","base-body",{},{},{},failBuild,inspect,{},&result,&error),"kernel failure refused");
    test(result.outputs[3].artifact==prior.outputs[3].artifact,"rollback leaves result untouched");
    test(!stageDetachedFeatureArtifacts<A>(old,now,cache,"base1","base1","base-body",{},{},{},build,inspect,[](std::size_t){return true;},&result,&error),"cancel refused");
    test(result.outputs[3].artifact==prior.outputs[3].artifact,"cancel atomic");
    auto malformed=cache;malformed[1].token="C_v1";
    test(!stageDetachedFeatureArtifacts<A>(old,now,malformed,"base1","base1","base-body",{},{},{},build,inspect,{},&result,&error),"reject duplicate cache tokens");
    std::vector<SourceRevision> sources={{"fixture","fixture_v1"}};
    auto ext=now;ext[2].inputs={"@source:fixture"};
    test(stageDetachedFeatureArtifacts<A>(old,ext,cache,"base1","base1","base-body",sources,sources,{{"fixture","source-shape"}},build,inspect,{},&result,&error),"named source branch accepted");
    test(result.outputs[2].artifact.find("source-shape")!=std::string::npos,"source artifact flowed into rebuilt feature");
    test(!stageDetachedFeatureArtifacts<A>(old,ext,cache,"base1","base1","base-body",sources,sources,{},build,inspect,{},&result,&error),"missing source B-rep rejected");
    std::cout<<count<<" detached rebuild assertions passed\n";
}catch(const std::exception& x){std::cerr<<x.what()<<'\n';return 1;}}
