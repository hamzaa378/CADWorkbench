#include "core/EngineeringReuse52.h"
#include "core/NeutralContour52.h"
#include "core/NeutralPocket50.h"
#include <random>
#include <iostream>
#include <stdexcept>
static int checks=0;
static void req(bool b){++checks;if(!b)throw std::runtime_error("S52 assertion "+std::to_string(checks));}
static bool near(double a,double b){return std::abs(a-b)<=1e-9*std::max({1.,std::abs(a),std::abs(b)});}
int main(){
 using namespace cad::reuse52;using namespace cad::relations49;
 std::vector<cad::equation39::Row> live{{"p_w","body1","width","",20},{"p_l","body1","length","",40}};
 std::vector<Binding> recipe{{"p_l","body1","length","2*p_w"},{"p_w","body1","width","30 mm"}};
 std::vector<cad::equation39::Row> updated;std::string error;req(configuration(live,recipe,&updated,&error));req(updated[0].expression=="30 mm"&&updated[1].expression=="2*p_w");req(live[0].expression.empty());cad::equation39::Plan p;req(cad::equation39::plan(updated,&p));req(near(p.values.at("p_l").value,60));
 auto bad=recipe;bad[0].body="different";req(!configuration(live,bad,&updated,&error)&&updated[0].expression=="30 mm");bad=recipe;bad[0]=bad[1];req(!configuration(live,bad,&updated));bad=recipe;bad[0].expression="2*p_l";req(!configuration(live,bad,&updated));bad=recipe;bad[0].expression="2";req(!configuration(live,bad,&updated));
 std::vector<Joint> joints{{"a",0,-180,180},{"b",0,-50,50},{"c",0,-20,20}};std::vector<Link> links{{"a","b",{0,0,.5}},{"b","c",{0,0,-2}}};std::map<std::string,Range> ranges;req(rootRanges(joints,links,&ranges));req(ranges.size()==1&&near(ranges.at("a").minimum,-20)&&near(ranges.at("a").maximum,20));
 auto original=ranges;auto cycle=links;cycle[0].leader="c";req(!rootRanges(joints,cycle,&ranges)&&ranges.at("a").minimum==original.at("a").minimum);auto dup=links;dup[1].follower="b";req(!rootRanges(joints,dup,&ranges));
 std::vector<Joint> impossible{{"a",0,-100,100},{"b",0,-1,1},{"c",0,-1,1}};std::vector<Link> incompatible{{"a","b",{-50,0,1}},{"a","c",{50,0,1}}};req(!rootRanges(impossible,incompatible,&ranges));
 std::mt19937 rng(52);std::uniform_real_distribution<double> u(0,1);for(int i=0;i<1000;++i){double scale=.1+3*u(rng),second=.1+3*u(rng);if(i%2)second=-second;double b=10+40*u(rng),c=5+20*u(rng);joints={{"a",0,-180,180},{"b",0,-b,b},{"c",0,-c,c}};links={{"a","b",{0,0,scale}},{"b","c",{0,0,second}}};req(rootRanges(joints,links,&ranges));double m=std::min({180.,b/scale,c/std::abs(scale*second)});req(near(ranges.at("a").minimum,-m)&&near(ranges.at("a").maximum,m));std::map<std::string,double> out;req(resolve(joints,links,{{"a",.99*m}},&out));if(m<179.999)req(!resolve(joints,links,{{"a",m*1.001}},&out));}
 using namespace cad::machining52;Contour f;Plan path;req(contour(f,&path));req(path.moves.size()==21);std::cout<<"Default contour: "<<path.moves.size()<<" moves, "<<path.distance<<" mm, "<<path.seconds<<" s\n";auto good=path;auto invalid=f;invalid.depth=invalid.thickness;req(!contour(invalid,&path)&&path.distance==good.distance);invalid=f;invalid.x=5;req(!contour(invalid,&path));invalid=f;invalid.diameter=30;req(!contour(invalid,&path));invalid=f;invalid.feed=std::numeric_limits<double>::quiet_NaN();req(!contour(invalid,&path));
 for(int i=0;i<1000;++i){f.diameter=1+18*u(rng);f.x=f.diameter+1;f.y=f.diameter+2;f.partWidth=5+80*u(rng);f.partHeight=5+60*u(rng);f.width=f.x+f.partWidth+f.diameter+1;f.height=f.y+f.partHeight+f.diameter+1;f.depth=.5+4*u(rng);f.stepDown=.5;f.clockwise=i%2;req(contour(f,&path));const double r=f.diameter/2;double x=0,y=0,z=f.safeZ;int cuts=0;double twiceArea=0;for(const auto& m:path.moves){req(m.x>=r-1e-9&&m.x<=f.width-r+1e-9&&m.y>=r-1e-9&&m.y<=f.height-r+1e-9);if(m.kind=="FEED_XY"){req(m.z==z&&z<0);req(near(x,m.x)||near(y,m.y));req(near(x,m.x)?(near(x,f.x-r)||near(x,f.x+f.partWidth+r)):(near(y,f.y-r)||near(y,f.y+f.partHeight+r)));twiceArea+=x*m.y-y*m.x;}if(m.kind=="FEED_Z")++cuts;x=m.x;y=m.y;z=m.z;}req(z==f.safeZ&&cuts==int(std::ceil(f.depth/f.stepDown)));req(f.clockwise?twiceArea<0:twiceArea>0);cad::neutral49::Plan combined;req(cad::machining50::combine({path,path},f.safeZ,f.depth,&combined));req(combined.moves.size()==2*path.moves.size());}
 std::cout<<checks<<" S52 assertions passed (1000 linked intervals, 1000 contour layouts)\n";
}
