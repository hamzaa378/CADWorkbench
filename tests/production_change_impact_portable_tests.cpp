#include "core/ProductionChangeImpact.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace cad::production;
static int checks=0;
static void req(bool x,const char* message){++checks;if(!x)throw std::runtime_error(message);}
int main(){try{
 const std::vector<BodyRecord> before={
   {"sketch","s1","m1","SK-001","A","Cell","definition-sketch",{}},
   {"plate","p1","mp1","PL-001","A","Cell","definition-plate",{"sketch"}},
   {"bolt","b1","mb1","BOLT-101","A","Cell","bolt-type",{}},
   {"old","o1","mo1","OLD","A","Cell","old-definition",{}}
 };
 const std::vector<BodyRecord> after={
   {"bolt","b1","mb1","BOLT-101","A","Cell","bolt-type",{}},
   {"plate","p1","mp1","PL-001","A","Cell","definition-plate",{"sketch"}},
   {"sketch","s2","m2","SK-001","B","Cell","definition-sketch",{}},
   {"new","n1","mn1","NEW","B","Cell","new-definition",{"plate"}}
 };
 const std::vector<SheetRecord> sheetsBefore={{"sheet","plate",{"plate","sketch"},true,{}}};
 const std::vector<SheetRecord> sheetsAfter={{"sheet","plate",{"plate","sketch"},true,{}}};
 ChangeImpactReport out;std::string error;
 req(analyzeProductionChange(before,after,sheetsBefore,sheetsAfter,&out,&error),"valid change impact");
 req(out.added==1&&out.removed==1&&out.geometryChanged==1,"direct revision inventory");
 req(out.indirect==1&&out.affectedDrawingSheets==std::vector<std::string>{"sheet"},"transitive affected review");
 req(!out.affectedAssemblyPaths.empty()&&out.affectedAssemblyPaths[0]=="Cell","assembly issue register");
 auto b=std::find_if(out.bodies.begin(),out.bodies.end(),[](const auto& x){return x.id=="plate";});
 req(b!=out.bodies.end()&&b->kind==ImpactKind::DownstreamRebuild&&b->causedBy.size()==1&&b->causedBy[0]=="sketch","transitive unchanged body flagged");
 req(out.readyForReview&&out.requiresIndependentReview,"change requires independent review but no stale source");
 auto bad=after;bad[1].dependsOn={"sketch","bolt"};bad[2].dependsOn={"plate"};
 ChangeImpactReport prior=out;
 req(!analyzeProductionChange(before,bad,sheetsBefore,sheetsAfter,&out,&error),"cycle rejected");
 req(out.added==prior.added&&out.removed==prior.removed,"cycle fail leaves output untouched");
 auto missing=after;missing[1].dependsOn={"absent"};
 req(analyzeProductionChange(before,missing,sheetsBefore,sheetsAfter,&out,&error),"missing source is review blocker");
 req(!out.blockingIssues.empty(),"missing source not silently skipped");
 auto unchanged=before;std::reverse(unchanged.begin(),unchanged.end());
 req(analyzeProductionChange(before,unchanged,sheetsBefore,sheetsBefore,&out,&error),"permutation invariant");
 req(out.added==0&&out.removed==0&&out.indirect==0&&out.geometryChanged==0,"no spurious impact");
 auto changedSheet=sheetsBefore;changedSheet[0].contentToken="new-annotation-token";
 req(analyzeProductionChange(before,before,sheetsBefore,changedSheet,&out,&error),"drawing content-only change accepted");
 req(out.affectedDrawingSheets==std::vector<std::string>{"sheet"},"annotation edit triggers independent drawing review");
 auto stale=before;stale[0].geometryToken="different";
 req(analyzeProductionChange(before,stale,sheetsBefore,sheetsBefore,&out,&error),"unadvanced geometry parsed");
 req(!out.readyForReview&&out.bodies[0].revisionNotAdvanced==false,"out sorted not original order");
 req(std::any_of(out.bodies.begin(),out.bodies.end(),[](const auto& x){return x.id=="sketch"&&x.revisionNotAdvanced;}),"unadvanced revision flagged");
 std::cout<<checks<<" production change impact checks passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
