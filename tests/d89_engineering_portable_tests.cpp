#include "core/PocketFinishing89.h"
#include "core/PlanarPlacement87.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>
int count=0;void ck(bool x,const char* m){++count;if(!x)throw std::runtime_error(m);}
int main(int argc,char** argv){try{
    using namespace cad;
    pocket88::Input f;pocket89::Result result;std::string why;
    ck(pocket89::build(f,1,{},&result,&why),why.c_str());
    if(argc==2){const auto arg=std::string_view(argv[1]);int i=arg=="--rough-csv"?0:arg=="--finish-csv"?1:-1;if(i<0)return 2;
        std::cout<<"move,x_mm,y_mm,z_mm,rate_mm_min,status\n"<<std::setprecision(17);
        for(const auto& m:result.stages[i].travel.moves)std::cout<<m.kind<<','<<m.x<<','<<m.y<<','<<m.z<<','<<m.rate<<",UNISSUED_NOMINAL\n";
        return 0;
    }
    ck(result.job.operations.size()==2&&result.stages.size()==2&&result.roughRadius==9,"rough finish inventory");
    ck(result.job.operations[0].id=="pocket_rough"&&result.job.operations[1].id=="pocket_finish","unique stage identities");
    for(double radius:{6.,8.,10.,12.})for(double allowance:{.5,1.,1.5})for(double tol:{.05,.1,.2}){
        f.pocketRadius=radius;f.chordTolerance=tol;
        ck(pocket89::build(f,allowance,{},&result,&why),why.c_str());
        ck(result.finishSagitta<=tol+1e-10,"finish sagitta");
        for(size_t i=0;i<2;++i){const auto& stage=result.stages[i];const auto& path=stage.travel.moves;
            ck(path.back().x==0&&path.back().y==0&&path.back().z==f.safe,"safe return");
            for(const auto& m:path)if(m.kind=="FEED_XY"||m.kind=="FEED_Z")ck(std::hypot(m.x-f.cx,m.y-f.cy)+f.radius<=radius-(i==0?allowance:0)+1e-8,"cutter containment");
        }
    }
    f={};const auto previous=result.roughRadius;
    ck(!pocket89::build(f,.1,{},&result)&&result.roughRadius==previous,"thin allowance rollback");
    ck(!pocket89::build(f,4,{},&result),"excessive allowance");
    auto bad=f;bad.cx=9.5;ck(!pocket89::build(bad,1,{},&result),"final wall outside stock");
    bad=f;bad.stepDown=1;ck(pocket89::build(bad,1,{},&result),"multiple rough depths");
    const review78::Box far{{100,100,-1},{110,110,1}},hit{{24,19,-1},{26,21,1}};
    ck(pocket89::build(f,1,{far},&result)&&result.job.fixtures.size()==1,"fixture retained");
    ck(!pocket89::build(f,1,{hit},&result)&&result.job.fixtures.size()==1,"fixture rejection rollback");
    // Only finishing intersects this fixture with a minimal envelope margin.
    f.margin=0;const review78::Box wall{{34.5,19.8,-1},{35,20.2,0}};
    pocket88::Result rough;auto rf=f;rf.pocketRadius-=1;ck(pocket88::build(rf,&rough),"rough-only fixture example");
    rough.job.fixtures={wall};std::vector<job85::Prepared> prep;ck(job85::preflight(rough.job,&prep),"rough path clear");
    ck(!pocket89::build(f,1,{wall},&result),"finish-only fixture rejection");
    using namespace witness74;
    Spline invalid{3,false,0,1,{{0,0,0},{1,0,0},{2,0,0}},{1,1,1},{0,.5,1},{2,3,2}};
    ck(!valid(invalid),"too few poles for degree");
    Spline split{2,false,0,2,{{0,0,0},{1,0,0},{2,0,0},{3,0,0},{4,0,0},{5,0,0}},{1,1,1,1,1,1},{0,1,2},{3,3,3}};
    ck(!valid(split),"interior full multiplicity rejected");
    split.poles.pop_back();split.weights.pop_back();split.multiplicities[1]=2;ck(valid(split),"valid interior C0 spline");
    using namespace planar87;
    const planar87::Vec low{-5,-3,-2},high{5,3,2},pivot{0,0,0};
    const double bound=intervalTravelBound(low,high,pivot,12,4,90,8)/2;
    for(int i=0;i<8;++i)for(int k=0;k<=100;++k){const double t=(i+k/100.)/8,q=double(i+(k>=50))/8;
        for(double x:{-5.,5.})for(double y:{-3.,3.}){auto pt=[&](double s){return planar87::Vec{x*std::cos(s*std::numbers::pi/2)-y*std::sin(s*std::numbers::pi/2)+12*s,x*std::sin(s*std::numbers::pi/2)+y*std::cos(s*std::numbers::pi/2)+4*s,2};};ck(planar87::norm(planar87::sub(pt(t),pt(q)))<=bound,"nearest sample displacement bound");}}
    std::cout<<count<<" assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
