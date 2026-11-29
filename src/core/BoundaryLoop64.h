#pragma once
#include <array>
#include <cmath>
#include <vector>
#include <algorithm>
#include <utility>
#include <cstddef>
#include <limits>
namespace cad::boundary64 {
using Point=std::array<double,3>;
struct Ends {Point start,end;};
inline double distance(const Point& a,const Point& b){return std::hypot(std::hypot(a[0]-b[0],a[1]-b[1]),a[2]-b[2]);}
struct EndpointIssue {
    size_t edge=0; bool end=false; size_t matches=0;
    double nearest=std::numeric_limits<double>::infinity();
};
// Report every unmatched or multiply matched endpoint, without healing.
// Indices are zero-based offsets in the original selection.
inline bool endpointIssues(const std::vector<Ends>& input,double tolerance,std::vector<EndpointIssue>* output){
    if(!output||input.size()<3||input.size()>16||!std::isfinite(tolerance)||tolerance<1e-9||tolerance>1e-4)return false;
    for(const auto& e:input){
        for(const auto& p:{e.start,e.end})for(double v:p)if(!std::isfinite(v)||std::abs(v)>1e9)return false;
        if(distance(e.start,e.end)<=tolerance)return false;
    }
    std::vector<EndpointIssue> issues;
    for(size_t i=0;i<input.size();++i)for(bool last:{false,true}){
        EndpointIssue issue{i,last};const auto& p=last?input[i].end:input[i].start;
        for(size_t j=0;j<input.size();++j)if(i!=j)for(const auto& q:{input[j].start,input[j].end}){
            const double d=distance(p,q);issue.nearest=std::min(issue.nearest,d);if(d<=tolerance)++issue.matches;
        }
        if(issue.matches!=1)issues.push_back(issue);
    }
    *output=std::move(issues);return true;
}
// Ordered simple topological loop; no gap healing or
// surface intersection claim. Kernel independently validates the patch.
inline bool closed(const std::vector<Ends>& edges,double tolerance){
    if(edges.size()<3||edges.size()>16||!std::isfinite(tolerance)||tolerance<1e-9||tolerance>1e-4)return false;
    for(const auto& e:edges){for(auto p:{e.start,e.end})for(double v:p)if(!std::isfinite(v)||std::abs(v)>1e9)return false;if(distance(e.start,e.end)<=tolerance)return false;}
    for(size_t i=0;i<edges.size();++i){if(distance(edges[i].end,edges[(i+1)%edges.size()].start)>tolerance)return false;for(size_t j=i+1;j<edges.size();++j)if(distance(edges[i].start,edges[j].start)<=tolerance)return false;}
    return true;
}
// Reorient each ordered edge to match its predecessor; try both first-edge
// directions, rejecting ambiguous loops. Output unchanged on failure.
inline bool orient(const std::vector<Ends>& input,double tolerance,std::vector<bool>* reversed){
    if(!reversed||input.size()<3||input.size()>16||!std::isfinite(tolerance)||tolerance<1e-9||tolerance>1e-4)return false;
    std::vector<bool> result;int count=0;
    for(bool first:{false,true}){auto loop=input;std::vector<bool> flags(input.size(),false);flags[0]=first;if(first)std::swap(loop[0].start,loop[0].end);bool ok=true;
        for(size_t i=1;i<loop.size();++i){const bool forward=distance(loop[i-1].end,loop[i].start)<=tolerance,backward=distance(loop[i-1].end,loop[i].end)<=tolerance;if(forward==backward){ok=false;break;}if(backward){flags[i]=true;std::swap(loop[i].start,loop[i].end);}}
        if(ok&&closed(loop,tolerance)){++count;result=flags;}}
    if(count!=1)return false;*reversed=std::move(result);return true;
}
// AIS selection enumeration is not a reliable cyclic wire order. Reconstruct
// a single cycle from the endpoints, without healing or guessing any pairing.
// Each endpoint must have exactly one matching endpoint on a DIFFERENT edge.
// Output is unchanged on rejection; indices refer to the original edges.
inline bool orderSimpleLoop(const std::vector<Ends>& input,double tolerance,std::vector<size_t>* order){
    if(!order||input.size()<3||input.size()>16||!std::isfinite(tolerance)||tolerance<1e-9||tolerance>1e-4)return false;
    const size_t n=input.size();
    std::vector<Point> points;points.reserve(2*n);
    for(const auto& e:input){
        for(const auto& p:{e.start,e.end}){for(double v:p)if(!std::isfinite(v)||std::abs(v)>1e9)return false;points.push_back(p);}
        if(distance(e.start,e.end)<=tolerance)return false;
    }
    std::vector<size_t> partner(2*n,2*n);
    for(size_t i=0;i<2*n;++i){
        for(size_t j=0;j<2*n;++j){
            if(i/2==j/2||distance(points[i],points[j])>tolerance)continue;
            if(partner[i]!=2*n)return false; // ambiguous or branched vertex
            partner[i]=j;
        }
        if(partner[i]==2*n)return false;
    }
    std::vector<bool> used(n,false);std::vector<size_t> sequence;sequence.reserve(n);
    size_t entry=0;
    for(size_t i=0;i<n;++i){
        const size_t edge=entry/2;
        if(used[edge])return false; // premature closure/disconnected cycles
        used[edge]=true;sequence.push_back(edge);
        entry=partner[entry^size_t{1}];
    }
    if(entry!=0)return false;
    std::vector<Ends> ordered;ordered.reserve(n);for(size_t i:sequence)ordered.push_back(input[i]);
    std::vector<bool> reversed;if(!orient(ordered,tolerance,&reversed))return false;
    *order=std::move(sequence);return true;
}

}
