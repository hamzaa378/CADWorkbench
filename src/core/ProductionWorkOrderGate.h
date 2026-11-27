#pragma once
// Sprint 21: cross-discipline evidence gate for an UNISSUED, shop-oriented
// work order. All evidence is explicitly keyed to the current source tokens.
// This never authorizes manufacture; reviewer signoff, shop/tool data and
// native OpenCascade validations are external/independent obligations.
#include "ProductionChangeImpact.h"
#include "HoleInspectionWorkflow.h"
#include "BendProcessPlanner.h"
#include "ThermalAssemblyFitReview.h"
#include "DrawingReviewGate.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace cad::production {
enum class Operation { HoleInspection, BendPlanning, ThermalFit, DrawingReview };
struct WorkRequirement {
    std::string key;         // body ID for holes/bends, named job for fit/drawing
    Operation operation=Operation::HoleInspection;
    std::string sourceId;    // one body for holes/bends; named job for others
    std::string geometryToken;
};
struct HoleEvidence {
    std::string key,sourceId,geometryToken;
    std::vector<inspection::DesignHoleReference> nominal;
    std::vector<inspection::IndependentHoleMeasurement> measured;
};
struct BendEvidence {
    std::string key,sourceId,geometryToken;
    sheet::BendSequenceReport development;
    std::vector<sheet::BendOperationConstraint> operations;
    sheet::BendProcessLimit limits;
};
struct ThermalEvidence {
    std::string key;
    std::vector<std::pair<std::string,std::string>> sources; // current bodyId/geometryToken
    std::vector<workshop::ThermalToleranceTerm> terms;
    double lowC=0,highC=0,minGapMm=0,maxGapMm=0;
};
struct DrawingEvidence {
    std::string key;
    std::vector<drawing_audit::Source> previousSources,currentSources;
    std::vector<drawing_audit::Annotation> previousAnnotations,currentAnnotations;
    std::vector<drawing_audit::BodyReviewAcknowledgement> bodyReviews;
    std::vector<drawing_audit::AnnotationReviewAcknowledgement> annotationReviews;
    std::vector<drawing_audit::RemovedAnnotationAcknowledgement> removalReviews;
};
struct DesignReviewReceipt {std::string bodyId,geometryToken,metadataToken,reviewer;};
struct WorkOrderEvidence {
    std::string jobId;
    std::vector<BodyRecord> baseline,current;
    std::vector<SheetRecord> oldSheets,currentSheets;
    std::vector<DesignReviewReceipt> designReviews;
    std::vector<WorkRequirement> requirements;
    std::vector<HoleEvidence> holes;
    std::vector<BendEvidence> bends;
    std::vector<ThermalEvidence> fits;
    std::vector<DrawingEvidence> drawings;
};
struct WorkCheckResult {std::string key;Operation operation;bool accepted=false;std::string reason;};
struct WorkOrderGateResult {
    bool readyForIndependentReleaseReview=false;
    std::vector<std::string> blockers;
    std::vector<WorkCheckResult> checks;
    std::size_t passing=0,blocked=0;
};
namespace detail {
inline std::string code(Operation op){
    switch(op){case Operation::HoleInspection:return "HOLE";
        case Operation::BendPlanning:return "BEND";
        case Operation::ThermalFit:return "THERMAL";
        case Operation::DrawingReview:return "DRAWING";}
    return "UNKNOWN";
}
inline std::string key(Operation op,const std::string& id){return code(op)+":"+id;}
}
inline bool assessWorkOrderReadiness(const WorkOrderEvidence& job,
    WorkOrderGateResult* out,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!out||!detail::token(job.jobId,128)||job.requirements.empty()||
       job.requirements.size()>256)
        return fail("A named job and 1-256 required operations are needed.");
    ChangeImpactReport change;
    if(!analyzeProductionChange(job.baseline,job.current,job.oldSheets,job.currentSheets,&change,error))
        return false;
    std::map<std::string,const BodyRecord*> bodies;
    for(const auto& b:job.current)bodies.emplace(b.id,&b);
    std::map<std::string,DesignReviewReceipt> reviews;
    for(const auto& r:job.designReviews){
        if(r.reviewer.empty()||r.reviewer.size()>128||!bodies.contains(r.bodyId)||
           bodies.at(r.bodyId)->geometryToken!=r.geometryToken||
           bodies.at(r.bodyId)->metadataToken!=r.metadataToken||
           !reviews.emplace(r.bodyId,r).second)
            return fail("Duplicate, stale or unattributed design review receipt.");
    }
    WorkOrderGateResult staged;
    staged.blockers=change.blockingIssues;
    std::map<std::string,const SheetRecord*> savedSheets;
    for(const auto& sheet:job.currentSheets)savedSheets.emplace(sheet.sheetId,&sheet);
    for(const auto& impact:change.bodies){
        if(impact.kind!=ImpactKind::Unchanged&&impact.kind!=ImpactKind::Removed&&
           !reviews.contains(impact.id))
            staged.blockers.push_back("Changed or dependent body lacks design-review receipt: "+impact.id);
        if(impact.kind==ImpactKind::Removed)
            staged.blockers.push_back("Removed body needs a separately controlled deletion release: "+impact.id);
    }
    for(const auto& id:change.affectedDrawingSheets){
        bool scheduled=false;
        for(const auto& e:job.requirements)
            if(e.operation==Operation::DrawingReview&&e.key==id)scheduled=true;
        if(!scheduled)staged.blockers.push_back("Affected drawing has no review requirement: "+id);
    }
    using Key=std::string;
    std::set<Key> seenRequirements,seenEvidence;
    auto receipt=[&](Operation operation,const std::string& key)->bool{
        return seenEvidence.insert(detail::key(operation,key)).second;
    };
    auto validBody=[&](const std::string& id,const std::string& token)->bool{
        auto it=bodies.find(id);return it!=bodies.end()&&it->second->geometryToken==token;
    };
    std::map<Key,const HoleEvidence*> holes;
    for(const auto& e:job.holes){
        if(!detail::token(e.key,128)||!receipt(Operation::HoleInspection,e.key)||
           !validBody(e.sourceId,e.geometryToken))return fail("Malformed or stale hole evidence.");
        holes.emplace(e.key,&e);
    }
    std::map<Key,const BendEvidence*> bends;
    for(const auto& e:job.bends){
        if(!detail::token(e.key,128)||!receipt(Operation::BendPlanning,e.key)||
           !validBody(e.sourceId,e.geometryToken))return fail("Malformed or stale bend evidence.");
        bends.emplace(e.key,&e);
    }
    std::map<Key,const ThermalEvidence*> fits;
    for(const auto& e:job.fits){
        if(!detail::token(e.key,128)||!receipt(Operation::ThermalFit,e.key)||
           e.sources.empty()||e.sources.size()>64)return fail("Malformed thermal job evidence.");
        std::set<std::string> ids;
        for(const auto& [id,token]:e.sources){
            if(!validBody(id,token)||!ids.insert(id).second)
                return fail("Thermal fit source is duplicate or belongs to a stale revision.");
        }
        fits.emplace(e.key,&e);
    }
    std::map<Key,const DrawingEvidence*> drawings;
    for(const auto& e:job.drawings){
        if(!detail::token(e.key,128)||!receipt(Operation::DrawingReview,e.key))
            return fail("Malformed or duplicated drawing review evidence.");
        for(const auto& source:e.currentSources){
            if(!validBody(source.bodyId,source.geometryToken)||
               source.metadataToken!=bodies.at(source.bodyId)->metadataToken)
                return fail("Drawing approval references stale geometry or metadata.");
        }
        drawings.emplace(e.key,&e);
    }
    for(const auto& req:job.requirements){
        if(!detail::token(req.key,128)||!detail::token(req.sourceId,128)||
           !seenRequirements.insert(detail::key(req.operation,req.key)).second)
            return fail("Duplicate or invalid required operation.");
        WorkCheckResult check{req.key,req.operation,false,"Missing required independent evidence."};
        std::string why;
        if(req.operation==Operation::HoleInspection){
            auto it=holes.find(req.key);
            if(it!=holes.end()){
                const auto& e=*it->second;
                if(e.sourceId!=req.sourceId||e.geometryToken!=req.geometryToken)
                    return fail("Required hole revision does not match submitted evidence.");
                inspection::HolePatternInspection inspected;
                if(!inspection::reviewRevisionBoundHoleMeasurements(e.nominal,e.measured,&inspected,&why))
                    return fail("Hole inspection input invalid: "+why);
                // Inspect each stored hole decision, never infer full acceptance
                // from a successful parsing/measurement calculation.
                check.accepted=inspected.allAccepted;
                check.reason=check.accepted?"Hole location and size checks passed.":"Hole inspection is nonconforming.";
            }
        }else if(req.operation==Operation::BendPlanning){
            auto it=bends.find(req.key);
            if(it!=bends.end()){
                const auto& e=*it->second;
                if(e.sourceId!=req.sourceId||e.geometryToken!=req.geometryToken)
                    return fail("Required bend revision does not match submitted evidence.");
                sheet::BendProcessPlan plan;
                if(!sheet::planBendProcess(e.development,e.operations,e.limits,&plan,&why))
                    return fail("Bend plan input invalid: "+why);
                check.accepted=plan.feasible;
                check.reason=check.accepted?"Bend sequence feasible under specified abstract shop limits.":
                    "Bend precedence or tooling constraints prevent this sequence.";
            }
        }else if(req.operation==Operation::ThermalFit){
            auto it=fits.find(req.key);
            if(it!=fits.end()){
                const auto& e=*it->second;
                // Requirement sourceId is a named job; the evaluated source
                // list, independently checked above, records all affected parts.
                if(req.sourceId!=req.key||!req.geometryToken.empty())
                    return fail("Thermal work requirement must reference its named multi-body job.");
                workshop::ThermalFitReview review;
                if(!workshop::assessThermalFitRange(e.terms,e.lowC,e.highC,
                    e.minGapMm,e.maxGapMm,&review,&why))
                    return fail("Thermal tolerance chain invalid: "+why);
                check.accepted=review.guaranteedAcrossRange;
                check.reason=check.accepted?"Conservative thermal gap remains within bounds.":
                    "Thermal fit cannot satisfy the whole temperature range.";
            }
        }else if(req.operation==Operation::DrawingReview){
            auto it=drawings.find(req.key);
            if(it!=drawings.end()){
                if(req.sourceId!=req.key||!req.geometryToken.empty())
                    return fail("Drawing requirement must identify its sheet ID.");
                const auto& e=*it->second;
                const auto saved=savedSheets.find(req.key);
                if(saved==savedSheets.end())
                    return fail("Drawing review job has no corresponding saved sheet.");
                std::set<std::string> actualSourceIds,reportedSourceIds;
                for(const auto& id:saved->second->sourceIds)actualSourceIds.insert(id);
                for(const auto& source:e.currentSources)reportedSourceIds.insert(source.bodyId);
                if(actualSourceIds!=reportedSourceIds)
                    return fail("Drawing evidence sources differ from the saved drawing.");
                drawing_audit::DrawingReviewGateResult review;
                if(!drawing_audit::assessDrawingReviewReadiness(e.previousSources,e.previousAnnotations,
                    e.currentSources,e.currentAnnotations,e.bodyReviews,e.annotationReviews,
                    e.removalReviews,&review,&why))
                    return fail("Drawing review evidence invalid: "+why);
                check.accepted=review.readyForIndependentApproval&&
                    saved->second->sourcesCurrent&&saved->second->staleAnnotationIds.empty();
                check.reason=check.accepted?"Drawing sources and review acknowledgements current.":
                    "Stale or unreviewed drawing reference or change.";
            }
        }else return fail("Unknown work operation type.");
        if(check.accepted)++staged.passing;
        else {++staged.blocked;staged.blockers.push_back(detail::key(req.operation,req.key)+": "+check.reason);}
        staged.checks.push_back(std::move(check));
    }
    for(const auto& evidenceKey:seenEvidence)if(!seenRequirements.contains(evidenceKey))
        return fail("Unrequested evidence supplied; work order inventory mismatch: "+evidenceKey);
    staged.readyForIndependentReleaseReview=staged.blockers.empty()&&staged.blocked==0;
    *out=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::production
