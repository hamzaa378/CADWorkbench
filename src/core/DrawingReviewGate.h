#pragma once
// Sprint 20: review-readiness gate for UNSIGNED, UNISSUED drawing revisions.
// Prevents silent release of stale geometry references or unacknowledged
// source changes. This provides no legal signoff, certified GD&T or auto-issue.
#include "DrawingRevisionImpact.h"
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::drawing_audit {
struct BodyReviewAcknowledgement {
    std::string bodyId,geometryToken,metadataToken,reviewer;
};
struct AnnotationReviewAcknowledgement {
    std::string annotationId,bodyId,geometryToken,metadataToken,reviewer;
};
struct RemovedAnnotationAcknowledgement {
    std::string annotationId,previousBodyId,previousGeometryToken,previousMetadataToken,reviewer;
};
struct DrawingReviewGateResult {
    bool readyForIndependentApproval=false;
    std::size_t reviewedBodies=0,reviewedAnnotations=0;
    std::vector<std::string> unreviewedBodyIds,unreviewedAnnotationIds;
    std::vector<Issue> staleReferences;
};
inline bool assessDrawingReviewReadiness(
       const std::vector<Source>& previousSources,
       const std::vector<Annotation>& previousAnnotations,
       const std::vector<Source>& currentSources,
       const std::vector<Annotation>& currentAnnotations,
       const std::vector<BodyReviewAcknowledgement>& bodyReviews,
       const std::vector<AnnotationReviewAcknowledgement>& annotationReviews,
       const std::vector<RemovedAnnotationAcknowledgement>& removedReviews,
       DrawingReviewGateResult* output,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!output)return fail("Drawing review destination required.");
    DrawingRevisionImpact revision;
    if(!compareDrawingRevisions(previousSources,previousAnnotations,currentSources,
                               currentAnnotations,&revision,error))return false;
    std::map<std::string,Source> sources;
    for(const auto& source:currentSources)sources.emplace(source.bodyId,source);
    std::map<std::string,Annotation> annotations;
    for(const auto& annotation:currentAnnotations)annotations.emplace(annotation.id,annotation);
    if(bodyReviews.size()>currentSources.size()||
       annotationReviews.size()>currentAnnotations.size()||
       removedReviews.size()>previousAnnotations.size())
        return fail("Review inventory exceeds the associated drawing revision.");
    std::map<std::string,BodyReviewAcknowledgement> reviewedBodies;
    for(const auto& review:bodyReviews){
        if(review.bodyId.empty()||review.reviewer.empty()||review.reviewer.size()>128||
           !reviewedBodies.emplace(review.bodyId,review).second)
            return fail("Body review identity must be unique and attributable.");
        const auto it=sources.find(review.bodyId);
        if(it==sources.end()||it->second.geometryToken!=review.geometryToken||
           it->second.metadataToken!=review.metadataToken)
            return fail("Body review no longer matches the current source revision.");
    }
    std::map<std::string,AnnotationReviewAcknowledgement> reviewedAnnotations;
    for(const auto& review:annotationReviews){
        if(review.annotationId.empty()||review.reviewer.empty()||review.reviewer.size()>128||
           !reviewedAnnotations.emplace(review.annotationId,review).second)
            return fail("Annotation review identity must be unique and attributable.");
        const auto it=annotations.find(review.annotationId);
        if(it==annotations.end()||it->second.bodyId!=review.bodyId||
           (it->second.geometryDependent&&it->second.capturedGeometryToken!=review.geometryToken)||
           (it->second.metadataDependent&&it->second.capturedMetadataToken!=review.metadataToken))
            return fail("Annotation acknowledgement is obsolete or mismatched.");
    }
    std::map<std::string,Annotation> previousMap;
    for(const auto& item:previousAnnotations)previousMap.emplace(item.id,item);
    std::set<std::string> acknowledgedRemovals;
    for(const auto& review:removedReviews){
        const auto it=previousMap.find(review.annotationId);
        if(review.annotationId.empty()||review.reviewer.empty()||review.reviewer.size()>128||
           !acknowledgedRemovals.insert(review.annotationId).second||
           it==previousMap.end()||annotations.contains(review.annotationId)||
           it->second.bodyId!=review.previousBodyId||
           it->second.capturedGeometryToken!=review.previousGeometryToken||
           it->second.capturedMetadataToken!=review.previousMetadataToken)
            return fail("Removed annotation acknowledgement is invalid, duplicated or obsolete.");
    }
    DrawingReviewGateResult staged;
    staged.staleReferences=revision.currentIssues;
    for(const auto& changed:revision.changedBodyIds){
        if(reviewedBodies.contains(changed))++staged.reviewedBodies;
        else staged.unreviewedBodyIds.push_back(changed);
    }
    for(const auto& item:revision.annotations){
        // A changed geometry/metadata source must cause annotation review
        // even if the annotation fields were accidentally left unchanged.
        const bool needsReview=item.kind!=AnnotationRevisionKind::ReferenceMatch||
            item.sourceGeometryChanged||item.sourceMetadataChanged;
        if(item.kind==AnnotationRevisionKind::Removed){
            // Deliberate deletion requires an exact, traceable acknowledgement
            // referencing the previous annotation revision.
            if(acknowledgedRemovals.contains(item.annotationId))++staged.reviewedAnnotations;
            else staged.unreviewedAnnotationIds.push_back(item.annotationId+" [removed]");
        }else if(needsReview){
            if(reviewedAnnotations.contains(item.annotationId))++staged.reviewedAnnotations;
            else staged.unreviewedAnnotationIds.push_back(item.annotationId);
        }
    }
    staged.readyForIndependentApproval=staged.staleReferences.empty()&&
         staged.unreviewedBodyIds.empty()&&staged.unreviewedAnnotationIds.empty();
    *output=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::drawing_audit
