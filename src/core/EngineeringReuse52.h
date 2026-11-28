#pragma once
#include "EngineeringEquation39.h"
#include "MotionRelations49.h"
#include <algorithm>
#include <limits>
namespace cad::reuse52 {
// Named external recipes carry identity and expressions, not cached geometry.
struct Binding {std::string alias,body,parameter,expression;};
inline bool configuration(const std::vector<equation39::Row>& live,const std::vector<Binding>& recipe,std::vector<equation39::Row>* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 if(!output||live.empty()||live.size()>256||live.size()!=recipe.size())return fail("Configuration binding count mismatch.");
 std::map<std::string,Binding> saved;for(const auto& b:recipe)if(!saved.emplace(b.alias,b).second)return fail("Duplicate configuration alias.");
 auto staged=live;for(auto& r:staged){auto i=saved.find(r.alias);if(i==saved.end()||i->second.body!=r.body||i->second.parameter!=r.parameter)return fail("Configuration binding identity mismatch.");r.expression=i->second.expression;}
 equation39::Plan plan;if(!equation39::plan(staged,&plan,error))return false;
 *output=std::move(staged);if(error)error->clear();return true;
}
struct Range {double minimum=0,maximum=0;};
// Analytic root intervals constrained by every descendant's bounds. No geometry
// or collision claim; the existing exact pose reviewer remains authoritative.
inline bool rootRanges(const std::vector<relations49::Joint>& joints,const std::vector<relations49::Link>& links,std::map<std::string,Range>* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 if(!output||joints.empty()||joints.size()>128||links.size()>=joints.size())return fail("Invalid joint/link inventory.");
 std::map<std::string,relations49::Joint> defs;std::map<std::string,std::vector<relations49::Link>> children;std::set<std::string> followers;
 for(const auto& j:joints)if(j.id.empty()||!defs.emplace(j.id,j).second||!std::isfinite(j.current)||!std::isfinite(j.minimum)||!std::isfinite(j.maximum)||j.minimum>=j.maximum||j.current<j.minimum||j.current>j.maximum||std::abs(j.minimum)>1e9||std::abs(j.maximum)>1e9)return fail("Invalid joint definition.");
 for(const auto& l:links){if(l.leader==l.follower||!defs.count(l.leader)||!defs.count(l.follower)||!relations49::valid(l.anchor)||!followers.insert(l.follower).second)return fail("Invalid motion link.");const auto& a=defs.at(l.leader);const auto& b=defs.at(l.follower);if(l.anchor.leader<a.minimum||l.anchor.leader>a.maximum||l.anchor.follower<b.minimum||l.anchor.follower>b.maximum)return fail("Anchor outside joint bounds.");children[l.leader].push_back(l);}
 std::map<std::string,Range> staged;size_t visited=0;
 struct Node{std::string id;long double slope,offset;};
 for(const auto& [id,j]:defs){if(followers.count(id))continue;long double lo=j.minimum,hi=j.maximum;std::vector<Node> queue{{id,1,0}};
  for(size_t i=0;i<queue.size();++i){const auto n=queue[i];++visited;const auto& d=defs.at(n.id);if(!std::isfinite(n.slope)||!std::isfinite(n.offset)||std::abs(n.slope)<1e-100L||std::abs(n.slope)>1e100L)return fail("Ill-conditioned motion chain.");long double a=(d.minimum-n.offset)/n.slope,b=(d.maximum-n.offset)/n.slope;if(a>b)std::swap(a,b);lo=std::max(lo,a);hi=std::min(hi,b);if(lo>hi)return fail("No common feasible root interval.");for(const auto& l:children[n.id])queue.push_back({l.follower,n.slope*l.anchor.ratio,(n.offset-l.anchor.leader)*l.anchor.ratio+l.anchor.follower});}
  double lower=static_cast<double>(lo),upper=static_cast<double>(hi);if(lower<lo)lower=std::nextafter(lower,std::numeric_limits<double>::infinity());if(upper>hi)upper=std::nextafter(upper,-std::numeric_limits<double>::infinity());if(lower>upper)return fail("No representable common root interval.");staged[id]={lower,upper};}
 if(visited!=joints.size())return fail("Cyclic motion relationships.");
 *output=std::move(staged);if(error)error->clear();return true;
}
}
