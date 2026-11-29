#include "core/Manufacturing81.h"
#include "core/CylinderJointAnchor71.h"
#include <iostream>
#include <cstdlib>
#include <limits>
using namespace cad;
int n=0;void ck(bool b,const char* msg){++n;if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main(){using namespace manufacture81;
 double a=0,b=0;ck(radii({0,0,1},{0,0,0},{0,0,12},12,.5,1.5,&a,&b)&&a==.5&&b==1.5,"ascending contour");
 ck(radii({0,0,-1},{3,2,12},{3,2,0},12,.5,1.5,&a,&b)&&a==1.5&&b==.5,"reversed contour and tangent");
 ck(!radii({0,0,1},{0,0,0},{0,0,6},12,.5,1.5,&a,&b)&&a==1.5&&b==.5,"changed length rollback");
 ck(!radii({0,0,1},{0,0,0},{12,0,0},12,.5,1.5,&a,&b),"wrong direction");
 ck(!radii({0,0,1},{0,0,0},{0,0,12},12,-.5,1.5,&a,&b),"negative radius");
 for(int i=0;i<1000;++i){double angle=i*.004;Vec t{std::cos(angle),std::sin(angle),0};Vec p{100.0,-30.0,7.0},q{p[0]+12*t[0],p[1]+12*t[1],p[2]};
    double r1=0,r2=0,s1=0,s2=0;ck(radii(t,p,q,12,.3,2,&r1,&r2),"random oriented spine");ck(radii(t,q,p,12,.3,2,&s1,&s2)&&r1==s2&&r2==s1,"reversed orientation invariant");}
 drill48::Input setup;setup.width=100;setup.height=80;setup.thickness=10;setup.diameter=6;setup.peck=3;
 std::vector<Bore> holes{{1,110,220,6,0,10,true},{2,130,240,8,0,10,true},{3,160,230,6,0,10,true},{4,140,260,6,4,10,false}};
 BorePlan plan;std::string why;ck(borePath(holes,100,200,0,10,setup,&plan,&why),"geometry-derived bore path");ck(plan.selected==std::vector<int>({1,3})&&plan.excluded==std::vector<int>({2,4}),"matched diameter, excluded blind");ck(plan.path.moves.size()==18&&plan.path.moves[0].x==10&&plan.path.moves[0].y==20&&plan.path.moves[7].z==-10,"stock datum and peck path");
 std::reverse(holes.begin(),holes.end());BorePlan repeat;ck(borePath(holes,100,200,0,10,setup,&repeat)&&repeat.selected==plan.selected&&repeat.path.distance==plan.path.distance,"order invariant selection");
 holes.push_back({5,110,220,10,6,10,false});ck(!borePath(holes,100,200,0,10,setup,&plan)&&plan.selected==repeat.selected,"stepped bore rollback");holes.pop_back();holes.push_back(holes[0]);ck(!borePath(holes,100,200,0,10,setup,&plan),"duplicate ids");holes.pop_back();
 setup.diameter=12;ck(!borePath(holes,100,200,0,10,setup,&plan),"no diameter match");setup.diameter=6;setup.thickness=9;ck(!borePath(holes,100,200,0,10,setup,&plan),"depth mismatch");
 Comparison c;ck(balance(1000,1000,900,100,100,&c)&&c.missing==100&&c.excess==100,"equal volume different geometry");ck(balance(1000,1000,1000,0,0,&c),"identical");ck(!balance(1000,1000,950,100,100,&c)&&c.common==1000,"Boolean conservation rollback");ck(!balance(1000,1000,1001,0,0,&c),"invalid common");ck(!balance(1,1,std::numeric_limits<double>::quiet_NaN(),0,0,&c),"nonfinite");
 for(int i=1;i<1001;++i){double overlap=i*1.234,missing=i*.19,excess=i*.27;ck(balance(overlap+missing,overlap+excess,overlap,missing,excess,&c),"conservation property");ck(!balance(overlap+missing,overlap+excess,overlap,missing+.01,excess,&c),"perturbed missing volume");}
 using namespace joint71;Cylinder left{{0,0,0},{0,0,1},1},right{{60,0,1000000},{5e-8,0,1},1};double ratio=0,distance=0;ck(!externalGearRatio(left,right,20,40,2,.001,&ratio,&distance),"asymmetric gear center distance rejected");right.axis={0,0,1};ck(externalGearRatio(left,right,20,40,2,.001,&ratio,&distance)&&ratio==-.5,"aligned axes retained");
 std::cout<<n<<" assertions passed\n";
}
