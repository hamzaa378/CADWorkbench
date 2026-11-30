#include "core/CircularPocket88.h"
#include "core/PlanarPlacement87.h"
#include <iostream>
#include <iomanip>
#include <string_view>
#include <stdexcept>
int count=0;void ck(bool x,const char* reason){++count;if(!x)throw std::runtime_error(reason);}
int main(int argc,char** argv){try{
    if(argc==2&&std::string_view(argv[1])=="--emit-default-csv"){
        cad::pocket88::Result p;if(!cad::pocket88::build({},&p))return 1;
        std::cout<<"move,x_mm,y_mm,z_mm,rate_mm_min,status\n"<<std::setprecision(17);
        for(const auto& m:p.path.moves)std::cout<<m.kind<<','<<m.x<<','<<m.y<<','<<m.z<<','<<m.rate<<",UNISSUED_NOMINAL\n";
        return 0;
    }
    using namespace cad::pocket88;
    Input f;Result r;std::string why;ck(build(f,&r,&why),why.c_str());
    ck(r.rings==3&&r.layers==1&&r.wallSagitta<=f.chordTolerance,"default ring count");
    ck(r.path.moves.back().x==0&&r.path.moves.back().y==0,"checked return home");
    for(double pr:{4.,6.,8.,10.,12.})for(double tol:{.05,.1,.2})for(double step:{1.5,3.}){
        f.pocketRadius=pr;f.chordTolerance=tol;f.stepOver=step;f.stepDown=2;
        if(!build(f,&r,&why)){ck(why.find("budget")!=std::string::npos,"bounded rejection only");continue;}
        ck(r.wallSagitta<=tol+1e-10,"chord error");
        for(const auto& m:r.path.moves)if(m.kind=="FEED_XY"||m.kind=="FEED_Z")ck(std::hypot(m.x-f.cx,m.y-f.cy)+f.radius<=pr+1e-9,"wall containment");
    }
    f=Input{};f.stepDown=1;ck(build(f,&r),"two layers");ck(r.layers==2,"two layer depth");
    auto bad=f;bad.cx=2;const auto size=r.path.moves.size();ck(!build(bad,&r)&&r.path.moves.size()==size,"outside stock rollback");
    bad=f;bad.stepOver=3.1;ck(!build(bad,&r),"step over reject");bad=f;bad.chordTolerance=1e-5;ck(!build(bad,&r),"too fine reject");bad=f;bad.depth=10;ck(!build(bad,&r),"through pocket reject");bad=f;bad.flute=.5;ck(!build(bad,&r),"insufficient flute");
    using namespace cad::exact68;
    const CircularArc a{{0,0,0},{0,0,1},{10,0,0},{0,10,0},{-10,0,0},10,std::numbers::pi};
    ck(validArc(a),"valid arc");auto arc=a;arc.mid={0,-10,0};ck(!validArc(arc),"wrong directed midpoint");arc=a;arc.span/=2;ck(!validArc(arc),"wrong span");
    auto second=a;second.normal={0,0,-1};second.mid={0,-10,0};int ix=99;ck(!uniqueArcMatch(a,{{1,a},{1,second}},&ix)&&ix==99,"duplicate arc index rollback");
    Segment line{{0,0,0},{1,0,0}},other{{0,0,0},{2,0,0}};ck(!uniqueDirectedMatch(line,{{1,line},{1,other}},&ix),"duplicate line index");
    using namespace cad::planar87;
    const Vec low{-5,-3,-2},high{5,3,2},pivot{0,0,0};const double bound=intervalTravelBound(low,high,pivot,12,4,90,8);ck(std::isfinite(bound),"finite bound");
    for(int i=0;i<8;++i)for(int k=0;k<=100;++k){const double u=double(i)/8,t=(i+k/100.)/8;for(double x:{-5.,5.})for(double y:{-3.,3.}){
        auto point=[&](double q){return Vec{x*std::cos(q*std::numbers::pi/2)-y*std::sin(q*std::numbers::pi/2)+12*q,x*std::sin(q*std::numbers::pi/2)+y*std::cos(q*std::numbers::pi/2)+4*q,2};};
        ck(norm(sub(point(t),point(u)))<=bound,"interval displacement bound");}}
    ck(!std::isfinite(intervalTravelBound(high,low,pivot,0,0,0,8)),"invalid bbox");
    std::cout<<count<<" assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
