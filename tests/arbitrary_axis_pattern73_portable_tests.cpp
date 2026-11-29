#include "core/PatternLayout72.h"
#include "core/CylinderJointAnchor71.h"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
using namespace cad::pattern72;
using cad::joint71::dot;using cad::joint71::cross;using cad::joint71::sub;
constexpr double rad=std::numbers::pi/180.;
Vec rotate(Vec x,Vec a,double t){auto c=std::cos(t),s=std::sin(t),d=dot(a,x);auto ax=cross(a,x);for(int j=0;j<3;++j)x[j]=c*x[j]+s*ax[j]+(1-c)*d*a[j];return x;}
Vec apply(Placement p,Vec v){v=rotate(v,{1,0,0},p.roll*rad);v=rotate(v,{0,1,0},p.pitch*rad);return rotate(v,{0,0,1},p.yaw*rad);}
bool near(Vec a,Vec b){auto d=sub(a,b);return std::sqrt(dot(d,d))<1e-7;}
int main(){int n=0;auto check=[&](bool b){++n;if(!b)throw std::runtime_error("assertion "+std::to_string(n));};Placement p;
check(!arbitraryPlacement({{1,2,3},0},{0,0,0},{0,0,0},90,1,&p));check(!arbitraryPlacement({{1,2,3},0},{0,0,0},{1,0,0},0,1,&p));check(!arbitraryPlacement({{1,2,3},0},{0,0,0},{1,0,0},90,32,&p));check(!arbitraryPlacement({{1,2,3},0},{0,0,0},{1,0,0},90,1,nullptr));check(!arbitraryPlacement({{1,2,3},0},{0,0,0},{1,0,std::numeric_limits<double>::infinity()},90,1,&p));
check(arbitraryPlacement({{0,1,0},0},{0,0,0},{2,0,0},90,1,&p)&&near(p.position,{0,0,1})&&near(apply(p,{0,1,0}),{0,0,1}));
for(double angle:{-90.,90.}){check(arbitraryPlacement({{1,0,0},0},{0,0,0},{0,1,0},angle,1,&p));check(near(apply(p,{1,0,0}),rotate({1,0,0},{0,1,0},angle*rad)));}
Placement legacy;check(placement({{3,2,1},30,40,50},{1,0,0},90,1,&legacy)&&legacy.pitch==40&&legacy.roll==50);
std::mt19937 rng(734829);std::uniform_real_distribution<double> dist(-100,100),angles(-720,720),step(-179,179);
for(int i=0;i<2500;++i){Vec raw{dist(rng),dist(rng),dist(rng)},axis,center{dist(rng),dist(rng),dist(rng)};check(axisDirection(raw,&axis));Placement start{{dist(rng),dist(rng),dist(rng)},angles(rng),angles(rng),angles(rng)};double a=step(rng);int ordinal=1+i%31;check(arbitraryPlacement(start,center,raw,a,ordinal,&p));auto expected=rotate(sub(start.position,center),axis,a*ordinal*rad);for(int j=0;j<3;++j)expected[j]+=center[j];check(near(p.position,expected));for(Vec v:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})check(near(apply(p,v),rotate(apply(start,v),axis,a*ordinal*rad)));}
// Infinite cylindrical guide witnesses survive axial translation, not radial displacement.
using cad::joint71::Cylinder;for(int i=0;i<500;++i){Vec axis;check(axisDirection({dist(rng),dist(rng),dist(rng)},&axis));Cylinder a{{1,2,3},axis,5},b=a;for(int j=0;j<3;++j)b.point[j]+=axis[j]*i;check(cad::joint71::matches(a,b));Vec ref=std::abs(axis[0])<.9?Vec{1,0,0}:Vec{0,1,0};Vec perpendicular=cross(axis,ref);for(int j=0;j<3;++j)b.point[j]+=perpendicular[j];check(!cad::joint71::matches(a,b));}
std::cout<<n<<" arbitrary-axis and guide assertions passed\n";}
