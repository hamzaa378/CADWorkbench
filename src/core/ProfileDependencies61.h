#pragma once
// Portable identity/revision guard shared by persistent profile records and future feature types.
#include <map>
#include <string>
#include <vector>
#include <utility>
#include "LinkedBodyGraph.h"
namespace cad::profiledeps61 {
using Bindings=std::map<std::string,std::string>;
using Reference=std::pair<std::string,std::string>;
inline bool collect(const std::string& owner,const std::vector<Reference>& refs,Bindings* output){
    if(!output||owner.empty()||owner.size()>64||refs.empty()||refs.size()>73)return false;
    Bindings result;
    for(const auto& [id,token]:refs){
        if(id.empty()||id==owner||id.size()>64||token.empty()||token.size()>64)return false;
        const auto [it,inserted]=result.emplace(id,token);
        if(!inserted&&it->second!=token)return false;
    }
    *output=std::move(result);return true;
}
inline linkedgraph::Node node(const std::string& owner,const Bindings& refs){
    linkedgraph::Node n;n.id=owner;n.derived=true;n.unary=true;
    for(const auto& [id,token]:refs){(void)token;
        if(n.primary.empty())n.primary=id;
        else if(n.tool.empty()){n.tool=id;n.unary=false;}
        else n.additionalSources.push_back(id);
    }
    return n;
}
}
