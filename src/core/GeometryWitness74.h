#pragma once
#include "CylinderJointAnchor71.h"
#include "ExactReference68.h"
#include <vector>
namespace cad::witness74 {
using joint71::Vec;
struct Plane { Vec point{},normal{}; };
inline bool valid(const Plane& p){return joint71::finite(p.point)&&joint71::finite(p.normal)&&std::abs(joint71::dot(p.normal,p.normal)-1.)<=1e-8;}
// Infinite plane witness, not a unique trimmed face or a contact certificate.
inline bool coplanar(const Plane& a,const Plane& b){
    if(!valid(a)||!valid(b))return false;
    const auto cross=joint71::cross(a.normal,b.normal);
    const auto delta=joint71::sub(b.point,a.point);
    return joint71::dot(cross,cross)<=1e-14&&std::abs(joint71::dot(delta,a.normal))<=1e-7&&std::abs(joint71::dot(delta,b.normal))<=1e-7;
}
struct Spline { int degree=0; bool periodic=false; double first=0,last=0; std::vector<Vec> poles; std::vector<double> weights,knots; std::vector<int> multiplicities; };
inline bool valid(const Spline& s){
    if(s.degree<1||s.degree>25||s.poles.size()<static_cast<size_t>(s.degree+1)||s.poles.size()>256||s.poles.size()!=s.weights.size()||s.knots.size()<2||s.knots.size()>256||s.knots.size()!=s.multiplicities.size()||!std::isfinite(s.first)||!std::isfinite(s.last)||s.first>=s.last)return false;
    if(s.periodic)return false; // periodic seam changes need manual review
    if(s.first<s.knots.front()-1e-10||s.last>s.knots.back()+1e-10)return false;
    int total=0;
    for(size_t i=0;i<s.knots.size();++i){if(!std::isfinite(s.knots[i])||(i&&s.knots[i]<=s.knots[i-1])||s.multiplicities[i]<1||s.multiplicities[i]>s.degree+1||(i>0&&i+1<s.knots.size()&&s.multiplicities[i]>s.degree))return false;total+=s.multiplicities[i];}
    if(total!=int(s.poles.size())+s.degree+1)return false;
    for(size_t i=0;i<s.poles.size();++i)if(!joint71::finite(s.poles[i])||!std::isfinite(s.weights[i])||s.weights[i]<=0)return false;
    return true;
}
// Compare the complete directed control representation and the trimmed domain.
// Different parameterizations, knot insertion, periodic curves and reversal
// deliberately require explicit replacement, even when the locus is equal.
inline bool sameSpline(const Spline& a,const Spline& b){
    if(!valid(a)||!valid(b)||a.degree!=b.degree||a.poles.size()!=b.poles.size()||a.knots.size()!=b.knots.size()||a.multiplicities!=b.multiplicities||a.first!=b.first||a.last!=b.last)return false;
    for(size_t i=0;i<a.poles.size();++i)if(exact68::distance(a.poles[i],b.poles[i])>1e-8||a.weights[i]!=b.weights[i])return false;
    return a.knots==b.knots;
}
struct SplineCandidate{int index;Spline spline;};
inline bool uniqueSpline(const Spline& prior,const std::vector<SplineCandidate>& candidates,int* index){
    if(!index||!valid(prior)||candidates.size()>256)return false;
    int found=0;std::set<int> indices;for(const auto& c:candidates){if(c.index<1||!indices.insert(c.index).second||!valid(c.spline))return false;if(sameSpline(prior,c.spline)){if(found)return false;found=c.index;}}
    if(!found)return false;*index=found;return true;
}
}
