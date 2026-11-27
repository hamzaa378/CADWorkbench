#pragma once
// Sprint 29: deterministic multi-branch articulated FK from saved zero poses.
// Generates coherent world frames at authored motion samples. These frames may
// be fed to native exact interference review, but DO NOT certify clearance:
// bounded surface speed and independent geometric validation remain required.
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::pose29 {
struct Vec {double x=0,y=0,z=0;};
struct Rigid {
    std::array<double,9> r{{1,0,0,0,1,0,0,0,1}};
    Vec t;
};
inline Vec apply(const Rigid& a,Vec b){
    return {a.r[0]*b.x+a.r[1]*b.y+a.r[2]*b.z+a.t.x,
            a.r[3]*b.x+a.r[4]*b.y+a.r[5]*b.z+a.t.y,
            a.r[6]*b.x+a.r[7]*b.y+a.r[8]*b.z+a.t.z};
}
inline Rigid compose(const Rigid& a,const Rigid& b){
    Rigid out;out.t=apply(a,b.t);
    for(int i=0;i<3;++i)for(int j=0;j<3;++j){
        double value=0;
        for(int k=0;k<3;++k)value+=a.r[3*i+k]*b.r[3*k+j];
        out.r[3*i+j]=value;
    }
    return out;
}
inline bool rigid(const Rigid& pose){
    for(double value:pose.r)if(!std::isfinite(value))return false;
    if(!std::isfinite(pose.t.x)||!std::isfinite(pose.t.y)||!std::isfinite(pose.t.z))return false;
    for(int i=0;i<3;++i)for(int j=0;j<3;++j){
        double dot=0;
        for(int k=0;k<3;++k)dot+=pose.r[3*k+i]*pose.r[3*k+j];
        if(std::abs(dot-(i==j?1.0:0.0))>1e-7)return false;
    }
    const auto& r=pose.r;
    const double det=r[0]*(r[4]*r[8]-r[5]*r[7])-
                     r[1]*(r[3]*r[8]-r[5]*r[6])+
                     r[2]*(r[3]*r[7]-r[4]*r[6]);
    return std::abs(det-1)<1e-7;
}
enum class JointType { Fixed, Revolute, Prismatic };
struct Joint {
    std::string parent,child;
    JointType kind=JointType::Fixed;
    Rigid zeroChildInParent;
    Vec pivotParent,axisParent{0,0,1};
    double minimum=0,maximum=0; // radians or millimetres
    std::vector<std::pair<double,double>> keyframes; // seconds, coordinate
};
struct Sample {double timeSeconds=0;std::map<std::string,Rigid> world;};
struct Replay {std::vector<Sample> samples;std::vector<std::string> traversal;
               bool collisionCertified=false;};
inline bool plan(const std::vector<std::string>& bodies,const std::string& grounded,
                 const Rigid& rootWorld,const std::vector<Joint>& joints,
                 const std::vector<double>& sampleTimes,Replay* output,
                 std::string* error=nullptr){
    const auto fail=[&](const std::string& message){if(error)*error=message;return false;};
    if(!output||bodies.empty()||bodies.size()>128||joints.size()+1!=bodies.size()||
       sampleTimes.size()<2||sampleTimes.size()>512||!rigid(rootWorld))
        return fail("Unsupported body/joint/sample inventory or invalid root pose.");
    std::set<std::string> bodyIds;
    for(const auto& body:bodies)
        if(body.empty()||body.size()>128||!bodyIds.insert(body).second)
            return fail("Missing or duplicate component identity.");
    if(!bodyIds.contains(grounded))return fail("Grounded component is absent.");
    for(std::size_t i=0;i<sampleTimes.size();++i){
        if(!std::isfinite(sampleTimes[i])||sampleTimes[i]<0||sampleTimes[i]>1e10||
           (i&&sampleTimes[i]<=sampleTimes[i-1]))
            return fail("Motion sample times must increase strictly.");
    }
    std::map<std::string,const Joint*> incoming;
    std::map<std::string,std::vector<const Joint*>> children;
    for(const auto& joint:joints){
        if(!bodyIds.contains(joint.parent)||!bodyIds.contains(joint.child)||
           joint.parent==joint.child||joint.child==grounded||
           !incoming.emplace(joint.child,&joint).second||
           !rigid(joint.zeroChildInParent))
            return fail("Invalid or overconstrained component connection.");
        if(!std::isfinite(joint.minimum)||!std::isfinite(joint.maximum)||
           joint.minimum>joint.maximum||!std::isfinite(joint.pivotParent.x)||
           !std::isfinite(joint.pivotParent.y)||!std::isfinite(joint.pivotParent.z)||
           !std::isfinite(joint.axisParent.x)||!std::isfinite(joint.axisParent.y)||
           !std::isfinite(joint.axisParent.z))
            return fail("Invalid joint coordinates, frame or limits.");
        const double axisLength=std::hypot(joint.axisParent.x,
                          joint.axisParent.y,joint.axisParent.z);
        if(joint.kind!=JointType::Fixed&&std::abs(axisLength-1)>1e-7)
            return fail("Moving joint requires a normalized parent-local axis.");
        if(joint.keyframes.empty()||joint.keyframes.size()>512)
            return fail("Every joint requires explicitly authored keyframes.");
        for(std::size_t k=0;k<joint.keyframes.size();++k){
            const auto [time,value]=joint.keyframes[k];
            if(!std::isfinite(time)||!std::isfinite(value)||time<0||time>1e10||
               value<joint.minimum-1e-10||value>joint.maximum+1e-10||
               (joint.kind==JointType::Fixed&&std::abs(value)>1e-10)||
               (k&&time<=joint.keyframes[k-1].first))
                return fail("Non-monotonic or out-of-limit joint motion.");
        }
        if(joint.keyframes.front().first>sampleTimes.front()||
           joint.keyframes.back().first<sampleTimes.back())
            return fail("Joint keyframes do not cover complete sample interval.");
        children[joint.parent].push_back(&joint);
    }
    for(auto& [_,links]:children)
        std::sort(links.begin(),links.end(),[](const Joint* a,const Joint* b){return a->child<b->child;});
    std::vector<std::string> order{grounded};
    for(std::size_t k=0;k<order.size();++k){
        for(const auto* link:children[order[k]]){
            if(std::find(order.begin(),order.end(),link->child)!=order.end())
                return fail("Component joint cycle detected.");
            order.push_back(link->child);
        }
    }
    if(order.size()!=bodyIds.size())return fail("Disconnected/cyclic assembly graph.");
    const auto valueAt=[](const Joint& joint,double time){
        const auto& keys=joint.keyframes;
        if(time<=keys.front().first)return keys.front().second;
        if(time>=keys.back().first)return keys.back().second;
        const auto it=std::upper_bound(keys.begin(),keys.end(),time,
                 [](double t,const auto& kv){return t<kv.first;});
        const auto& right=*it;const auto& left=*(it-1);
        return left.second+(right.second-left.second)*
                ((time-left.first)/(right.first-left.first));
    };
    Replay result;result.traversal=order;
    result.samples.reserve(sampleTimes.size());
    for(double time:sampleTimes){
        Sample sample;sample.timeSeconds=time;
        sample.world.emplace(grounded,rootWorld);
        for(std::size_t k=1;k<order.size();++k){
            const auto& joint=*incoming.at(order[k]);
            const double q=valueAt(joint,time);
            Rigid motion;
            const auto axis=joint.axisParent;
            if(joint.kind==JointType::Prismatic){
                motion.t={axis.x*q,axis.y*q,axis.z*q};
            }else if(joint.kind==JointType::Revolute){
                const double c=std::cos(q),s=std::sin(q),u=1-c;
                const double x=axis.x,y=axis.y,z=axis.z;
                motion.r={{c+x*x*u,x*y*u-z*s,x*z*u+y*s,
                           y*x*u+z*s,c+y*y*u,y*z*u-x*s,
                           z*x*u-y*s,z*y*u+x*s,c+z*z*u}};
                const auto turn=apply(motion,joint.pivotParent);
                motion.t={joint.pivotParent.x-turn.x,
                          joint.pivotParent.y-turn.y,
                          joint.pivotParent.z-turn.z};
            }
            sample.world.emplace(joint.child,
                compose(sample.world.at(joint.parent),
                        compose(motion,joint.zeroChildInParent)));
        }
        result.samples.push_back(std::move(sample));
    }
    *output=std::move(result);
    if(error)error->clear();
    return true;
}
} // namespace cad::pose29
