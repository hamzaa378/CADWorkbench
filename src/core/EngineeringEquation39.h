#pragma once
// Cross-body equation worksheet. Explicit reviewed batches, not persistent live links.
#include "ParametricStudy.h"
#include <cmath>
#include <set>
#include <utility>

namespace cad::equation39 {
struct Row {
    std::string alias,body,parameter,expression;
    double current=0;
};
using Changes=std::map<std::string,std::map<std::string,double>>;
struct Plan { Changes changes; std::map<std::string,study::Quantity> values; };
inline bool aliasValid(const std::string& s){
    if(s.size()<3||s.size()>80||s.rfind("p_",0)!=0)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return false;
    return true;
}
inline bool validValue(const std::string& key,double value){
    if(!std::isfinite(value)||std::abs(value)>1e6)return false;
    if(key=="hole_pattern_count")return value>=2&&value<=100&&std::floor(value)==value;
    if(key=="origin_x"||key=="origin_y"||key=="hole_x"||key=="hole_y")return true;
    return value>1e-5;
}
inline bool plan(const std::vector<Row>& rows,Plan* output,std::string* error=nullptr){
    auto fail=[&](const std::string& e){if(error)*error=e;return false;};
    if(!output||rows.empty()||rows.size()>256)return fail("Choose 1-256 independent dimension bindings.");
    std::map<std::string,study::Quantity> baseline;
    std::map<std::string,study::Dimension> expected;
    std::map<std::string,std::string> edits;
    std::set<std::pair<std::string,std::string>> bindings;
    std::set<std::string> bodies;
    for(const auto& r:rows){
        if(!aliasValid(r.alias)||r.body.empty()||r.body.size()>128||r.parameter.empty()||r.parameter.size()>80||!validValue(r.parameter,r.current)||r.expression.size()>256||!bindings.emplace(r.body,r.parameter).second||baseline.contains(r.alias))return fail("Invalid or duplicate binding: "+r.alias);
        bodies.insert(r.body);
        auto unit=r.parameter=="hole_pattern_count"?study::scalar:study::length;
        baseline.emplace(r.alias,study::Quantity{r.current,unit});expected.emplace(r.alias,unit);
        if(!r.expression.empty())edits.emplace(r.alias,r.expression);
    }
    if(bodies.size()>12)return fail("At most 12 source bodies per worksheet.");
    if(edits.empty())return fail("Enter at least one proposed equation.");
    Plan result;std::string issue;
    if(!study::evaluateParameterExpressions(baseline,edits,expected,&result.values,&issue))return fail(issue);
    for(const auto& r:rows){
        const double v=result.values.at(r.alias).value;
        if(!validValue(r.parameter,v))return fail("Dimension outside permitted range: "+r.alias);
        if(edits.contains(r.alias)&&v!=r.current)result.changes[r.body][r.parameter]=v;
    }
    *output=std::move(result);if(error)error->clear();return true;
}
} // namespace cad::equation39
