#pragma once
// Sprint 20: sufficient worst-case clearance proof under bounded centre
// position, positive bore-radius and fixture enlargement errors. Explicit
// shop-specific tolerances in millimetres. This is NOT a 3D drill/cut or
// GD&T position-zone certification.
#include "ManufacturingHolePatterns.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace cad::hole_patterns {
struct HoleVariation {double maxCenterOffsetMm=0,maxRadiusIncreaseMm=0;};
struct KeepOutVariation {double maxCenterOffsetMm=0,maxRadiusIncreaseMm=0;};
struct WorstCasePatternResult {
    bool guaranteedClear=false;
    double edgeMarginMm=std::numeric_limits<double>::infinity();
    double webMarginMm=std::numeric_limits<double>::infinity();
    double keepOutMarginMm=std::numeric_limits<double>::infinity();
    std::vector<std::size_t> edgeViolations;
    std::vector<std::size_t> webViolationsFirst,webViolationsSecond;
    std::vector<std::size_t> keepOutViolationsHole,keepOutViolationsZone;
};
inline bool reviewPatternWithTolerances(
        const std::vector<Point2>& holes,double nominalRadiusMm,
        const std::vector<HoleVariation>& holeVariations,
        const std::vector<Point2>& plate,
        const std::vector<KeepOutCircle>& keepOuts,
        const std::vector<KeepOutVariation>& fixtureVariations,
        double minimumEdgeMm,double minimumWebMm,double minimumKeepOutMm,
        WorstCasePatternResult* result,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!result||holes.size()!=holeVariations.size()||
       keepOuts.size()!=fixtureVariations.size())
       return fail("Each hole and keep-out must have an aligned uncertainty budget.");
    const auto allowed=[](double x){return std::isfinite(x)&&x>=0&&x<=1e5;};
    for(const auto& v:holeVariations)
        if(!allowed(v.maxCenterOffsetMm)||!allowed(v.maxRadiusIncreaseMm))
            return fail("Invalid hole centre or bore-size uncertainty.");
    for(const auto& v:fixtureVariations)
        if(!allowed(v.maxCenterOffsetMm)||!allowed(v.maxRadiusIncreaseMm))
            return fail("Invalid fixture placement or radius uncertainty.");
    PatternClearance base;
    if(!inspectPatternOnPlate(holes,nominalRadiusMm,plate,keepOuts,
                             minimumEdgeMm,minimumWebMm,minimumKeepOutMm,&base,error))
        return false;
    WorstCasePatternResult staged;
    const auto n=plate.size();
    for(std::size_t i=0;i<holes.size();++i){
        double nearest=std::numeric_limits<double>::infinity();
        for(std::size_t e=0;e<n;++e)
            nearest=std::min(nearest,detail::distanceToSegment(holes[i],plate[e],plate[(e+1)%n]));
        const bool inside=detail::insidePolygon(plate,holes[i]);
        const double signedEdgeDistance=inside?nearest:-nearest;
        const double guarantee=signedEdgeDistance-nominalRadiusMm-
             holeVariations[i].maxCenterOffsetMm-holeVariations[i].maxRadiusIncreaseMm-minimumEdgeMm;
        staged.edgeMarginMm=std::min(staged.edgeMarginMm,guarantee);
        if(guarantee < -1e-9)staged.edgeViolations.push_back(i);
        for(std::size_t k=0;k<keepOuts.size();++k){
            const double margin=detail::distance(holes[i],keepOuts[k].center)-
                nominalRadiusMm-holeVariations[i].maxRadiusIncreaseMm-
                holeVariations[i].maxCenterOffsetMm-keepOuts[k].radiusMm-
                fixtureVariations[k].maxRadiusIncreaseMm-
                fixtureVariations[k].maxCenterOffsetMm-minimumKeepOutMm;
            staged.keepOutMarginMm=std::min(staged.keepOutMarginMm,margin);
            if(margin < -1e-9){
                staged.keepOutViolationsHole.push_back(i);
                staged.keepOutViolationsZone.push_back(k);
            }
        }
        for(std::size_t j=i+1;j<holes.size();++j){
            const double margin=detail::distance(holes[i],holes[j])-2*nominalRadiusMm-
                holeVariations[i].maxCenterOffsetMm-holeVariations[j].maxCenterOffsetMm-
                holeVariations[i].maxRadiusIncreaseMm-holeVariations[j].maxRadiusIncreaseMm-
                minimumWebMm;
            staged.webMarginMm=std::min(staged.webMarginMm,margin);
            if(margin < -1e-9){staged.webViolationsFirst.push_back(i);staged.webViolationsSecond.push_back(j);}
        }
    }
    staged.guaranteedClear=staged.edgeViolations.empty()&&staged.webViolationsFirst.empty()&&
                            staged.keepOutViolationsHole.empty();
    *result=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::hole_patterns
