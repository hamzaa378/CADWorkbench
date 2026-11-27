#pragma once
// Deterministic one-dimensional stock planning. Integer micrometres avoid
// floating point capacity errors. One kerf per piece (conservative), separate
// end trim on both ends. Groups are explicit profile/material stock codes.
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::cut39 {
using Um=std::int64_t;
struct Demand {std::string group,part;Um length=0;int quantity=0;};
struct Piece {std::string part;int occurrence=0;Um length=0,start=0;};
struct Bar {std::string group;int index=0;std::vector<Piece> pieces;Um remainder=0;};
struct Plan {std::vector<Bar> bars;Um stock=0,kerf=0,trim=0,net=0,remaining=0;std::size_t lowerBound=0,pieces=0;};
inline bool plan(Um stock,Um kerf,Um trim,const std::vector<Demand>& demand,Plan* output,std::string* error=nullptr){
    auto fail=[&](const std::string& e){if(error)*error=e;return false;};
    if(!output||stock<1000||stock>1000000000||kerf<0||trim<0||trim>=stock/2||kerf>=stock-2*trim||demand.empty()||demand.size()>500)return fail("Invalid stock, kerf, trim or demand limits.");
    const Um capacity=stock-2*trim;std::map<std::string,std::vector<Piece>> groups;std::set<std::pair<std::string,std::string>> keys;Plan result;result.stock=stock;result.kerf=kerf;result.trim=trim;
    for(const auto& d:demand){
        if(d.group.empty()||d.group.size()>80||d.part.empty()||d.part.size()>80||!keys.emplace(d.group,d.part).second||d.length<=0||d.length>capacity-kerf||d.quantity<1||d.quantity>2000||result.pieces+d.quantity>2000)return fail("Invalid, duplicate or oversize demand: "+d.part);
        result.pieces+=d.quantity;for(int i=1;i<=d.quantity;++i)groups[d.group].push_back({d.part,i,d.length,0});result.net+=d.length*d.quantity;
    }
    for(auto& [group,pieces]:groups){
        std::sort(pieces.begin(),pieces.end(),[](const Piece& a,const Piece& b){if(a.length!=b.length)return a.length>b.length;if(a.part!=b.part)return a.part<b.part;return a.occurrence<b.occurrence;});
        std::vector<Bar> bars;Um required=0;
        for(auto p:pieces){const Um used=p.length+kerf;required+=used;std::size_t best=bars.size();for(std::size_t i=0;i<bars.size();++i)if(bars[i].remainder>=used&&(best==bars.size()||bars[i].remainder<bars[best].remainder))best=i;
            if(best==bars.size())bars.push_back({group,static_cast<int>(bars.size()+1),{},capacity});
            auto& b=bars[best];p.start=trim+capacity-b.remainder;b.pieces.push_back(std::move(p));b.remainder-=used;
        }
        result.lowerBound+=static_cast<std::size_t>((required+capacity-1)/capacity);
        for(auto& b:bars){result.remaining+=b.remainder;result.bars.push_back(std::move(b));}
    }
    *output=std::move(result);if(error)error->clear();return true;
}
} // namespace cad::cut39
