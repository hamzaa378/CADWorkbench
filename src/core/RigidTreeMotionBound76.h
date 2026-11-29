#pragma once
#include "TranslationMotionBound76.h"
#include "SimultaneousProximity.h"
#include <array>
#include <map>
#include <set>
#include <string>
#include <numbers>
namespace cad::motion76 {
enum class Kind {Root,Fixed,Prismatic,Revolute};
using Vec=std::array<double,3>;
struct Node {std::string id,parent;Kind kind=Kind::Root;cad::proximity::Bounds bounds;Vec jointOrigin{};double axisLength=1,current=0;std::vector<Key> keys;};
struct TreeBound {double relativeSpeed=0;std::map<std::string,double> bodySpeeds;};
inline double distance(Vec a,Vec b){return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);}
// For every body, use the enclosing box's farthest corner and walk its
// joint ancestors. A revolute motion preserves distance to its joint origin;
// a prismatic motion can add at most its full coordinate excursion. Adjacent
// joint-origin separations obey the same triangle bound. This gives an
// upper bound on the instantaneous radius at EVERY pose of a rigid tree,
// independent of how sparsely the motion is sampled.
inline bool rigidTreeSpeed(const std::vector<Node>& nodes,TreeBound* out){
    if(!out||nodes.size()<2||nodes.size()>500)return false;
    struct Rate {double speed=0,excursion=0;};
    std::map<std::string,const Node*> byId;std::map<std::string,Rate> rates;bool anyTrack=false;
    for(const auto& n:nodes){
        if(n.id.empty()||!byId.emplace(n.id,&n).second||!cad::proximity::valid(n.bounds)||(n.kind==Kind::Root)!=n.parent.empty()||n.id==n.parent)return false;
        const auto& b=n.bounds;for(double v:{b.x0,b.y0,b.z0,b.x1,b.y1,b.z1,n.jointOrigin[0],n.jointOrigin[1],n.jointOrigin[2],n.current})if(!std::isfinite(v)||std::abs(v)>1e9)return false;
        if((n.kind==Kind::Prismatic||n.kind==Kind::Revolute)&&(!std::isfinite(n.axisLength)||std::abs(n.axisLength-1.)>1e-8))return false;
        Rate rate;
        if(!n.keys.empty()){
            anyTrack=true;if((n.kind!=Kind::Prismatic&&n.kind!=Kind::Revolute)||n.keys.size()<2||n.keys.size()>200)return false;
            for(size_t i=0;i<n.keys.size();++i){const auto& k=n.keys[i];if(!std::isfinite(k.time)||k.time<0||k.time>3600||!std::isfinite(k.coordinate)||std::abs(k.coordinate)>1e6)return false;
                if(n.kind==Kind::Prismatic)rate.excursion=std::max(rate.excursion,std::abs(k.coordinate-n.current)*n.axisLength);
                if(i){const auto& p=n.keys[i-1];if(k.time<=p.time)return false;const double v=std::abs(k.coordinate-p.coordinate)/(k.time-p.time);if(!std::isfinite(v))return false;rate.speed=std::max(rate.speed,v);}}
            rate.speed*=n.kind==Kind::Revolute?std::numbers::pi/180.:n.axisLength;
        }rates.emplace(n.id,rate);
    }
    if(!anyTrack)return false;
    TreeBound result;double largest=0,second=0;
    for(const auto& body:nodes){
        const Node* cursor=&body;double radius=0,speed=0;std::set<std::string> visited;
        if(cursor->kind!=Kind::Root){const auto& b=body.bounds;const auto& o=cursor->jointOrigin;
            radius=std::hypot(std::max(std::abs(b.x0-o[0]),std::abs(b.x1-o[0])),std::max(std::abs(b.y0-o[1]),std::abs(b.y1-o[1])),std::max(std::abs(b.z0-o[2]),std::abs(b.z1-o[2])));}
        while(cursor->kind!=Kind::Root){
            if(!visited.insert(cursor->id).second||!byId.count(cursor->parent))return false;
            const auto& rate=rates.at(cursor->id);radius+=rate.excursion;
            if(cursor->kind==Kind::Prismatic)speed+=rate.speed;
            if(cursor->kind==Kind::Revolute)speed+=rate.speed*radius;
            const auto* parent=byId.at(cursor->parent);if(parent->kind!=Kind::Root)radius+=distance(cursor->jointOrigin,parent->jointOrigin);
            cursor=parent;
        }
        if(!std::isfinite(speed)||speed>5e14)return false;
        result.bodySpeeds.emplace(body.id,speed);
        if(speed>=largest){second=largest;largest=speed;}else second=std::max(second,speed);
    }
    const double sum=largest+second;
    result.relativeSpeed=sum==0?0:std::nextafter(sum*(1.+1e-9),std::numeric_limits<double>::infinity());
    if(!std::isfinite(result.relativeSpeed))return false;*out=std::move(result);return true;
}
}
