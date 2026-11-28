#include "core/ProfileDependencies61.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace cad;
int main(){
    int assertions=0;auto check=[&](bool yes){++assertions;if(!yes)throw std::runtime_error("profile revision dependency contract failed");};
    using namespace profiledeps61;
    Bindings out{{"sentinel","old"}};const auto initial=out;
    check(!collect("owner",{},&out)&&out==initial);
    check(!collect("owner",{{"owner","t"}},&out)&&out==initial);
    check(!collect("owner",{{"a","t"},{"a","different"}},&out)&&out==initial);
    check(!collect("owner",{{"a",""}},&out)&&out==initial);
    check(!collect("owner",{{std::string(65,'x'),"t"}},&out)&&out==initial);
    check(collect("owner",{{"a","t"},{"a","t"},{"b","u"},{"c","v"}},&out)&&out.size()==3);
    auto n=node("owner",out);check(n.derived&&!n.unary&&n.primary=="a"&&n.tool=="b"&&n.additionalSources==std::vector<std::string>{"c"});
    std::mt19937 rng(61027);
    for(int trial=0;trial<1000;++trial){
        std::vector<linkedgraph::Node> nodes;nodes.push_back({"root"});
        for(int j=1;j<20;++j){
            const auto id="p"+std::to_string(j);std::vector<Reference> refs={{j==1?"root":"p"+std::to_string(j-1),"r"+std::to_string(j)}};
            refs.push_back(refs.front());if(j>2)refs.push_back({"p"+std::to_string(1+rng()%(j-2)),"extra"});
            Bindings accepted;check(collect(id,refs,&accepted));nodes.push_back(node(id,accepted));
            const auto prior=accepted;refs.push_back({refs.front().first,"conflict"});check(!collect(id,refs,&accepted)&&accepted==prior);
        }
        std::shuffle(nodes.begin(),nodes.end(),rng);std::vector<std::size_t> order;
        check(linkedgraph::plan(nodes,&order)&&order.size()==20&&nodes[order.front()].id=="root");
        std::vector<std::size_t> impacted;check(linkedgraph::affected(nodes,"root",&impacted)&&impacted.size()==20);
        std::vector<linkedgraph::RebuildWave> waves;check(linkedgraph::planAffectedWaves(nodes,{"root"},&waves)&&waves.size()==20);
        for(int i=0;i<20;++i)check(waves[i].dependencyDepth==static_cast<std::size_t>(i)&&waves[i].nodeIndices.size()==1);
        auto root=std::find_if(nodes.begin(),nodes.end(),[](const auto& item){return item.id=="root";});*root=node("root",{{"p19","cycle"}});
        const auto prior=order;check(!linkedgraph::plan(nodes,&order)&&order==prior);
    }
    std::cout<<assertions<<" assertions PASS (1000 randomized profile dependency graphs)\n";
}
