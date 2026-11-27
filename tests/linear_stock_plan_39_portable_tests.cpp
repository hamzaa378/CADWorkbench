#include "core/LinearStockPlan39.h"
#include <iostream>
#include <stdexcept>
#include <random>
using namespace cad::cut39;
int checks=0;void req(bool b){++checks;if(!b)throw std::runtime_error("cut plan assertion "+std::to_string(checks));}
void audit(const Plan& p,const std::vector<Demand>& ds){
    std::map<std::pair<std::string,std::string>,std::pair<Um,int>> expected;for(auto& d:ds)expected[{d.group,d.part}]={d.length,d.quantity};
    std::set<std::tuple<std::string,std::string,int>> seen;Um net=0,remaining=0;std::size_t pieces=0;std::map<std::string,int> numbers;
    for(auto& bar:p.bars){req(bar.index==++numbers[bar.group]);Um cursor=p.trim;for(auto& pc:bar.pieces){auto k=std::make_pair(bar.group,pc.part);req(expected.contains(k));req(pc.length==expected[k].first&&pc.occurrence>=1&&pc.occurrence<=expected[k].second);req(seen.emplace(bar.group,pc.part,pc.occurrence).second);req(pc.start==cursor);cursor+=pc.length+p.kerf;net+=pc.length;++pieces;}req(cursor+bar.remainder+p.trim==p.stock&&bar.remainder>=0);remaining+=bar.remainder;}
    int qty=0;for(auto& d:ds)qty+=d.quantity;req(pieces==p.pieces&&pieces==static_cast<std::size_t>(qty));req(net==p.net&&remaining==p.remaining);req(p.bars.size()>=p.lowerBound);req(p.net+p.pieces*p.kerf+2*p.trim*p.bars.size()+p.remaining==p.stock*p.bars.size());
}
int main(){Plan p;std::vector<Demand> ds{{"RHS","Long",1200000,4},{"RHS","Short",800000,4},{"RHS","Upright",900000,4},{"AL","Long",1200000,1}};req(plan(6000000,3000,10000,ds,&p));audit(p,ds);req(p.bars.size()==3);const auto prev=p.bars.size();req(!plan(1000,0,0,ds,&p)&&p.bars.size()==prev);req(!plan(6000000,3000,10000,{{"RHS","x",5977001,1}},&p));req(!plan(6000000,3000,10000,{{"RHS","x",1,2001}},&p));req(!plan(6000000,3000,10000,{{"RHS","x",1000,1},{"RHS","x",2000,1}},&p));req(!plan(6000000,3000,3000000,ds,&p));req(plan(6000000,3000,10000,{{"RHS","x",5977000,1}},&p)&&p.bars[0].remainder==0);
    std::mt19937 rng(39);for(int i=0;i<300;++i){ds.clear();for(int j=0;j<10;++j)ds.push_back({"group"+std::to_string(j%3),"part"+std::to_string(j),10000+static_cast<Um>(rng()%2000000),1+static_cast<int>(rng()%6)});req(plan(6000000,3000,10000,ds,&p));audit(p,ds);auto saved=p;std::reverse(ds.begin(),ds.end());req(plan(6000000,3000,10000,ds,&p));req(p.bars.size()==saved.bars.size());for(std::size_t b=0;b<p.bars.size();++b){req(p.bars[b].group==saved.bars[b].group&&p.bars[b].remainder==saved.bars[b].remainder);for(std::size_t j=0;j<p.bars[b].pieces.size();++j)req(p.bars[b].pieces[j].part==saved.bars[b].pieces[j].part&&p.bars[b].pieces[j].start==saved.bars[b].pieces[j].start);}}
    std::cout<<checks<<" linear stock planning assertions passed\n";
}
