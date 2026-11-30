#include "core/DimensionalInspection86.h"
#include <iostream>
#include <limits>
#include <cstdlib>
using namespace cad::inspection86;
int main(){
 int n=0;const auto check=[&](bool b){++n;if(!b){std::cerr<<"Failed assertion "<<n<<'\n';std::exit(1);}};
 Report r;std::string error;
 const std::vector<Requirement> req{{"length",20,19.9,20.1},{"ordinate",-5,-5.2,-4.9},{"diameter",6,5.95,6.05}};
 std::vector<Measurement> m{{"diameter",6.04,.02},{"length",20,.02},{"ordinate",-5.3,.01}};
 check(evaluate(req,m,&r,&error));check(r.passed==1&&r.failed==1&&r.review==1);check(r.rows[0].requirement.id=="length");check(r.rows[1].decision==Decision::Fail);check(r.rows[2].decision==Decision::Review);
 auto bad=m;bad[0].id="length";check(!evaluate(req,bad,&r));check(r.passed==1&&r.rows.size()==3);
 bad=m;bad[0].id="unknown";check(!evaluate(req,bad,&r));bad=m;bad[0].uncertainty=-1;check(!evaluate(req,bad,&r));bad=m;bad[0].value=std::numeric_limits<double>::quiet_NaN();check(!evaluate(req,bad,&r));
 check(!evaluate(req,{},&r));check(!evaluate({}, {},&r));check(!evaluate(req,m,nullptr));
 check(evaluate({{"x",0,0,0}},{{"x",0,0}},&r)&&r.review==1);
 check(evaluate({{"x",10,9,11}},{{"x",9,0}},&r)&&r.review==1);
 check(evaluate({{"x",10,9,11}},{{"x",8,1}},&r)&&r.review==1);
 check(!evaluate({{"x",10,11,12}},{{"x",10,0}},&r));
 for(int i=-500;i<=500;++i){double v=i/100.0;for(double u:{0.,.01,.1,.5,1.}){
   check(evaluate({{"x",0,-1,1}},{{"x",v,u}},&r));auto d=r.rows[0].decision;
   check(d!=Decision::Pass||(v-u>-1&&v+u<1));check(d!=Decision::Fail||(v+u<-1||v-u>1));
   Report mirror;check(evaluate({{"x",0,-1,1}},{{"x",-v,u}},&mirror));check(d==mirror.rows[0].decision);
 }}
 std::cout<<n<<" assertions passed\n";
}
