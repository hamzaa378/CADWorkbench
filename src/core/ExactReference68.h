#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
#include <set>
namespace cad::exact68 {
using Point=std::array<double,3>;
struct Segment {Point start,end;};
struct Candidate {int index=0;Segment segment;};
inline double distance(const Point& a,const Point& b){return std::hypot(std::hypot(a[0]-b[0],a[1]-b[1]),a[2]-b[2]);}
inline bool valid(const Segment& s){
    for(const auto& p:{s.start,s.end})for(double x:p)if(!std::isfinite(x)||std::abs(x)>1e9)return false;
    return distance(s.start,s.end)>1e-6;
}
// The orientation is significant: the sweep builder normalizes each edge
// to FORWARD and uses reverseFirstEdge relative to that orientation.
// Caller must supply physically distinct straight edges only. Never heal,
// choose by proximity, or resolve reversed geometry by modifying the recipe.
inline bool uniqueDirectedMatch(const Segment& prior,const std::vector<Candidate>& candidates,int* index){
    if(!index||!valid(prior)||candidates.size()>256)return false;
    constexpr double tolerance=1e-7;int match=0;std::set<int> indices;
    for(const auto& candidate:candidates){
        if(candidate.index<1||!indices.insert(candidate.index).second||!valid(candidate.segment))return false;
        if(distance(prior.start,candidate.segment.start)<=tolerance&&distance(prior.end,candidate.segment.end)<=tolerance){
            if(match)return false;match=candidate.index;
        }
    }
    if(!match)return false;*index=match;return true;
}
// A circular arc is uniquely determined by its analytic circle, signed axis,
// start, and positive parameter span. Mid/end witnesses additionally reject
// parameterization and orientation mismatches. General splines stay manual.
struct CircularArc {
    Point center,normal,start,mid,end;
    double radius=0,span=0;
};
struct ArcCandidate {int index=0;CircularArc arc;};
inline bool validArc(const CircularArc& a){
    constexpr double pi=3.14159265358979323846;
    if(!std::isfinite(a.radius)||a.radius<=1e-6||a.radius>1e9||!std::isfinite(a.span)||a.span<=1e-9||a.span>2*pi+1e-10)return false;
    for(const auto& p:{a.center,a.normal,a.start,a.mid,a.end})for(double x:p)if(!std::isfinite(x)||std::abs(x)>1e9)return false;
    if(std::abs(distance(a.normal,{0,0,0})-1)>1e-9)return false;
    // Validate that the witnesses lie on the stated analytic circle.
    for(const auto& p:{a.start,a.mid,a.end}){
        const double dot=(p[0]-a.center[0])*a.normal[0]+(p[1]-a.center[1])*a.normal[1]+(p[2]-a.center[2])*a.normal[2];
        if(std::abs(distance(p,a.center)-a.radius)>1e-6||std::abs(dot)>1e-6)return false;
    }
    // Verify directed angular witnesses, not merely circle membership.
    const Point v{a.start[0]-a.center[0],a.start[1]-a.center[1],a.start[2]-a.center[2]};
    const Point tangent{a.normal[1]*v[2]-a.normal[2]*v[1],a.normal[2]*v[0]-a.normal[0]*v[2],a.normal[0]*v[1]-a.normal[1]*v[0]};
    auto expected=[&](double theta){Point p{};for(int i=0;i<3;++i)p[i]=a.center[i]+v[i]*std::cos(theta)+tangent[i]*std::sin(theta);return p;};
    const double tol=3e-6+1e-12*a.radius;
    return distance(expected(a.span/2),a.mid)<=tol&&distance(expected(a.span),a.end)<=tol;
}
inline bool uniqueArcMatch(const CircularArc& prior,const std::vector<ArcCandidate>& candidates,int* index){
    if(!index||!validArc(prior)||candidates.size()>256)return false;
    int match=0;std::set<int> indices;
    for(const auto& c:candidates){
        if(c.index<1||!indices.insert(c.index).second||!validArc(c.arc))return false;
        const auto& a=c.arc;
        if(distance(prior.center,a.center)>1e-7||distance(prior.normal,a.normal)>1e-10||std::abs(prior.radius-a.radius)>1e-7||
           std::abs(prior.span-a.span)*std::max(prior.radius,a.radius)>1e-7||distance(prior.start,a.start)>1e-7||distance(prior.mid,a.mid)>1e-7||distance(prior.end,a.end)>1e-7)continue;
        if(match)return false;match=c.index;
    }
    if(!match)return false;*index=match;return true;
}

}
