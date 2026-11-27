#include "core/HolePatternToleranceReview.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
using namespace cad::hole_patterns;
static int checks=0;static void check(bool test,const char* why){++checks;if(!test)throw std::runtime_error(why);}
int main(){try{
    std::string err;WorstCasePatternResult r;
    const std::vector<Point2> plate{{-20,-20},{20,-20},{20,20},{-20,20}};
    const std::vector<Point2> holes{{-5,0},{5,0}};
    std::vector<HoleVariation> budgets(2,{0.1,0.1});
    check(reviewPatternWithTolerances(holes,1,budgets,plate,{}, {},2,3,0,&r,&err),"basic inspect");
    check(r.guaranteedClear,"basic accepted");
    check(std::abs(r.edgeMarginMm-11.8)<1e-10,"edge guaranteed margin");
    check(std::abs(r.webMarginMm-4.6)<1e-10,"web guaranteed margin");
    budgets[0].maxCenterOffsetMm=5;budgets[1].maxCenterOffsetMm=5;
    check(reviewPatternWithTolerances(holes,1,budgets,plate,{}, {},2,3,0,&r,&err),"rejected disposition not input error");
    check(!r.guaranteedClear&&r.webViolationsFirst.size()==1,"adversarial web collapse detected");
    const auto old=r;budgets[0].maxCenterOffsetMm=std::numeric_limits<double>::infinity();
    check(!reviewPatternWithTolerances(holes,1,budgets,plate,{}, {},2,3,0,&r,&err),"infinite uncertainty rejected");
    check(r.webMarginMm==old.webMarginMm,"malformed request atomic");
    budgets[0].maxCenterOffsetMm=0.1;budgets[1].maxCenterOffsetMm=0.1;
    const std::vector<KeepOutCircle> zones{{{10,0},1}};
    check(reviewPatternWithTolerances(holes,1,budgets,plate,zones,{{2,1}},2,3,0,&r,&err),"fixture tolerance evaluated");
    check(!r.guaranteedClear&&r.keepOutViolationsHole.size()==1,"expanded fixture collision");
    check(reviewPatternWithTolerances({{19,0}},1,{{0.01,0}},plate,{}, {},0,0,0,&r,&err),"edge boundary screening");
    check(!r.guaranteedClear&&!r.edgeViolations.empty(),"uncertain bore over edge");
    check(!reviewPatternWithTolerances(holes,1,{{0,0}},plate,{}, {},0,0,0,&r,&err),"short hole budget refused");
    check(!reviewPatternWithTolerances(holes,1,budgets,plate,zones, {},0,0,0,&r,&err),"short zone budget refused");
    check(!reviewPatternWithTolerances(holes,1,budgets,{{0,0},{1,1},{0,1},{1,0}}, {}, {},0,0,0,&r,&err),"self crossing plate refused");
    // Monotonicity: increasing bounded positional uncertainty NEVER improves
    // guaranteed minimum web or edge clearance.
    double beforeEdge=0,beforeWeb=0;
    for(int t=0;t<100;++t){
       const double delta=0.01*t;
       budgets={{delta,0.03},{delta,0.03}};
       check(reviewPatternWithTolerances(holes,1,budgets,plate,{}, {},2,3,0,&r,&err),"valid monotonic study");
       if(t){check(r.edgeMarginMm<=beforeEdge+1e-12&&r.webMarginMm<=beforeWeb+1e-12,"tolerance growth improved margin");}
       beforeEdge=r.edgeMarginMm;beforeWeb=r.webMarginMm;
    }
    std::cout<<checks<<" worst-case hole tolerance assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
