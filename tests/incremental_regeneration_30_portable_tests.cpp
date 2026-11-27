#include "core/IncrementalRegeneration30.h"
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace cad::incremental30;
namespace {int count=0;void check(bool ok,const char* why){++count;if(!ok)throw std::runtime_error(why);}}
int main(){try{
 std::vector<Node> tree;
 for(int i=0;i<1000;++i){Node n;n.id="f"+std::to_string(i);n.revision="r1";
   if(i){n.parents={"f"+std::to_string(i-1)};}
   n.estimatedBytes=1024;n.cached=i<200;tree.push_back(n);}
 std::vector<CacheEntry> cached;
 for(int i=0;i<200;++i)cached.push_back({tree[i].id,"r1",1024,(std::size_t)i,false});
 Plan out;bool stop=false;std::string reason;
 check(plan(tree,{"f100"},cached,16*1024,&stop,&out,&reason),"long-DAG planning failed");
 check(out.ready&&out.rebuildOrder.size()==900&&out.rebuildOrder.front()=="f100"&&
       out.rebuildOrder.back()=="f999","dependency closure incorrect");
 check(out.estimatedPeakBytes<=16*1024,"cache budget exceeded");
 check(out.keepCache.size()==15,"incorrect LRU eviction count");
 check(out.evictCache.size()==185,"stale and old cache not evicted");
 const auto before=out;
 stop=true;check(!plan(tree,{"f10"},cached,16*1024,&stop,&out),"cancel ignored");
 check(out.rebuildOrder==before.rebuildOrder,"cancel mutated existing plan");stop=false;
 tree[1].parents={"f2"};
 check(!plan(tree,{"f100"},cached,16*1024,&stop,&out),"dependency cycle accepted");
 check(out.rebuildOrder==before.rebuildOrder,"cycle mutated existing plan");
 tree[1].parents={"f0"};tree[10].parents={"missing"};
 check(!plan(tree,{"f100"},cached,16*1024,&stop,&out),"missing source accepted");
 tree[10].parents={"f9"};
 cached[0].pinned=true;cached[1].pinned=true;
 check(plan(tree,{"f100"},cached,16*1024,&stop,&out),"bounded pinned cache rejected");
 check(out.estimatedPeakBytes<=16*1024,"bounded pinned memory exceeded");
 for(int i=0;i<200;++i)cached[i].pinned=true;
 check(!plan(tree,{"f100"},cached,16*1024,&stop,&out),"unbounded pinned cache accepted");
 // Independent, disjoint branches must not be invalidated by an unrelated edit.
 std::vector<Node> branches={{"root","r1",{},100,false},
   {"a","r1",{"root"},100,false},{"b","r1",{"root"},100,false},
   {"a1","r1",{"a"},100,false},{"b1","r1",{"b"},100,false}};
 check(plan(branches,{"a"},{},1000,&stop,&out),"branch planning failed");
 check(out.rebuildOrder==std::vector<std::string>({"a","a1"}),"unaffected branch recomputed");
 std::cout<<"PASS Sprint30 incremental DAG: "<<count<<" invariants, 1000-feature stress\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
