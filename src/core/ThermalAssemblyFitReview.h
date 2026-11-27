#pragma once
// Sprint 20: conservative uniform-temperature tolerance-chain audit. Each
// signed nominal length expands linearly about a stated reference temperature.
// Linear thermal expansion and unchanged manufacturing deviation widths are
// explicit assumptions. No transient gradient, creep, buckling, joint contact
// or nonlinear material law is modeled.
#include "AssemblyToleranceBudget.h"
#include <cmath>
#include <string>
#include <vector>
namespace cad::workshop {
struct ThermalToleranceTerm {
    ToleranceTerm dimension;
    double alphaPerKelvin=0.0;        // can be negative for special materials
    double referenceTemperatureC=20.0;
};
struct ThermalFitReview {
    double temperatureLowC=0.0,temperatureHighC=0.0;
    double overallWorstMinMm=0,overallWorstMaxMm=0;
    double minimumMarginMm=0,maximumMarginMm=0;
    double worstTemperatureForLowC=0,worstTemperatureForHighC=0;
    bool guaranteedAcrossRange=false;
};
inline bool assessThermalFitRange(const std::vector<ThermalToleranceTerm>& input,
     double lowC,double highC,double requiredMinMm,double allowedMaxMm,
     ThermalFitReview* result,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!result||input.empty()||input.size()>256||!std::isfinite(lowC)||
       !std::isfinite(highC)||lowC>highC||lowC < -273.15||highC>1000||
       !std::isfinite(requiredMinMm)||!std::isfinite(allowedMaxMm)||
       requiredMinMm>allowedMaxMm)
        return fail("Invalid uniform thermal range or fit acceptance bounds.");
    std::vector<ToleranceTerm> atLow,atHigh;
    for(const auto& term:input){
        if(!std::isfinite(term.alphaPerKelvin)||
           std::abs(term.alphaPerKelvin)>0.01||
           !std::isfinite(term.referenceTemperatureC)||
           !std::isfinite(term.dimension.nominalMm)||
           term.referenceTemperatureC<-273.15||term.referenceTemperatureC>1000)
            return fail("Material thermal coefficient, reference temperature or dimension invalid.");
        const auto expand=[&](double temperature,ToleranceTerm* out){
            *out=term.dimension;
            out->nominalMm+=term.dimension.nominalMm*term.alphaPerKelvin*
                              (temperature-term.referenceTemperatureC);
            return std::isfinite(out->nominalMm);
        };
        ToleranceTerm a,b;
        if(!expand(lowC,&a)||!expand(highC,&b))return fail("Thermal nominal length overflowed.");
        atLow.push_back(std::move(a));atHigh.push_back(std::move(b));
    }
    ToleranceResult low,high;
    if(!calculateToleranceStack(atLow,&low,error)||
       !calculateToleranceStack(atHigh,&high,error))return false;
    ThermalFitReview staged;
    staged.temperatureLowC=lowC;staged.temperatureHighC=highC;
    staged.overallWorstMinMm=std::min(low.worstMinMm,high.worstMinMm);
    staged.overallWorstMaxMm=std::max(low.worstMaxMm,high.worstMaxMm);
    staged.worstTemperatureForLowC=low.worstMinMm<=high.worstMinMm?lowC:highC;
    staged.worstTemperatureForHighC=low.worstMaxMm>=high.worstMaxMm?lowC:highC;
    staged.minimumMarginMm=staged.overallWorstMinMm-requiredMinMm;
    staged.maximumMarginMm=allowedMaxMm-staged.overallWorstMaxMm;
    if(!std::isfinite(staged.minimumMarginMm)||!std::isfinite(staged.maximumMarginMm))
        return fail("Thermal fit arithmetic overflowed.");
    staged.guaranteedAcrossRange=staged.minimumMarginMm>=0&&staged.maximumMarginMm>=0;
    *result=std::move(staged);
    if(error)error->clear();return true;
}
} // namespace cad::workshop
