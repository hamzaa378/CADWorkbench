#include "core/DrawingCascade31.h"
#include <iostream>
#include <stdexcept>
using namespace cad::drawing31;
static int checks=0;
static void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
int main(){try{
 std::vector<Sheet> batch;
 for(int i=0;i<128;++i){Sheet s;s.id="sheet"+std::to_string(i);s.revision="B";
   s.sourceToken="old";s.currentSourceToken="new";s.revisionAdvanced=(i%2==0);
   for(int j=0;j<4;++j)s.annotations.push_back({"mark"+std::to_string(j),"part","old","new",j%2==0,j%2==0});
   batch.push_back(s);
 }
 Audit out;std::string error;
 check(evaluate(batch,&out,&error),"valid drawing inventory rejected");
 check(out.staleSheets.size()==128&&out.staleAnnotations.size()==512,"stale evidence incomplete");
 check(out.repairableAnnotations.size()==128,"unauthorized repair counted as safe");
 check(out.blockedAnnotations.size()==384,"missing blockers");
 check(!out.readyForReview,"stale drawing declared released");
 const auto before=out;
 batch[1].id=batch[0].id;
 check(!evaluate(batch,&out,&error),"duplicate sheet accepted");
 check(out.blockedAnnotations==before.blockedAnnotations,"failed preflight changed report");
 batch[1].id="sheet1";
 for(auto& s:batch){s.sourceToken=s.currentSourceToken;s.revisionAdvanced=false;
   for(auto& a:s.annotations)a.oldToken=a.currentToken;}
 check(evaluate(batch,&out,&error)&&out.readyForReview,"unchanged drawings rejected");
 check(out.staleAnnotations.empty()&&out.blockedAnnotations.empty(),"clean sheet reported stale");
 std::cout<<"PASS Sprint31 drawing cascade: "<<checks<<" assertions, 128 sheets/512 annotations\n";return 0;
}catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<"\n";return 1;}}
