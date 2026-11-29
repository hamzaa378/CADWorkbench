#include "core/PlanarEngineering60.h"
#include <iostream>
#include <random>
#include <cstdlib>
using namespace cad::planar60;
static int checks=0;
static void check(bool ok,const char* msg){++checks;if(!ok){std::cerr<<"FAIL: "<<msg<<'\n';std::exit(1);}}
int main(){std::string e;std::vector<Point> v{{20,20},{80,20},{80,60},{20,60}},o;check(convex(v,&o,&e),"rectangle");auto reversed=v;std::reverse(reversed.begin(),reversed.end());check(convex(reversed,&o,&e)&&clearance(o,{50,40})==20,"reverse");check(!convex({{0,0},{5,5},{0,5},{5,0}},&o,&e),"crossing");check(!convex({{0,0},{5,0},{2,2},{5,5},{0,5}},&o,&e),"concave");check(!convex({{0,0},{5,0},{10,0},{10,5},{0,5}},&o,&e),"collinear");
 check(holes(v,{{{30,30},3},{{60,45},4}},2,&e),"mixed hole radii");check(!holes(v,{{{23,30},3}},1,&e),"edge");check(!holes(v,{{{30,30},3},{{37,30},3}},2,&e),"web");
 check(offset(v,5,&o,&e),"offset");check(o.size()==4&&length(o[0]-Point{15,15})<1e-9,"offset corner");Contour f;f.profile=v;cad::neutral49::Plan p;check(contour(f,&p,&e)&&p.moves.size()==21,"rectangle path");auto original=p;f.depth=10;check(!contour(f,&p,&e)&&p.moves.size()==original.moves.size(),"depth rollback");f.depth=3;f.profile={{2,2},{80,2},{80,60},{2,60}};check(!contour(f,&p,&e),"stock envelope");
 Bend b{{50,0},{50,80},1.5,1.5,.33,90,3};BendResult r;check(bend(v,{},b,&r,&e),"bend band");check(std::abs(r.allowance-std::acos(-1.)/2*1.995)<1e-10&&std::abs(r.lineLength-40)<1e-9,"bend math");check(!bend(v,{{{50,40},2}},b,&r,&e),"bend hole collision");check(bend(v,{{{30,40},2}},b,&r,&e),"bend clear hole");b.a={20,20};b.b={80,60};check(!bend(v,{},b,&r,&e),"vertex ambiguity");
 std::mt19937 rng(60);std::uniform_real_distribution<double> w(20,200),h(20,200),rr(1,4),theta(0,6.28);for(int t=0;t<1000;++t){double W=w(rng),H=h(rng),R=rr(rng),a=theta(rng);int sides=3+t%10;std::vector<Point> poly;for(int j=0;j<sides;++j){double angle=a+2*std::acos(-1.)*j/sides;poly.push_back({250+W*std::cos(angle),250+H*std::sin(angle)});}check(convex(poly,&o,&e),"random convex");check(holes(poly,{{{250,250},R}},.5,&e),"random hole");std::vector<Point> off;check(offset(poly,R,&off,&e),"random offset");for(std::size_t j=0;j<poly.size();++j){auto edge=poly[(j+1)%poly.size()]-poly[j];check(std::abs(cross(edge,off[j]-poly[j])/length(edge)+R)<1e-8,"offset support");check(std::abs(cross(edge,off[(j+1)%poly.size()]-poly[j])/length(edge)+R)<1e-8,"offset end");}f.profile=poly;f.stockWidth=f.stockHeight=600;f.diameter=2*R;f.clockwise=t%2;check(contour(f,&p,&e),"random path");check(p.moves.size()==3*(poly.size()+3)&&p.distance>0&&p.seconds>0,"path metrics");for(auto m:p.moves)check(m.x>=R&&m.y>=R&&m.x<=600-R&&m.y<=600-R,"tool stock");}
 std::cout<<"PASS: "<<checks<<" assertions (1000 randomized convex profiles)\n";
}
