#pragma once
// Guard-banded inspection against explicitly authored dimensional limits.
// Measurements and expanded uncertainties are supplied by the operator.
// Not a CMM driver, GD&T evaluator, or standards certification.
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <string>
#include <vector>
#include <utility>
namespace cad::inspection86 {
struct Requirement { std::string id; double nominal=0, lower=0, upper=0; };
struct Measurement { std::string id; double value=0, uncertainty=0; };
enum class Decision { Pass, Fail, Review };
struct Finding { Requirement requirement; Measurement measurement; double low=0, high=0; Decision decision=Decision::Review; };
struct Report { std::vector<Finding> rows; int passed=0, failed=0, review=0; };
inline const char* label(Decision d){return d==Decision::Pass?"PASS":d==Decision::Fail?"FAIL":"REVIEW";}
inline bool evaluate(const std::vector<Requirement>& requirements,const std::vector<Measurement>& measurements,Report* output,std::string* error=nullptr){
    const auto fail=[&](const char* s){if(error)*error=s;return false;};
    const auto bounded=[](double x){return std::isfinite(x)&&std::abs(x)<=1e9;};
    if(!output||requirements.empty()||requirements.size()>20||measurements.size()!=requirements.size())return fail("Provide exactly one measurement per saved dimension (1–20).");
    std::map<std::string,Measurement> byId;
    for(const auto& m:measurements){
        if(m.id.empty()||!bounded(m.value)||!bounded(m.uncertainty)||m.uncertainty<0||!byId.emplace(m.id,m).second)return fail("Invalid, duplicate or nonfinite measurement.");
    }
    Report staged;
    for(const auto& r:requirements){
        if(r.id.empty()||!bounded(r.nominal)||!bounded(r.lower)||!bounded(r.upper)||r.lower>r.nominal||r.upper<r.nominal)return fail("Invalid nominal or dimensional limits.");
        const auto it=byId.find(r.id);if(it==byId.end())return fail("Missing or repeated requirement identity.");
        const auto m=it->second;byId.erase(it);
        Finding f{r,m,m.value-m.uncertainty,m.value+m.uncertainty,Decision::Review};
        // Small numerical guard for near-boundary arithmetic, not a physical uncertainty.
        const double eps=16*std::numeric_limits<double>::epsilon()*std::max({1.0,std::abs(r.lower),std::abs(r.upper),std::abs(f.low),std::abs(f.high)});
        if(f.low>r.lower+eps&&f.high<r.upper-eps){f.decision=Decision::Pass;++staged.passed;}
        else if(f.high<r.lower-eps||f.low>r.upper+eps){f.decision=Decision::Fail;++staged.failed;}
        else ++staged.review;
        staged.rows.push_back(f);
    }
    *output=std::move(staged);if(error)error->clear();return true;
}
}
