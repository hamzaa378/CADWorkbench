#pragma once
// Sprint 22 unissued review manifest. Encodes the *current* work order with
// measured/controlled evidence provenance; never grants manufacturing approval.
#include "ProductionWorkOrderGate.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
namespace cad::production {
struct IndependentReview {
    std::string role;         // ENGINEERING, QUALITY, MANUFACTURING
    std::string reviewer;     // identified human, never an automated role
    std::string jobId;
    std::string sourceSnapshot; // exact source fingerprint at review
};
struct MeasurementProvenance {
    Operation operation=Operation::HoleInspection;
    std::string requirementKey;
    std::string evidenceId;
    std::string supplierOrInstrument;
    std::string geometryToken;  // explicit bound requirement token
    std::string sourceSnapshot; // snapshot binds drawing/thermal evidence
};
struct ReleaseReviewPackage {
    std::string sourceSnapshot;
    std::string unissuedManifestJson;
    bool reviewComplete=false;
    std::vector<std::string> blockers;
};
namespace review_detail {
inline std::string escapeJson(const std::string& s){
    std::ostringstream o;
    for(unsigned char c:s){
        switch(c){case '"':o<<"\\\"";break;case '\\':o<<"\\\\";break;
            case '\n':o<<"\\n";break;case '\r':o<<"\\r";break;case '\t':o<<"\\t";break;
            default:if(c<32){o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<unsigned(c)<<std::dec;}
                    else o<<char(c);
        }
    }
    return o.str();
}
inline std::string snapshot(const WorkOrderEvidence& job){
    // Noncryptographic revision cross-check only. This is NOT a digital
    // signature; a native adapter can attach a cryptographic digest separately.
    std::ostringstream input;
    const auto field=[&](const std::string& s){input<<s.size()<<':'<<s<<';';};
    field(job.jobId);
    auto bodies=job.current;
    std::sort(bodies.begin(),bodies.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    for(const auto& b:bodies){field(b.id);field(b.geometryToken);field(b.metadataToken);
        field(b.revision);field(b.partNumber);}
    auto sheets=job.currentSheets;
    std::sort(sheets.begin(),sheets.end(),[](const auto& a,const auto& b){return a.sheetId<b.sheetId;});
    for(const auto& s:sheets){field(s.sheetId);field(s.contentToken);field(s.ownerId);
        field(s.sourcesCurrent?"CURRENT":"STALE");
        auto ids=s.sourceIds;std::sort(ids.begin(),ids.end());for(const auto& id:ids)field(id);}
    const auto data=input.str();
    std::uint64_t hash=14695981039346656037ULL;
    for(unsigned char c:data){hash^=c;hash*=1099511628211ULL;}
    std::ostringstream out;out<<"fnv64:"<<std::hex<<std::setw(16)<<std::setfill('0')<<hash;
    return out.str();
}
}
inline bool prepareUnissuedReleaseReview(
    const WorkOrderEvidence& job,
    const std::vector<MeasurementProvenance>& provenance,
    const std::vector<IndependentReview>& reviewers,
    ReleaseReviewPackage* result,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!result)return fail("Missing review package destination.");
    WorkOrderGateResult gate;
    if(!assessWorkOrderReadiness(job,&gate,error))return false;
    ReleaseReviewPackage staged;
    staged.sourceSnapshot=review_detail::snapshot(job);
    staged.blockers=gate.blockers;
    std::set<std::string> required;
    std::map<std::string,WorkRequirement> reqByKey;
    for(const auto& r:job.requirements){
        const auto key=detail::key(r.operation,r.key);
        if(!required.insert(key).second)return fail("Duplicate review requirements.");
        reqByKey.emplace(key,r);
    }
    std::set<std::string> seen,uniqueEvidence;
    for(const auto& p:provenance){
        const auto key=detail::key(p.operation,p.requirementKey);
        const auto it=reqByKey.find(key);
        if(it==reqByKey.end()||p.evidenceId.empty()||p.evidenceId.size()>128||
           p.supplierOrInstrument.empty()||p.supplierOrInstrument.size()>256||
           p.sourceSnapshot!=staged.sourceSnapshot||
           p.geometryToken!=it->second.geometryToken||
           !seen.insert(key).second||!uniqueEvidence.insert(p.evidenceId).second)
            return fail("Unrequested, duplicate, unattributed or stale measurement provenance.");
    }
    for(const auto& key:required)
        if(!seen.contains(key))staged.blockers.push_back("Missing independent evidence provenance: "+key);
    std::set<std::string> roles,names;
    const std::set<std::string> expected={"ENGINEERING","QUALITY","MANUFACTURING"};
    for(const auto& person:reviewers){
        if(!expected.contains(person.role)||person.reviewer.empty()||
           person.reviewer.size()>128||person.jobId!=job.jobId||
           person.sourceSnapshot!=staged.sourceSnapshot||
           !roles.insert(person.role).second||!names.insert(person.reviewer).second)
            return fail("Duplicate, invalid or stale independent review identity.");
    }
    for(const auto& role:expected)
        if(!roles.contains(role))staged.blockers.push_back("Independent "+role+" review missing.");
    for(const auto& item:gate.checks)
        if(!item.accepted)staged.blockers.push_back("Failed "+detail::key(item.operation,item.key)+": "+item.reason);
    staged.reviewComplete=gate.readyForIndependentReleaseReview&&staged.blockers.empty();
    std::ostringstream json;
    json<<"{\n  \"schema\":\"cad-sprint22-unissued-review-v1\",\n"
        <<"  \"status\":\"UNISSUED_REVIEW_ONLY\",\n"
        <<"  \"job_id\":\""<<review_detail::escapeJson(job.jobId)<<"\",\n"
        <<"  \"source_snapshot\":\""<<staged.sourceSnapshot<<"\",\n"
        <<"  \"snapshot_digest_is_cryptographic\":false,\n"
        <<"  \"ready_for_independent_review\":"<<(staged.reviewComplete?"true":"false")<<",\n"
        <<"  \"native_occt_and_manual_signoff_required\":true,\n"
        <<"  \"requirements\":[";
    bool first=true;
    for(const auto& [key,r]:reqByKey){
        if(!first)json<<',';
        first=false;
        json<<"{\"key\":\""<<review_detail::escapeJson(key)<<"\",\"source\":\""
            <<review_detail::escapeJson(r.sourceId)<<"\",\"geometry\":\""
            <<review_detail::escapeJson(r.geometryToken)<<"\"}";
    }
    json<<"],\n  \"provenance\":[";first=true;
    for(const auto& p:provenance){
        if(!first)json<<',';
        first=false;
        json<<"{\"key\":\""<<review_detail::escapeJson(detail::key(p.operation,p.requirementKey))
            <<"\",\"evidence_id\":\""<<review_detail::escapeJson(p.evidenceId)
            <<"\",\"provider\":\""<<review_detail::escapeJson(p.supplierOrInstrument)<<"\"}";
    }
    json<<"],\n  \"reviewers\":[";first=true;
    for(const auto& person:reviewers){
        if(!first)json<<',';
        first=false;
        json<<"{\"role\":\""<<person.role<<"\",\"reviewer\":\""
            <<review_detail::escapeJson(person.reviewer)<<"\"}";
    }
    json<<"],\n  \"blockers\":[";first=true;
    for(const auto& b:staged.blockers){
        if(!first)json<<',';
        first=false;json<<'"'<<review_detail::escapeJson(b)<<'"';
    }
    json<<"]\n}\n";
    staged.unissuedManifestJson=json.str();
    *result=std::move(staged);
    if(error)error->clear();
    return true;
}
} // namespace cad::production
