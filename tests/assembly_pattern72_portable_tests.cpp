#include "core/PatternLayout72.h"
#include "core/CylinderJointAnchor71.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace cad::pattern72;
int main(){int n=0;auto check=[&](bool b){++n;if(!b)throw std::runtime_error("assertion "+std::to_string(n));};auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
Placement out;check(validCircular(4,{0,0,0},90));check(!validCircular(5,{0,0,0},90));check(!validCircular(3,{0,0,0},180));check(!validCircular(2,{0,0,0},360));check(!validCircular(3,{0,0,0},0));check(!validCircular(33,{0,0,0},10));check(!validCircular(4,{0,0,std::numeric_limits<double>::infinity()},90));check(placement({{10,0,7},30},{0,0,5},90,1,&out)&&near(out.position[0],0)&&near(out.position[1],10)&&out.position[2]==7&&out.yaw==120);check(placement({{10,0,7},30},{0,0,5},-90,1,&out)&&near(out.position[1],-10));check(!placement({{1e6,0,0},0},{1,0,0},0,1,&out));
for(int count=2;count<=32;++count){const double step=360./count;for(int i=1;i<count;++i){check(validCircular(count,{10,20,30},step));check(placement({{110,20,30},15},{10,20,30},step,i,&out));check(near(std::hypot(out.position[0]-10,out.position[1]-20),100));check(out.position[2]==30&&near(out.yaw,15+step*i));check(placement({{10,20,30},15},{1,2,3},0,i,&out)&&out.position==Vec{10.+i,20.+2*i,30.+3*i});}}
using cad::joint71::Cylinder;using cad::joint71::rackPinionRatio;double ratio=0,dist=0;Cylinder pin{{0,0,0},{0,0,1},1};for(int teeth=8;teeth<=1000;++teeth){double r=teeth*.5;check(rackPinionRatio(pin,{0,r,9},{1,0,0},teeth,1,.001,&ratio,&dist)&&near(ratio,-r*std::numbers::pi/180)&&near(dist,r));check(rackPinionRatio(pin,{0,-r,9},{1,0,0},teeth,1,.001,&ratio,&dist)&&ratio>0);check(!rackPinionRatio(pin,{0,r+.01,0},{1,0,0},teeth,1,.001,&ratio,&dist));check(!rackPinionRatio(pin,{0,r,0},{0,0,1},teeth,1,.001,&ratio,&dist));}check(!rackPinionRatio(pin,{0,10,0},{2,0,0},20,1,.001,&ratio,&dist));std::cout<<n<<" layout and rack assertions passed\n";}
