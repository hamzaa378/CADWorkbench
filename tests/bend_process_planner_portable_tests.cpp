#include "core/BendProcessPlanner.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace cad::sheet;
static int total=0;static void req(bool c,const char* msg){++total;if(!c)throw std::runtime_error(msg);}
int main(){try{
    BendSequenceReport development;std::string error;
    req(inspectBendSequence({12,14,20,15},1,{{90,2,.33},{-90,2,.33},{90,2,.33}},&development,&error),"make three bends");
    BendProcessPlan plan;
    std::vector<BendOperationConstraint> op={{1,1,{}},{2,2,{}},{3,1,{1}}};
    req(planBendProcess(development,op,{10,120},&plan,&error),"constrained optimization");
    req(plan.feasible&&plan.steps.size()==3,"three bend process");
    req(plan.approachChanges==1,"minimum setup changes");
    req(std::find_if(plan.steps.begin(),plan.steps.end(),[](auto st){return st.stationNumber==1;})<std::find_if(plan.steps.begin(),plan.steps.end(),[](auto st){return st.stationNumber==3;}),"precedence and setup optimization");
    auto previous=plan;
    req(!planBendProcess(development,{{1,1,{}},{1,2,{}},{3,1,{}}},{10,120},&plan,&error),"duplicated station refused");
    req(plan.steps.size()==previous.steps.size(),"invalid input atomic");
    op[0].requiredBefore={3};
    req(planBendProcess(development,op,{10,120},&plan,&error),"cyclic requirements are disposition");
    req(!plan.feasible&&plan.steps.empty(),"cyclic precedence blocks");
    op[0].requiredBefore.clear();
    req(planBendProcess(development,op,{100,120},&plan,&error),"insufficient grip disposition");
    req(!plan.feasible&&plan.stationsOutsideToolingLimits.size()==3,"tool grip failure enumerated");
    op[0].allowedApproachMask=4;
    req(!planBendProcess(development,op,{1,120},&plan,&error),"unknown approach mask invalid");
    op[0].allowedApproachMask=3;
    req(planBendProcess(development,op,{10,120},&plan,&error),"either front/rear");
    req(plan.feasible&&plan.approachChanges<=1,"free approach cannot worsen setup optimum");
    std::cout<<total<<" bend process assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
