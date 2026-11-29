#include "core/MultiLoopReview69.h"
#include "core/ExactReference68.h"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <random>
#include <algorithm>
using namespace cad::exact68;
int main(){
    int n=0;auto check=[&](bool ok){++n;if(!ok)throw std::runtime_error("S70 assertion "+std::to_string(n));};
    using cad::multiloop69::sameVolumeOverlap;
    const double pi=std::acos(-1.),nan=std::numeric_limits<double>::quiet_NaN();
    check(sameVolumeOverlap(100,100,100));check(!sameVolumeOverlap(100,100,90));check(!sameVolumeOverlap(100,90,90));check(!sameVolumeOverlap(100,100,101));check(!sameVolumeOverlap(nan,100,100));check(!sameVolumeOverlap(0,0,0));
    auto arc=[](double x,double y,double r,double start,double span){auto pt=[&](double a)->Point{return {x+r*std::cos(a),y+r*std::sin(a),0};};return CircularArc{{x,y,0},{0,0,1},pt(start),pt(start+span*.5),pt(start+span),r,span};};
    const auto a=arc(0,0,10,0,pi/2);int index=88;
    check(validArc(a));check(uniqueArcMatch(a,{{9,a}},&index)&&index==9);
    check(!uniqueArcMatch(a,{{9,a},{10,a}},&index)&&index==9);
    check(!uniqueArcMatch(a,{{0,a}},&index));check(!uniqueArcMatch(a,{},&index));check(!uniqueArcMatch(a,{{1,a}},nullptr));
    auto rev=a;rev.normal={0,0,-1};std::swap(rev.start,rev.end);check(validArc(rev));check(!uniqueArcMatch(a,{{1,rev}},&index));
    check(!uniqueArcMatch(a,{{2,arc(0,0,10,0,pi)}},&index));check(!uniqueArcMatch(a,{{2,arc(0,0,11,0,pi/2)}},&index));
    auto invalid=a;invalid.mid[2]=1;check(!validArc(invalid));invalid=a;invalid.span=nan;check(!validArc(invalid));
    auto full=arc(0,0,10,0,2*pi);check(uniqueArcMatch(full,{{5,full}},&index)&&index==5);check(!uniqueArcMatch(full,{{6,arc(0,0,10,pi,2*pi)}},&index));
    std::mt19937 rng(70);std::uniform_real_distribution<double> pos(-1000,1000),rad(1,100),span(.1,2*pi),vol(1.,1e7);
    for(int i=0;i<2000;++i){const double x=pos(rng),y=pos(rng),r=rad(rng),theta=span(rng),v=vol(rng);const auto p=arc(x,y,r,0,theta),q=arc(x+.01,y,r,0,theta),z=arc(x,y,r+.01,0,theta);
        std::vector<ArcCandidate> candidates{{11,p},{12,q},{13,z}};std::shuffle(candidates.begin(),candidates.end(),rng);
        check(uniqueArcMatch(p,candidates,&index)&&index==11);candidates.push_back({14,p});check(!uniqueArcMatch(p,candidates,&index)&&index==11);
        check(sameVolumeOverlap(v,v,v*(1-1e-8)));check(!sameVolumeOverlap(v,v,v*.999));check(!sameVolumeOverlap(v,v*.99,v*.99));
    }
    std::cout<<n<<" circular-reference and solid-overlap assertions passed\n";
}
