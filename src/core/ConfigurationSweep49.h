#pragma once
// Independent variants evaluated against the original named dimensions.
// No cumulative edits. A caller may run detached kernel preview per variant.
#include "EngineeringEquation39.h"
#include <charconv>
#include <limits>
namespace cad::sweep49 {
struct Variant {double input=0;std::vector<equation39::Row> rows;equation39::Plan plan;};
inline bool prepare(const std::vector<equation39::Row>& baseline,const std::string& alias,const std::vector<double>& values,std::vector<Variant>* output,std::string* error=nullptr){
 auto fail=[&](const std::string& s){if(error)*error=s;return false;};
 if(!output||baseline.empty()||baseline.size()>256||values.size()<2||values.size()>12)return fail("Choose 2-12 variants and 1-256 independent bindings.");
 std::size_t index=baseline.size();for(size_t i=0;i<baseline.size();++i)if(baseline[i].alias==alias){if(index!=baseline.size())return fail("Duplicate sweep alias.");index=i;}
 if(index==baseline.size()||!baseline[index].expression.empty())return fail("Sweep an independent alias with a blank worksheet expression.");
 std::set<double> seen;std::vector<Variant> staged;
 for(double v:values){if(!equation39::validValue(baseline[index].parameter,v)||!seen.insert(v).second)return fail("Invalid or repeated sweep value.");char buf[64];auto r=std::to_chars(buf,buf+sizeof(buf),v,std::chars_format::general,std::numeric_limits<double>::max_digits10);if(r.ec!=std::errc{})return fail("Unable to format sweep value.");Variant item;item.input=v;item.rows=baseline;item.rows[index].expression=std::string(buf,r.ptr)+(baseline[index].parameter=="hole_pattern_count"?"":" mm");std::string issue;if(!equation39::plan(item.rows,&item.plan,&issue))return fail("Variant "+item.rows[index].expression+": "+issue);staged.push_back(std::move(item));}
 *output=std::move(staged);if(error)error->clear();return true;
}
}
