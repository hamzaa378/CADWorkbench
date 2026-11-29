#include "core/CylinderJointAnchor71.h"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
using namespace cad::joint71;
int main(){int n=0;auto check=[&](bool ok){++n;if(!ok)throw std::runtime_error("anchor assertion "+std::to_string(n));};
Cylinder a{{0,0,0},{0,0,1},5},b{{0,0,100},{0,0,-1},7};check(coaxial(a,b));check(!matches(a,b));b.radius=5;check(matches(a,b));b.point[0]=.1;check(!coaxial(a,b));b=a;b.axis={0,1,0};check(!coaxial(a,b));b=a;b.radius=std::numeric_limits<double>::quiet_NaN();check(!matches(a,b));b=a;b.axis={0,0,2};check(!valid(b));check(project({10,20,30},a)==Vec{0,0,30});
std::mt19937 rng(71);std::uniform_real_distribution<double> pos(-1000,1000),rad(1,100),angle(-3.14,3.14);
for(int i=0;i<2000;++i){const auto t=angle(rng);Vec axis{std::cos(t),std::sin(t),0},offset{-axis[1],axis[0],0};Cylinder x{{pos(rng),pos(rng),pos(rng)},axis,rad(rng)},y=x;const double slide=pos(rng);for(int j=0;j<3;++j){y.point[j]+=slide*axis[j];y.axis[j]=-axis[j];}check(matches(x,y));y.radius+=1;check(coaxial(x,y)&&!matches(x,y));y.radius=x.radius;for(int j=0;j<3;++j)y.point[j]+=.01*offset[j];check(!coaxial(x,y));const auto p=project(y.point,x);check(coaxial(x,{p,axis,x.radius}));}
double ratio=0,distance=0;Cylinder g1{{0,0,0},{0,0,1},1},g2{{60,0,8},{0,0,1},1};check(externalGearRatio(g1,g2,20,40,2,.01,&ratio,&distance)&&ratio==-.5&&distance==60);g2.axis={0,0,-1};check(externalGearRatio(g1,g2,20,40,2,.01,&ratio,&distance)&&ratio==.5);g2.point[0]=61;check(!externalGearRatio(g1,g2,20,40,2,.01,&ratio,&distance));check(!externalGearRatio(g1,g2,20,40,2,1,&ratio,&distance));g2.point[0]=60;g2.axis={0,1,0};check(!externalGearRatio(g1,g2,20,40,2,.01,&ratio,&distance));check(!externalGearRatio(g1,g2,0,40,2,.01,&ratio,&distance));
for(int i=0;i<2000;++i){int z1=8+i%90,z2=8+(i*7)%90;double m=.25+(i%20)*.25;Cylinder l{{10,20,30},{0,0,1},1},f{{10+m*(z1+z2)/2,20,-40},{0,0,i%2?1.:-1.},1};check(externalGearRatio(l,f,z1,z2,m,.0001,&ratio,&distance));check(std::abs(ratio-(i%2?-1.:1.)*double(z1)/z2)<1e-12);f.point[0]+=.1;check(!externalGearRatio(l,f,z1,z2,m,.0001,&ratio,&distance));}
std::cout<<n<<" cylindrical anchor assertions passed\n";}
