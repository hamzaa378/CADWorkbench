#include "core/ChangeHandoffGate.h"
#include <iostream>
#include <stdexcept>
using namespace cad::production;
static int checks=0;
static void req(bool x){++checks;if(!x)throw std::runtime_error("change handoff check "+std::to_string(checks));}
int main(){try{
 const std::vector<BodyRecord> before={
  {"sketch","g1","m1","SKU-1","A","tool/upper","c1",{}},
  {"plate","b1","m2","SKU-2","A","tool/upper","c2",{"sketch"}}};
 auto now=before;now[0].geometryToken="g2";now[0].revision="B";
 auto s=std::vector<SheetRecord>{{"DW01","plate",{"sketch","plate"},true,{},"s1"}};
 ChangeHandoffDecision out;std::string error;
 req(assessChangeHandoff(before,now,s,s,{},&out,&error));
 req(!out.readyForUnissuedPackage&&!out.blockers.empty());
 req(assessChangeHandoff(before,now,s,s,{"DW01"},&out,&error));
 req(out.readyForUnissuedPackage&&out.affectedBodyIds.size()==2);
 req(out.affectedAssemblies==std::vector<std::string>{"tool/upper"});
 req(out.status=="UNISSUED_REVIEW_ONLY");
 req(!assessChangeHandoff(before,now,s,s,{"DW01","DW01"},&out,&error));
 req(out.readyForUnissuedPackage);
 req(assessChangeHandoff(before,now,s,s,{"UNKNOWN"},&out,&error));
 req(!out.readyForUnissuedPackage);
 auto stale=s;stale[0].sourcesCurrent=false;
 req(assessChangeHandoff(before,now,s,stale,{"DW01"},&out,&error));
 req(!out.readyForUnissuedPackage);
 auto unadvanced=now;unadvanced[0].revision="A";
 req(assessChangeHandoff(before,unadvanced,s,s,{"DW01"},&out,&error));
 req(!out.readyForUnissuedPackage);
 req(assessChangeHandoff(before,before,s,s,{},&out,&error));
 req(!out.readyForUnissuedPackage);
 auto cycle=now;cycle[0].dependsOn={"plate"};
 req(!assessChangeHandoff(before,cycle,s,s,{"DW01"},&out,&error));
 for(int i=0;i<1000;++i){
  req(assessChangeHandoff(before,now,s,s,{"DW01"},&out,&error));
  req(out.readyForUnissuedPackage);
 }
 std::cout<<checks<<" change-controlled unissued handoff checks passed\n";
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
