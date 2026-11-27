#pragma once
// Sprint 23: strict parsing of SceneDocument's detached feature-edit preview.
// This is an approval PRECONDITION, not a drawing issue authorization.
// No live data is changed by this file.
#include <algorithm>
#include <charconv>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace cad::reviewed_edit {
struct Preview {
    std::size_t roots=0, changed=0;
    std::vector<std::string> changedBodies;
    std::vector<std::string> staleSheets;
    std::vector<std::string> staleAnnotations;
};
inline bool splitIdentities(const std::string& raw,std::vector<std::string>* result){
    if(raw.size()>32768)return false;
    std::vector<std::string> staged;
    std::set<std::string> seen;
    if(!raw.empty()){
        std::size_t start=0;
        while(start<raw.size()){
            auto end=raw.find(',',start);
            if(end==std::string::npos)end=raw.size();
            const auto id=raw.substr(start,end-start);
            if(id.empty()||id.size()>512||!seen.insert(id).second||
               id.find('\n')!=std::string::npos||id.find('\r')!=std::string::npos)
                return false;
            staged.push_back(id);
            if(staged.size()>4096)return false;
            start=end+1;
        }
    }
    *result=std::move(staged);
    return true;
}
inline bool numeric(const std::string& s,std::size_t* value){
    if(s.empty()||s.size()>10)return false;
    std::size_t parsed=0;
    const auto [next,ec]=std::from_chars(s.data(),s.data()+s.size(),parsed);
    if(ec!=std::errc{}||next!=s.data()+s.size()||parsed>4096)return false;
    *value=parsed;return true;
}
inline bool parsePreview(std::string_view content,Preview* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||content.size()>65536)return fail("Missing output or oversized preview.");
    if(content.substr(0,23)!="ATOMIC_FEATURE_PREVIEW\n")return fail("Not a reviewed feature preview.");
    std::map<std::string,std::string> fields;
    auto pos=content.find('\n');
    while(pos!=std::string_view::npos && ++pos<content.size()){
        const auto end=content.find('\n',pos);
        const auto row=content.substr(pos,end==std::string_view::npos?end:end-pos);
        const auto delimiter=row.find('=');
        if(delimiter==std::string_view::npos||delimiter==0||
           !fields.emplace(std::string(row.substr(0,delimiter)),
                           std::string(row.substr(delimiter+1))).second)
            return fail("Invalid or repeated preview field.");
        if(end==std::string_view::npos)break;
        pos=end;
    }
    static const std::set<std::string> keys={
        "roots","changed","body_ids","newly_stale_sheets",
        "newly_stale_annotations","review_sheet_ids","review_annotation_ids","status"};
    if(fields.size()!=keys.size())return fail("Missing or unexpected preview field.");
    for(const auto& [key,value]:fields)if(!keys.contains(key))return fail("Unexpected preview key.");
    if(fields.at("status")!="READ_ONLY")return fail("Preview is not read-only.");
    Preview candidate;
    std::size_t s=0,a=0;
    if(!numeric(fields.at("roots"),&candidate.roots)||candidate.roots==0||
       !numeric(fields.at("changed"),&candidate.changed)||
       !numeric(fields.at("newly_stale_sheets"),&s)||
       !numeric(fields.at("newly_stale_annotations"),&a)||
       !splitIdentities(fields.at("body_ids"),&candidate.changedBodies)||
       !splitIdentities(fields.at("review_sheet_ids"),&candidate.staleSheets)||
       !splitIdentities(fields.at("review_annotation_ids"),&candidate.staleAnnotations)||
       candidate.changedBodies.size()!=candidate.changed||
       candidate.staleSheets.size()!=s||candidate.staleAnnotations.size()!=a)
        return fail("Preview record/count mismatch.");
    *output=std::move(candidate);
    if(error)error->clear();
    return true;
}
inline bool requireExactDrawingAcknowledgement(
    const Preview& preview,const std::vector<std::string>& approvedSheetIds,
    const std::vector<std::string>& approvedAnnotationIds,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(approvedSheetIds.size()>4096||approvedAnnotationIds.size()>4096)
        return fail("Review selection too large.");
    const auto exact=[](const std::vector<std::string>& expected,
                        const std::vector<std::string>& chosen){
        std::set<std::string> e(expected.begin(),expected.end()),c(chosen.begin(),chosen.end());
        return e.size()==expected.size()&&c.size()==chosen.size()&&e==c;
    };
    if(!exact(preview.staleSheets,approvedSheetIds))
        return fail("Changed drawing sheets were not acknowledged exactly.");
    if(!exact(preview.staleAnnotations,approvedAnnotationIds))
        return fail("Changed drawing annotations were not acknowledged exactly.");
    if(error)error->clear();
    return true;
}
} // namespace cad::reviewed_edit
