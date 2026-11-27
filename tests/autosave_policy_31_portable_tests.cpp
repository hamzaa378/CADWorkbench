#include "core/AutosavePolicy31.h"
#include <iostream>
#include <stdexcept>
using namespace cad::autosave31;
static int checks=0;
static void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
int main(){try{
 State s;
 check(decide(s,10000,60000,"revision-a")==Decision::Snapshot,"first snapshot blocked");
 check(acknowledge(&s,10000,"revision-a"),"receipt not recorded");
 check(s.snapshotCount==1,"snapshot count incorrect");
 check(decide(s,10001,60000,"revision-a")==Decision::Unchanged,"unchanged accepted");
 check(decide(s,20000,60000,"revision-b")==Decision::TooSoon,"rate limit ignored");
 check(decide(s,70000,60000,"revision-b")==Decision::Snapshot,"new revision blocked");
 check(!acknowledge(&s,5000,"revision-b"),"clock regression accepted");
 check(acknowledge(&s,70000,"revision-b"),"next snapshot not tracked");
 check(decide(s,50000,60000,"revision-c")==Decision::Invalid,"clock regression was not rejected");
 check(decide(s,80000,0,"revision-c")==Decision::Invalid,"invalid interval accepted");
 for(int i=0;i<1000;++i){
   const auto stamp=130000LL+static_cast<long long>(i)*60000;
   const auto rev="revision-"+std::to_string(i);
   check(decide(s,stamp,60000,rev)==Decision::Snapshot,"valid recovery cadence blocked");
   check(acknowledge(&s,stamp,rev),"recovery history not recorded");
 }
 check(s.snapshotCount==1002,"history count incorrect");
 std::cout<<"PASS Sprint31 autosave policy: "<<checks<<" assertions\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}}
