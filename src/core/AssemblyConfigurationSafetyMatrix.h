#pragma once
// Sprint 25: compare multiple assembly configurations without accidentally
// reusing clearance evidence from a different variant. This is a review gate,
// not a collision solver. Exact OCCT/bounded motion checks supply pair facts.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::assembly_config {
struct Body {std::string id,geometryToken;};
struct PairEvidence {
    std::string first,second,firstGeometryToken,secondGeometryToken;
    std::string evidenceId;
    double conservativeMinimumClearanceMm=0;
    bool fullyCertified=false;
};
struct Variant {
    std::string name,designRevision;
    std::vector<Body> bodies;
    std::vector<PairEvidence> pairs;
};
struct VariantFinding {std::string name;bool ready=false;std::vector<std::string> blockers;};
struct MatrixResult {std::vector<VariantFinding> variants;bool allReady=false;};
inline bool assessConfigurationSafetyMatrix(
    const std::vector<Variant>& variants,double requiredClearanceMm,
    MatrixResult* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||variants.empty()||variants.size()>64||!std::isfinite(requiredClearanceMm)||
       requiredClearanceMm<0||requiredClearanceMm>1e7)
        return fail("Missing output, invalid configuration count or clearance requirement.");
    std::set<std::string> variantNames,globalEvidence;
    MatrixResult staged;staged.allReady=true;
    for(const auto& variant:variants){
        if(variant.name.empty()||variant.name.size()>128||variant.designRevision.empty()||
           variant.designRevision.size()>128||variant.bodies.size()<2||variant.bodies.size()>32||
           variant.pairs.size()>496||!variantNames.insert(variant.name).second)
            return fail("Invalid or duplicated assembly configuration.");
        std::map<std::string,std::string> bodies;
        for(const auto& b:variant.bodies)
            if(b.id.empty()||b.id.size()>128||b.geometryToken.empty()||b.geometryToken.size()>256||
                !bodies.emplace(b.id,b.geometryToken).second)
                return fail("Invalid or duplicate configuration body/revision.");
        std::set<std::pair<std::string,std::string>> checked;
        VariantFinding finding;finding.name=variant.name;
        for(const auto& p:variant.pairs){
            const auto key=std::minmax(p.first,p.second);
            if(p.first==p.second||!bodies.contains(p.first)||!bodies.contains(p.second)||
               bodies.at(p.first)!=p.firstGeometryToken||
               bodies.at(p.second)!=p.secondGeometryToken||
               !checked.insert(key).second||p.evidenceId.empty()||p.evidenceId.size()>128||
               !globalEvidence.insert(p.evidenceId).second||
               !std::isfinite(p.conservativeMinimumClearanceMm)||
               std::abs(p.conservativeMinimumClearanceMm)>1e9)
                return fail("Duplicate, stale, missing or cross-variant clearance evidence.");
            if(!p.fullyCertified)finding.blockers.push_back("Uncertified motion/contact review: "+p.first+" / "+p.second);
            else if(p.conservativeMinimumClearanceMm<=requiredClearanceMm)
                finding.blockers.push_back("Insufficient configuration clearance: "+p.first+" / "+p.second);
        }
        const auto expected=bodies.size()*(bodies.size()-1)/2;
        if(checked.size()!=expected)
            finding.blockers.push_back("Missing pair checks for configuration: "+variant.name);
        finding.ready=finding.blockers.empty();
        staged.allReady&=finding.ready;
        staged.variants.push_back(std::move(finding));
    }
    *output=std::move(staged);if(error)error->clear();
    return true;
}
} // namespace cad::assembly_config
