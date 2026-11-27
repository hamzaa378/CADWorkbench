#pragma once
// Sprint 23: independent manufacturing readiness for each design variant.
// Variant results are REVIEW-ONLY, never blanket clearance of an entire family.
#include "ManufacturingReleaseReview.h"
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace cad::production {
struct ConfigurationReleaseInput {
    std::string configurationId;
    WorkOrderEvidence workOrder;
    std::vector<MeasurementProvenance> measurements;
    std::vector<IndependentReview> reviewers;
};
struct ConfigurationReleaseRow {
    std::string configurationId,jobId,revisionSnapshot;
    bool reviewComplete=false;
    std::vector<std::string> blockers;
    std::string status="UNISSUED_REVIEW_ONLY";
    bool operator==(const ConfigurationReleaseRow&) const = default;
};
struct ConfigurationReleaseMatrix {
    std::vector<ConfigurationReleaseRow> configurations;
    bool allReadyForIndependentReview=false;
};
inline bool buildConfigurationReleaseMatrix(
    const std::vector<ConfigurationReleaseInput>& variants,
    ConfigurationReleaseMatrix* result,std::string* error=nullptr){
    const auto fail=[&](const std::string& issue){if(error)*error=issue;return false;};
    if(!result||variants.empty()||variants.size()>64)
        return fail("Review requires 1-64 named configurations and output.");
    std::set<std::string> variantIds,jobIds,uniqueEvidenceIds;
    ConfigurationReleaseMatrix candidate;
    candidate.allReadyForIndependentReview=true;
    for(const auto& variant:variants){
        if(variant.configurationId.empty()||variant.configurationId.size()>128||
           !variantIds.insert(variant.configurationId).second||
           !jobIds.insert(variant.workOrder.jobId).second)
            return fail("Duplicate or missing configuration/job identity.");
        ReleaseReviewPackage review;
        std::string issue;
        if(!prepareUnissuedReleaseReview(variant.workOrder,
               variant.measurements,variant.reviewers,&review,&issue))
            return fail("Configuration "+variant.configurationId+": "+issue);
        // Never allow a metrology record to silently certify two distinct
        // variant geometries. Independent evidence is required for each.
        for(const auto& measurement:variant.measurements)
            if(!uniqueEvidenceIds.insert(measurement.evidenceId).second)
                return fail("Measurement record reused across configurations.");
        candidate.configurations.push_back({variant.configurationId,
            variant.workOrder.jobId,review.sourceSnapshot,
            review.reviewComplete,review.blockers,"UNISSUED_REVIEW_ONLY"});
        candidate.allReadyForIndependentReview &=review.reviewComplete;
    }
    *result=std::move(candidate);
    if(error)error->clear();return true;
}
} // namespace cad::production
