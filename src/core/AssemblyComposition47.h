#pragma once
// Portable scene-composition and coordinated-motion contracts. A generated
// schedule is an editable collection of saved tracks, NOT a live constraint.
#include "JointKeyframeRateAudit.h"
#include "MotionRelations49.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <iterator>
#include <utility>
#include <numbers>
#include <set>
#include <string>
#include <vector>
namespace cad::composition47 {
struct Point {double x=0,y=0,z=0;};
struct Placement {Point delta;double yawDegrees=0;};
inline bool bounded(Point p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::abs(p.x)<=1e6&&std::abs(p.y)<=1e6&&std::abs(p.z)<=1e6;}
inline bool validPlacement(const Placement& p){return bounded(p.delta)&&std::abs(p.delta.x)<=100000&&std::abs(p.delta.y)<=100000&&std::abs(p.delta.z)<=100000&&std::isfinite(p.yawDegrees)&&std::abs(p.yawDegrees)<=360;}
inline Point rotate(Point p,double degrees){const double a=degrees*std::numbers::pi/180,c=std::cos(a),s=std::sin(a);return {c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
inline Point apply(Point p,const Placement& t){auto r=rotate(p,t.yawDegrees);return {r.x+t.delta.x,r.y+t.delta.y,r.z+t.delta.z};}
struct Body {std::string id,parent,definition;};
struct Forest {std::vector<std::string> order;std::size_t roots=0,definitions=0;};
inline bool forest(const std::vector<Body>& bodies,Forest* output,std::string* error=nullptr){
    auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!output||bodies.empty()||bodies.size()>500)return fail("Composition supports 1-500 source solid bodies.");
    std::map<std::string,Body> records;std::map<std::string,std::vector<std::string>> children;
    std::set<std::string> definitions,ready;
    Forest staged;
    for(const auto& b:bodies){if(b.id.empty()||!records.emplace(b.id,b).second)return fail("Missing or duplicate body identity.");if(b.definition.empty())++staged.definitions;else definitions.insert(b.definition);}
    staged.definitions+=definitions.size();
    for(const auto& b:bodies){if(b.parent.empty()){ready.insert(b.id);++staged.roots;continue;}auto p=records.find(b.parent);if(p==records.end()||b.id==b.parent||b.definition.empty()||p->second.definition.empty())return fail("A tree joint requires two existing component occurrences.");children[b.parent].push_back(b.id);}
    while(!ready.empty()){auto id=*ready.begin();ready.erase(ready.begin());staged.order.push_back(id);for(const auto& c:children[id])ready.insert(c);}
    if(staged.order.size()!=bodies.size())return fail("Cyclic component trees cannot be composed.");
    *output=std::move(staged);if(error)error->clear();return true;
}
using Key=motion::RateKeyframe;
enum class Unit {Degrees,Millimetres};
struct Drive {std::string id;Unit unit=Unit::Degrees;double current=0,minimum=0,maximum=0;std::vector<Key> keys;};
struct Relation {std::string leader,follower;double ratio=1;bool absolute=false;double leaderAnchor=0,followerAnchor=0;}; // follower units per leader unit
struct Timing {std::string joint;double start=0,scale=1;}; // absolute first key time, duration multiplier
struct Schedule {std::map<std::string,std::vector<Key>> tracks;std::vector<double> reviewTimes;double duration=0;};
inline bool schedule(const std::vector<Drive>& drives,const std::vector<Timing>& timings,const std::vector<Relation>& relations,Schedule* output,std::string* error=nullptr){
    auto fail=[&](const char* s){if(error)*error=s;return false;};
    if(!output||drives.empty()||drives.size()>128||timings.size()>128||relations.size()>127||(timings.empty()&&relations.empty()))return fail("Provide 1-128 drives and at least one timing or ratio edit.");
    std::map<std::string,Drive> defs;std::map<std::string,Relation> incoming;std::map<std::string,std::vector<std::string>> children;std::set<std::string> ready,edited;
    Schedule staged;
    auto valid=[&](const Drive& d,const std::vector<Key>& keys){motion::RateAudit audit;return motion::auditKeyframeRates(keys,d.minimum,d.maximum,&audit,error);};
    for(const auto& d:drives){if(d.id.empty()||!defs.emplace(d.id,d).second||!std::isfinite(d.current)||!std::isfinite(d.minimum)||!std::isfinite(d.maximum)||d.minimum>=d.maximum||d.current<d.minimum||d.current>d.maximum||(!d.keys.empty()&&!valid(d,d.keys)))return fail("Invalid drive identity, limits, coordinate or saved track.");if(!d.keys.empty())staged.tracks.emplace(d.id,d.keys);}
    for(const auto& t:timings){auto it=defs.find(t.joint);if(it==defs.end()||it->second.keys.empty()||!edited.insert(t.joint).second||!std::isfinite(t.start)||t.start<0||t.start>3600||!std::isfinite(t.scale)||t.scale<.001||t.scale>1000)return fail("Invalid or duplicate track timing edit.");auto keys=it->second.keys;const double base=keys.front().timeSeconds;for(auto& k:keys)k.timeSeconds=t.start+(k.timeSeconds-base)*t.scale;if(!valid(it->second,keys))return false;staged.tracks[t.joint]=std::move(keys);}
    for(const auto& r:relations){if(r.leader==r.follower||!defs.count(r.leader)||!defs.count(r.follower)||!std::isfinite(r.ratio)||std::abs(r.ratio)<1e-9||std::abs(r.ratio)>1e6||!incoming.emplace(r.follower,r).second||edited.count(r.follower))return fail("Invalid ratio, duplicate follower, or follower also has an explicit timing edit.");children[r.leader].push_back(r.follower);}
    for(const auto& [id,d]:defs)if(!incoming.count(id))ready.insert(id);
    std::size_t visited=0;
    while(!ready.empty()){auto id=*ready.begin();ready.erase(ready.begin());++visited;
        for(const auto& f:children[id]){auto leader=staged.tracks.find(id);if(leader==staged.tracks.end())return fail("A ratio root must have a saved motion track.");const auto& d=defs.at(f);const auto& r=incoming.at(f);const auto& lead=defs.at(id);const relations49::Anchor anchor{r.absolute?r.leaderAnchor:leader->second.front().coordinate,r.absolute?r.followerAnchor:d.current,r.ratio};if(anchor.leader<lead.minimum||anchor.leader>lead.maximum||anchor.follower<d.minimum||anchor.follower>d.maximum)return fail("Motion anchor outside joint limits.");std::vector<Key> keys;for(const auto& k:leader->second){double v;if(r.absolute){if(!relations49::coordinate(anchor,k.coordinate,d.minimum,d.maximum,&v))return fail("Anchored follower exceeds joint limits.");}else v=d.current+(k.coordinate-anchor.leader)*r.ratio;keys.push_back({k.timeSeconds,v});}if(!valid(d,keys))return false;staged.tracks[f]=std::move(keys);ready.insert(f);}}
    if(visited!=defs.size())return fail("Cyclic ratio relations cannot be compiled into tracks.");
    if(staged.tracks.size()>32)return fail("Whole-scene coordination supports at most 32 saved tracks per atomic edit.");
    // All distinct knots, time zero, and all interval midpoints. Never silently
    // downsample an over-budget plan. Holds before/after a track match the scene solver.
    std::set<double> times{0};for(const auto& [id,keys]:staged.tracks)for(const auto& k:keys)times.insert(k.timeSeconds);
    if(times.size()>61)return fail("Schedule exceeds 61 distinct review knots; simplify or split the cycle.");
    for(auto it=times.begin();it!=times.end();++it){staged.reviewTimes.push_back(*it);auto next=std::next(it);if(next!=times.end())staged.reviewTimes.push_back(*it+(*next-*it)/2);}
    staged.duration=*times.rbegin();*output=std::move(staged);if(error)error->clear();return true;
}
} // namespace cad::composition47
