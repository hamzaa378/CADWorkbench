#include "core/GeometryWitness74.h"
#include "core/RobotTrajectory74.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){using namespace cad::witness74;using namespace cad::trajectory74;int n=0;
for(int i=0;i<1000;++i){double x=i*.001;Plane a{{x,0,10},{0,0,1}},b{{x+5,2,10},{0,0,-1}};assert(coplanar(a,b));++n;b.point[2]+=1e-3;assert(!coplanar(a,b));++n;b.point[2]=10;b.normal={1,0,0};assert(!coplanar(a,b));++n;
Spline s{2,false,0,1,{{x,0,0},{x,1,0},{x+1,1,0}},{1,1,1},{0,1},{3,3}};int idx=-1;assert(valid(s));++n;assert(uniqueSpline(s,{{3,s}},&idx)&&idx==3);++n;assert(!uniqueSpline(s,{{3,s},{4,s}},&idx));++n;auto moved=s;moved.poles[1][1]+=.01;assert(!sameSpline(s,moved));++n;moved=s;moved.weights[1]=0;assert(!valid(moved));++n;
std::vector<Waypoint> p{{1,x,0,0,0,0,0},{2,x,0,0,0,0,0}};assert(valid(p,9));++n;p[1][0]=1;assert(!valid(p,9));++n;}
std::vector<Waypoint> p{{1,0,0,0,0,0,0}};assert(!valid(p,8));++n;p[0][2]=std::numeric_limits<double>::quiet_NaN();assert(!valid(p,9));++n;
std::cout<<"PASS "<<n<<" assertions\n";}
