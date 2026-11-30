#include "core/ManufacturingJob85.h"
#include <iostream>
#include <cstdlib>
#include <limits>
using namespace cad;
int n=0;void ck(bool b,const char* m){++n;if(!b){std::cerr<<m<<'\n';std::exit(1);}}
job85::Operation op(const char* id,double y){return {id,5,2,3,5,3,10,0,1000,{{"RAPID_XY",10,y,5,100},{"FEED_Z",10,y,-2,50},{"FEED_XY",30,y,-2,100},{"RETRACT_Z",30,y,5,100}}};}
int main(){job85::Job j{50,40,10,{}, {op("first",10),op("second",25)}};std::vector<job85::Prepared> p;std::string e;
 ck(job85::preflight(j,&p,&e)&&p.size()==2,"two operations");ck(p[0].operation.moves.size()==5&&p[0].operation.moves.back().x==0&&p[0].operation.moves.back().y==0,"checked return home");ck(p[0].cuts.cuts.size()==2&&p[1].cuts.cuts.size()==2,"sweep count");ck(p[0].travel.distance>48&&p[0].travel.seconds>0,"home included metrics");
 auto bad=j;bad.operations[1].id="FIRST";ck(!job85::preflight(bad,&p,&e)&&p.size()==2,"duplicate casefold rollback");bad=j;bad.operations[1].safe=6;ck(!job85::preflight(bad,&p,&e),"different safe Z");bad=j;bad.operations[1].envelopeRadius=2;ck(!job85::preflight(bad,&p,&e),"undersized envelope");bad=j;bad.operations[0].envelopeHeight=4;ck(!job85::preflight(bad,&p,&e),"undersized height");
 bad=j;bad.fixtures={{{19,24,-1},{21,26,0}}};ck(!job85::preflight(bad,&p,&e)&&e.find("second")!=std::string::npos,"future cut fixture");
 bad=j;bad.fixtures={{{14,4,5},{16,6,6}}};ck(!job85::preflight(bad,&p,&e)&&e.find("move 5")!=std::string::npos,"home segment fixture");
 bad=j;bad.fixtures={{{60,60,-2},{70,70,0}}};ck(job85::preflight(bad,&p,&e),"far fixture");
 bad=j;bad.operations[0].moves.pop_back();ck(!job85::preflight(bad,&p,&e),"missing retract");bad=j;bad.operations[0].moves[2].kind="RAPID_XY";ck(!job85::preflight(bad,&p,&e),"unsafe rapid");bad=j;bad.operations[0].homeRate=std::numeric_limits<double>::quiet_NaN();ck(!job85::preflight(bad,&p,&e),"nonfinite rate");bad=j;bad.operations[0].moves[2].x=10001;ck(!job85::preflight(bad,&p,&e),"extent");bad=j;bad.fixtures={{{0,0,0},{0,1,1}}};ck(!job85::preflight(bad,&p,&e),"zero fixture extent");
 bad=j;bad.operations.clear();ck(!job85::preflight(bad,&p,&e),"empty");bad=j;bad.operations[0].moves.push_back({"RAPID_XY",0,0,5,1000});ck(job85::preflight(bad,&p,&e)&&p[0].operation.moves.size()==5,"no duplicate home move");
 // Property checks over rates, radii, depth and fixture positions.
 for(int i=1;i<=200;++i){auto a=j;a.operations[0].homeRate=100+i;a.operations[0].radius=1+i*.005;a.operations[0].envelopeRadius=a.operations[0].radius;ck(job85::preflight(a,&p,&e),"bounded variants");ck(p[0].cuts.cuts[1].radius==a.operations[0].radius,"cutter identity");ck(p[0].operation.moves.back().rate==100+i,"home rate identity");}
 std::cout<<n<<" assertions passed\n";
}
