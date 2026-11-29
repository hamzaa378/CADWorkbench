#include "core/ManufacturingStock80.h"
#include "core/JointReassociation75.h"
#include <iostream>
#include <cstdlib>
using namespace cad;
int n=0;void ck(bool b,const char* m){++n;if(!b){std::cerr<<m<<'\n';std::exit(1);}}
bool close(double a,double b){return std::abs(a-b)<1e-8;}
int main(){using namespace stock80;Frame f;std::string error;
 ck(frame({10,20,30},{0,2,0},{0,0,3},&f,&error),"orthogonal frame");auto p=local(f,{7,24,35});ck(close(p[0],4)&&close(p[1],3)&&close(p[2],5),"world to rotated stock");
 auto previous=f;ck(!frame({0,0,0},{1,0,0},{1,0,1},&f,&error)&&f.origin==previous.origin,"nonorthogonal rollback");ck(!frame({0,0,0},{0,0,0},{0,0,1},&f),"zero direction");
 for(int angle=0;angle<360;++angle){double a=angle*std::numbers::pi/180;ck(frame({10,20,30},{std::cos(a),std::sin(a),0},{0,0,1},&f),"rotated frame");auto localP=local(f,{10+3*f.x[0]+4*f.y[0],20+3*f.x[1]+4*f.y[1],35});ck(close(localP[0],3)&&close(localP[1],4)&&close(localP[2],5),"rotated point");}
 std::vector<neutral49::Move> moves{{"RAPID_XY",10,10,5,100},{"FEED_Z",10,10,-2,50},{"FEED_XY",30,10,-2,100},{"RETRACT_Z",30,10,5,100}};
 Plan plan80;ck(plan(moves,5,2,50,40,10,3,5,&plan80,&error),"valid stock");ck(plan80.cuts.size()==2&&plan80.cuts[0].plunge&&!plan80.cuts[1].plunge,"plunge and continuous capsule inventory");ck(plan80.cuts[1].a[0]==10&&plan80.cuts[1].b[0]==30,"sweep endpoints");
 ck(!plan(moves,5,2,50,40,2,3,5,&plan80,&error)&&plan80.cuts.size()==2,"retained base rollback");ck(!plan(moves,5,2,50,40,10,3,1,&plan80),"short flute");ck(!plan(moves,5,2,50,40,10,30,5,&plan80),"oversized tool");auto bad=moves;bad[2].kind="RAPID_XY";ck(!plan(bad,5,2,50,40,10,3,5,&plan80),"rapid below stock");bad=moves;bad.pop_back();ck(!plan(bad,5,2,50,40,10,3,5,&plan80),"missing retract");
 using namespace joint71;Cylinder prior{{0,0,0},{0,0,1},5},a=prior,b{{0,0,1000},{5e-8,0,1},5};anchor75::Frame af;ck(coaxial(a,b)&&!coaxial(b,a),"asymmetric distant axis witness");ck(!anchor75::rebind(prior,a,b,false,&af),"reject asymmetric anchor");
 std::cout<<n<<" assertions passed\n";
}
