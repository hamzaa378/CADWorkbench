#include "core/PlanarPlacement87.h"
#include "core/ManufacturingReview78.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace cad::planar87;
int count=0;void ck(bool x,const char* m){++count;if(!x)throw std::runtime_error(m);}
bool near(Vec a,Vec b){return norm(sub(a,b))<1e-7;}
int main(){
 try{
    using cad::witness74::Plane;
    Result p;std::string why;
    Plane a{{0,0,5},{0,0,1}},b{{4,7,5},{0,0,-1}};
    ck(build(a,b,{4,7,5},{1,0,0},3,4,90,&p,&why),"horizontal solve");
    ck(near(apply(p,{4,7,5}),{7,11,5}),"pivot translation");
    ck(near(apply(p,{5,7,5}),{7,12,5}),"in plane rotation");
    ck(near(apply(p,{4,7,8}),{7,11,8}),"normal separation preserved");
    const auto saved=p.translation;
    ck(!build(a,b,{4,7,5},{0,0,1},3,4,90,&p,&why)&&near(p.translation,saved),"parallel reference rollback");
    ck(!build(a,b,{4,7,5},{1,0,0},0,0,std::numeric_limits<double>::quiet_NaN(),&p),"nonfinite angle");
    auto wrong=b;wrong.point[2]+=1e-3;ck(!build(a,wrong,{4,7,5},{1,0,0},0,0,0,&p),"noncoplanar reject");
    Plane farA{{0,0,0},{0,0,1}},farB{{10000,0,0},{5e-8,0,1}};
    ck(!cad::witness74::coplanar(farA,farB)&&!cad::witness74::coplanar(farB,farA),"mutual plane residual guard");
    for(int k=0;k<720;++k){
        double theta=k*std::acos(-1.)/360;Vec n{std::sin(theta),0,std::cos(theta)},u{0,1,0},v=cross(n,u),origin{100,-300,20};
        auto c=add(origin,add(mul(u,4),mul(v,7)));Plane pa{{origin.x,origin.y,origin.z},{n.x,n.y,n.z}},pb{{c.x,c.y,c.z},{-n.x,-n.y,-n.z}};
        ck(build(pa,pb,add(c,mul(n,3)),u,2,-5,37,&p),"tilted plane solve");
        ck(near(p.pivot,c),"projected pivot");ck(near(p.u,u)&&near(p.v,v),"right-handed frame");
        auto target=add(c,add(mul(u,2),mul(v,-5)));
        ck(near(apply(p,c),target),"tilted translation");
        ck(near(apply(p,add(c,mul(n,3))),add(target,mul(n,3))),"normal offset unchanged");
        ck(near(rotate(p,n),n),"normal invariant");
        ck(std::abs(norm(sub(apply(p,add(c,u)),apply(p,add(c,v))))-std::sqrt(2.))<1e-7,"distance invariant");
        ck(build(pa,pb,c,u,0,0,360,&p)&&near(apply(p,c),c),"full turn no change");
    }
    Schedule path;ck(schedule(40,0,0,&path)&&path.intervals==8,"intermediate translation sample count");
    ck(schedule(5,0,270,&path)&&path.shortestAngleDegrees==-90&&path.intervals==6,"shortest signed rotation");
    ck(schedule(0,0,360,&path)&&path.intervals==0,"full turn is a placement no-op");
    ck(schedule(160,0,0,&path)&&path.intervals==32,"sample cap boundary");
    ck(!schedule(161,0,0,&path)&&path.intervals==32,"sample cap transactional failure");
    ck(!schedule(0,0,std::numeric_limits<double>::infinity(),&path),"nonfinite motion rejection");
    using cad::review78::FlatHole;using cad::review78::sufficientWeb;
    for(int i=0;i<360;++i){FlatHole x{1e7,2e7,4,0,20,double(i)},y{1e7+3,2e7+8,4,0,15,double(180-i)};
        ck(sufficientWeb(x,y,1)==sufficientWeb(y,x,1),"symmetric slot web decision");}
    std::cout<<count<<" assertions passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
