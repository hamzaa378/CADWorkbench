#include "core/ManufacturingHolePatterns.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
namespace {int assertions=0;void check(bool value,const char* message){++assertions;if(!value)throw std::runtime_error(message);} }
int main(){try{
    using namespace cad::hole_patterns;
    std::vector<Point2> result;std::string reason;
    check(grid(0,0,1,2,3,12,8,0,&result,&reason),"2x3 grid");
    check(result.size()==6,"six locations");
    check(std::abs(result.front().u+6)<1e-12&&std::abs(result.front().v+8)<1e-12,"centered grid");
    check(std::abs(result.back().u-6)<1e-12&&std::abs(result.back().v-8)<1e-12,"last station");
    check(grid(4,3,1,2,1,10,0,90,&result,&reason),"rotated grid");
    check(std::abs(result[0].u-4)<1e-9&&std::abs(result[0].v+2)<1e-9,"rotation frame");
    check(std::abs(result[1].v-8)<1e-9,"rotated next hole");
    const auto saved=result;
    check(!grid(0,0,2,2,2,4,10,0,&result,&reason),"touching pattern invalid");
    check(result.size()==saved.size()&&result[0].u==saved[0].u,"grid failure atomic");
    check(!grid(0,0,1,1,1,0,0,0,&result,&reason),"one point not a pattern");
    check(!grid(0,0,1,11,1,4,0,0,&result,&reason),"grid column maximum");
    check(!grid(0,0,1,2,2,4,4,181,&result,&reason),"grid rotation range");
    check(!grid(std::numeric_limits<double>::quiet_NaN(),0,1,2,1,5,0,0,&result,&reason),"grid nonfinite");
    check(boltCircle(0,0,1,4,20,0,&result,&reason),"four bolt circle holes");
    check(result.size()==4,"bolt count");
    check(std::abs(result[0].u-10)<1e-10&&std::abs(result[0].v)<1e-10,"bolt first center");
    check(std::abs(result[1].u)<1e-9&&std::abs(result[1].v-10)<1e-9,"bolt second center");
    check(boltCircle(1,2,1,3,20,30,&result,&reason),"rotated 3 station circle");
    check(std::abs(result.front().u-(1+10*std::cos(std::numbers::pi/6)))<1e-9,"angled bolt center");
    check(!boltCircle(0,0,3,8,12,0,&result,&reason),"overlapping PCD rejected");
    check(result.size()==3,"bolt rejection atomic");
    check(!boltCircle(0,0,1,25,12,0,&result,&reason),"bolt count limit");
    check(!boltCircle(0,0,1,4,-2,0,&result,&reason),"negative PCD");
    check(!boltCircle(0,0,1,4,20,361,&result,&reason),"angle range");
    check(!boltCircle(0,0,1,4,20,0,nullptr,&reason),"null destination");
    // Sprint 19: verify physical plate web, edge and fixture keep-out margins.
    const std::vector<Point2> plate{{-20,-20},{20,-20},{20,20},{-20,20}};
    PatternClearance screen;
    check(grid(0,0,1,2,2,10,10,0,&result,&reason),"inspection grid generated");
    check(inspectPatternOnPlate(result,1,plate,{},2,3,1,&screen,&reason),"plate grid screened");
    check(screen.accepted&&screen.rejectedEdges==0&&screen.rejectedPairs==0,
          "good shop pattern unexpectedly rejected");
    check(std::abs(screen.minimumEdgeLigamentMm-14)<1e-8,"plate edge ligament computed");
    check(std::abs(screen.minimumHoleWebMm-8)<1e-8,"nearest bore web computed");
    check(inspectPatternOnPlate(result,1,plate,{{{5,5},1}},2,3,1,&screen,&reason),
          "keep-out screening rejected valid input");
    check(!screen.accepted&&screen.rejectedKeepOuts==1&&
          std::abs(screen.minimumKeepOutGapMm+2)<1e-8,"fixture exclusion not detected");
    check(inspectPatternOnPlate(result,1,plate,{},15,9,1,&screen,&reason),
          "screening reported shop failure as malformed geometry");
    check(!screen.accepted&&screen.rejectedEdges==4&&screen.rejectedPairs==4,
          "shop web and edge failures not counted separately");
    check(inspectPatternOnPlate({{0,0},{25,0}},1,plate,{},0,0,0,&screen,&reason),
          "out-of-plate center should be a disposition, not a structural error");
    check(!screen.accepted&&screen.rejectedEdges==1&&
          screen.minimumEdgeLigamentMm<0,"outside material was allowed");
    const auto before=screen;
    check(!inspectPatternOnPlate({{0,0}},1,{{0,0},{20,20},{0,20},{20,0}},
          {},1,1,1,&screen,&reason),"self intersecting plate accepted");
    check(screen.accepted==before.accepted&&screen.rejectedEdges==before.rejectedEdges,
          "invalid plate modified caller report");
    check(!inspectPatternOnPlate({{0,0}},1,plate,{{{0,0},-1}},0,0,0,&screen,&reason),
          "negative fixture exclusion radius accepted");
    check(!inspectPatternOnPlate({{NAN,0}},1,plate,{},0,0,0,&screen,&reason),
          "nonfinite hole accepted");
    check(!inspectPatternOnPlate({{0,0}},1,plate,{},0,0,0,nullptr,&reason),
          "missing inspection output accepted");
    // Concave plates must be checked by point-in-polygon, not just bounds.
    const std::vector<Point2> concave{{0,0},{20,0},{20,5},{5,5},{5,20},{0,20}};
    check(inspectPatternOnPlate({{16,16}},1,concave,{},0,0,0,&screen,&reason),
          "concave plate screening malformed");
    check(!screen.accepted&&screen.rejectedEdges==1,"concave notch allowed an outside bore");
    const std::vector<Point2> plateClockwise{{-20,-20},{-20,20},{20,20},{20,-20}};
    check(inspectPatternOnPlate({{0,0}},1,plateClockwise,{},0,0,0,&screen,&reason),
          "clockwise plate polygon rejected");
    check(screen.accepted,"clockwise plate containment failed");
    std::cout<<assertions<<" manufacturing hole pattern assertions passed\n";
    return 0;
} catch(const std::exception& exception){std::cerr<<"FAIL "<<exception.what()<<'\n';return 1;}}
