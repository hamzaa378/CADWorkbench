#include "core/ManufacturingReview78.h"
#include "core/NeutralMachining49.h"
#include "core/NeutralPocket50.h"
#include "core/NeutralContour52.h"
#include "core/JointReassociation75.h"
#include <cstdlib>
#include <iostream>
#include <random>
using namespace cad::review78;
int checks=0;
void check(bool ok,const char* what){++checks;if(!ok){std::cerr<<what<<'\n';std::exit(1);}}
int main(){
 std::string e;SeamReview seamResult;
 std::vector<SeamSample> samples(5,{{0,0,0},{0,0,0},{0,0,1},{0,0,-2}});
 check(seam(samples,.001,1,&seamResult,&e)&&seamResult.tangent&&seamResult.angle==0,"opposite normal, tangent planes");
 samples[2].normalB={1,0,0};check(seam(samples,.001,1,&seamResult)&&seamResult.positional&&!seamResult.tangent&&std::abs(seamResult.angle-90)<1e-12,"sharp seam");
 samples[2].b={.1,0,0};check(seam(samples,.001,1,&seamResult)&&!seamResult.positional&&!seamResult.tangent,"gap rejection");samples[0].normalB={0,0,0};check(!seam(samples,.001,1,&seamResult)&&seamResult.gap==.1,"singularity atomic");
 Layout l;check(develop({30,40,50},{{90,2,.33},{-45,3,.4}},60,2,&l,&e),"signed folds");check(l.zones.size()==5&&std::abs(l.length-(120+std::numbers::pi/2*2.66+std::numbers::pi/4*3.8))<1e-10,"independent allowance");
 std::vector<FlatHole> mapped;check(holes(l,{{0,10,10,4},{1,20,20,4},{2,30,30,4}},2,3,2,&mapped,&e)&&mapped.size()==3&&mapped[1].x==l.zones[2].start+20,"mapped holes");
 check(!holes(l,{{0,29,10,4}},2,3,2,&mapped)&&mapped.size()==3,"bend guard and atomic rollback");check(!holes(l,{{2,10,1,4}},2,3,2,&mapped),"edge guard");check(!holes(l,{{0,10,10,4},{0,15,10,4}},2,3,2,&mapped),"minimum web");check(!holes(l,{{3,10,10,4}},2,3,2,&mapped),"invalid flange");
 std::string dxf;check(flatDxf(l,{{0,10,10,4}},2,3,2,&dxf)&&dxf.find("CIRCLE\n8\nREVIEW_HOLES")!=std::string::npos&&dxf.find("BEND_CENTER")!=std::string::npos,"DXF entities");const auto saved=dxf;check(!flatDxf(l,{{0,29,10,4}},2,3,2,&dxf)&&dxf==saved,"invalid DXF rollback");
 using cad::neutral49::Move;std::vector<Move> moves{{"RAPID_XY",10,0,10,1000},{"FEED_Z",10,0,-2,100},{"FEED_XY",50,0,-2,200},{"RETRACT_Z",50,0,10,1000}};
 std::vector<Hit> hits;check(fixtures(moves,10,2,1,5,0,{{{28,-1,-2},{30,1,0}}},&hits,&e)&&hits.size()==1&&hits[0].move==3&&hits[0].fraction>0&&hits[0].fraction<1,"continuous hit between endpoints");
 check(fixtures(moves,10,2,1,5,0,{{{28,-1,1},{30,1,2}}},&hits)&&hits.size()==1,"holder above tip");check(fixtures(moves,10,2,1,5,0,{{{28,5,-2},{30,6,0}}},&hits)&&hits.empty(),"disjoint fixture");
 check(fixtures(moves,10,2,1,5,0,{{{4,-1,10},{5,1,12}}},&hits)&&hits.size()==1&&hits[0].move==1,"rapid approach tested");
 auto bad=moves;bad[2].kind="RAPID_XY";check(!fixtures(bad,10,2,1,5,0,{{{28,-1,-2},{30,1,0}}},&hits)&&hits.size()==1,"modal violation rollback");
 cad::neutral49::Plan p;check(cad::machining49::face({},&p)&&fixtures(p.moves,10,1,10,40,1,{{{200,200,0},{210,210,5}}},&hits)&&hits.empty(),"facing integration");check(cad::machining50::pocket({},&p)&&fixtures(p.moves,10,3,5,40,1,{{{200,200,0},{210,210,5}}},&hits)&&hits.empty(),"pocket integration");check(cad::machining52::contour({},&p)&&fixtures(p.moves,10,3,5,40,1,{{{200,200,0},{210,210,5}}},&hits)&&hits.empty(),"contour integration");
 using cad::joint71::Cylinder;const Cylinder prior{{0,0,0},{0,0,1},5};Cylinder found;
 check(cad::anchor75::uniqueSameAxis(prior,{{{0,0,0},{0,0,1},6},{{0,0,2},{0,0,-1},5},{{0,0,1},{0,0,1},4}},&found)&&found.radius==5,"exact radius wins over unrelated coaxial faces");check(!cad::anchor75::uniqueSameAxis(prior,{{{0,0,0},{0,0,1},6},{{0,0,1},{0,0,1},4}},&found)&&found.radius==5,"changed-radius ambiguity preserved");
 std::mt19937 gen(78);std::uniform_real_distribution<double> d(-10,10),positive(.01,4),unit(0,1);
 for(int i=0;i<5000;++i){Vec a{d(gen),d(gen),d(gen)},b{d(gen),d(gen),d(gen)};double t=unit(gen);Vec p{},lo{},hi{};for(int j=0;j<3;++j){p[j]=a[j]+t*(b[j]-a[j]);lo[j]=p[j]-positive(gen);hi[j]=p[j]+positive(gen);}double enter=-1;check(segmentBox(a,b,{lo,hi},&enter)&&enter>=0&&enter<=t+1e-12,"constructed interior witness");for(int j=0;j<3;++j){double v=a[j]+enter*(b[j]-a[j]);check(v>=lo[j]-1e-9&&v<=hi[j]+1e-9,"reported first hit inside");}
  const double angle=15+150*unit(gen),r=positive(gen),th=positive(gen),k=unit(gen),x=10+positive(gen),y=20+positive(gen);Layout q;check(develop({x,y},{{angle,r,k}},30,th,&q)&&std::abs(q.length-x-y-angle*std::numbers::pi/180*(r+k*th))<1e-9,"random flat allowance");
 }
 std::cout<<checks<<" assertions passed\n";
}
