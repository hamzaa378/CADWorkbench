#include "core/AtomicRegeneration31.h"
#include <iostream>
#include <stdexcept>
using namespace cad::atomic31;
using cad::incremental30::Node;
using cad::incremental30::CacheEntry;
static int checks=0;
static void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
int main(){try{
    std::vector<Node> nodes={{"base","a",{},128,true},{"a","a",{"base"},128,true},
        {"b","a",{"a"},128,true},{"branch","a",{"base"},128,true}};
    std::vector<CacheEntry> inventory;
    std::map<std::string,Artifact> cache;
    for(const auto& n:nodes){inventory.push_back({n.id,n.revision,64,1,false});
        cache[n.id]={n.id,n.revision,"trusted-shape-output",64};}
    std::map<std::string,Artifact> output={{"sentinel",{"sentinel","x","old",1}}};
    Receipt receipt;std::string error;bool cancelled=false;int built=0;
    Builder good=[&](const Node& n,const auto& inputs,Artifact* shape,std::string*){
        ++built;
        for(const auto& parent:n.parents)if(!inputs.contains(parent))return false;
        *shape={n.id,n.revision,"checked-kernel-history",96};return true;};
    check(execute(nodes,{"a"},inventory,cache,2048,&cancelled,good,&output,&receipt,&error),"atomic commit failed");
    check(receipt.committed&&receipt.rebuilt==std::vector<std::string>({"a","b"}),"dependency rebuild wrong");
    check(receipt.reused.size()==2&&receipt.retainedBytes==128,"unaffected cache unexpectedly rebuilt");
    check(output.size()==4&&output.at("branch").provenance=="trusted-shape-output","cache publication wrong");
    check(built==2,"wrong number of kernel calls");
    const auto previous=output;const auto receiptBefore=receipt;
    built=0;
    Builder failSecond=[&](const Node& n,const auto&,Artifact* artifact,std::string* reason){
        if(n.id=="b"){*reason="kernel invalid solid";return false;}
        *artifact={n.id,n.revision,"checked-kernel-history",96};return true;};
    check(!execute(nodes,{"a"},inventory,cache,2048,&cancelled,failSecond,&output,&receipt,&error),"failed dependent published");
    check(output==previous&&receipt.rebuilt==receiptBefore.rebuilt,"rollback changed published state");
    cancelled=true;
    check(!execute(nodes,{"a"},inventory,cache,2048,&cancelled,good,&output,&receipt,&error),"cancelled rebuild committed");
    check(output==previous&&receipt.committed,"cancel changed state");cancelled=false;
    Builder oversized=[](const Node& n,const auto&,Artifact* artifact,std::string*){
        *artifact={n.id,n.revision,"checked",150};return true;};
    check(!execute(nodes,{"a"},inventory,cache,2048,&cancelled,oversized,&output,&receipt,&error),"estimate violation accepted");
    Builder wrong=[](const Node& n,const auto&,Artifact* artifact,std::string*){
        *artifact={"not-"+n.id,n.revision,"checked",20};return true;};
    check(!execute(nodes,{"a"},inventory,cache,2048,&cancelled,wrong,&output,&receipt,&error),"wrong artifact accepted");
    auto untrusted=cache;untrusted["base"].provenance.clear();
    check(!execute(nodes,{"a"},inventory,untrusted,2048,&cancelled,good,&output,&receipt,&error),"untrusted cache accepted");
    std::vector<Node> longHistory;std::vector<CacheEntry> old;
    std::map<std::string,Artifact> available;
    for(int i=0;i<512;++i){
        Node n; n.id="f"+std::to_string(i);n.revision="r2";n.estimatedBytes=64;
        if(i)n.parents={"f"+std::to_string(i-1)};
        longHistory.push_back(n);
        if(i<250){old.push_back({n.id,n.revision,32,(std::size_t)i,false});
            available.emplace(n.id,Artifact{n.id,n.revision,"checked",32});}
    }
    Receipt large;std::map<std::string,Artifact> committed;
    Builder create=[](const Node& n,const auto&,Artifact* target,std::string*){
        *target={n.id,n.revision,"kernel-checked",64};return true;};
    check(execute(longHistory,{"f250"},old,available,65536,&cancelled,create,&committed,&large,&error),"long history failed");
    check(large.rebuilt.size()==262&&large.reused.size()==250&&committed.size()==512,"long dependency chain wrong");
    check(large.stagedBytes+large.retainedBytes<=65536,"actual memory budget exceeded");
    std::cout<<"PASS Sprint31 atomic execution: "<<checks<<" assertions, 512-feature history\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}}
