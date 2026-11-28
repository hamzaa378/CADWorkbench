#pragma once
// Stable absolute affine relationships. Coordinates in native joint units;
// ratio carries follower-unit / leader-unit. No geometry or scene mutation.
#include "JointKeyframeRateAudit.h"
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::relations49 {
struct Anchor {double leader=0,follower=0,ratio=1;};
inline bool valid(const Anchor& a){return std::isfinite(a.leader)&&std::abs(a.leader)<=1e9&&std::isfinite(a.follower)&&std::abs(a.follower)<=1e9&&std::isfinite(a.ratio)&&std::abs(a.ratio)>=1e-9&&std::abs(a.ratio)<=1e6;}
inline bool coordinate(const Anchor& a,double leader,double minimum,double maximum,double* out){
 if(!out||!valid(a)||!std::isfinite(leader)||!std::isfinite(minimum)||!std::isfinite(maximum)||minimum>maximum)return false;
 const double next=std::fma(leader-a.leader,a.ratio,a.follower);
 if(!std::isfinite(next)||next<minimum||next>maximum)return false;*out=next;return true;
}
struct Joint {std::string id;double current=0,minimum=0,maximum=0;};
struct Link {std::string leader,follower;Anchor anchor;};
// Reusable graph for future pose solving. Roots may be overridden; followers
// cannot be directly driven. Output remains unchanged on any failure.
inline bool resolve(const std::vector<Joint>& joints,const std::vector<Link>& links,const std::map<std::string,double>& roots,std::map<std::string,double>* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 if(!output||joints.empty()||joints.size()>128||links.size()>=joints.size())return fail("Invalid joint/link inventory.");
 std::map<std::string,Joint> defs;std::map<std::string,Link> incoming;std::map<std::string,std::vector<std::string>> children;std::set<std::string> ready;std::map<std::string,double> staged;
 for(const auto& j:joints)if(j.id.empty()||!defs.emplace(j.id,j).second||!std::isfinite(j.current)||!std::isfinite(j.minimum)||!std::isfinite(j.maximum)||j.minimum>=j.maximum||j.current<j.minimum||j.current>j.maximum)return fail("Invalid joint identity or bounds.");
 for(const auto& l:links){if(l.leader==l.follower||!defs.count(l.leader)||!defs.count(l.follower)||!valid(l.anchor)||!incoming.emplace(l.follower,l).second)return fail("Invalid relation or multiple incoming links.");const auto& a=defs.at(l.leader);const auto& b=defs.at(l.follower);if(l.anchor.leader<a.minimum||l.anchor.leader>a.maximum||l.anchor.follower<b.minimum||l.anchor.follower>b.maximum)return fail("Anchor outside joint bounds.");children[l.leader].push_back(l.follower);}
 for(const auto& [id,v]:roots)if(!defs.count(id)||incoming.count(id)||!std::isfinite(v)||v<defs.at(id).minimum||v>defs.at(id).maximum)return fail("Invalid direct root coordinate.");
 for(const auto& [id,j]:defs)if(!incoming.count(id)){ready.insert(id);staged[id]=roots.count(id)?roots.at(id):j.current;}
 while(!ready.empty()){const auto id=*ready.begin();ready.erase(ready.begin());for(const auto& f:children[id]){const auto& d=defs.at(f);double v;if(!coordinate(incoming.at(f).anchor,staged.at(id),d.minimum,d.maximum,&v))return fail("Follower exceeds joint limits.");staged[f]=v;ready.insert(f);}}
 if(staged.size()!=defs.size())return fail("Cyclic motion relations.");*output=std::move(staged);if(error)error->clear();return true;
}
}
