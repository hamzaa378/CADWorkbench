#pragma once
// Sprint 30: deterministic integrity policy for append-only recovery metadata.
// SHA-256 values must be calculated over actual saved document bytes by the
// caller; this policy never invents hashes or treats an unverified file as valid.
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <vector>
namespace cad::journal30 {
struct Entry {std::string documentId,checkpointPath,sha256,previousSha256;
              std::uint64_t serial=0,sizeBytes=0;bool committed=false;};
struct Review {std::size_t entries=0;std::uint64_t latestSerial=0;
               std::string latestDigest;bool recoverable=false;};
inline bool hex(const std::string& value){
    return value.size()==64&&std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline bool verify(const std::vector<Entry>& entries,Review* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||entries.empty()||entries.size()>8192)return fail("Empty or oversized revision journal.");
    std::set<std::string> paths,digests;
    const auto& first=entries.front();
    if(first.serial==0)return fail("Journal serial zero is invalid.");
    Review next;
    for(std::size_t i=0;i<entries.size();++i){
        const auto& e=entries[i];
        if(e.documentId.empty()||e.documentId!=first.documentId||
           e.checkpointPath.empty()||e.checkpointPath.size()>4096||
           !hex(e.sha256)||e.sizeBytes==0||e.sizeBytes>512ULL*1024*1024||!e.committed||
           !paths.insert(e.checkpointPath).second||!digests.insert(e.sha256).second||
           (i&&e.serial!=entries[i-1].serial+1)||
           (i&&e.previousSha256!=entries[i-1].sha256)||
           (!i&&!e.previousSha256.empty()))return fail("Journal fork, gap, duplicate, or uncommitted checkpoint.");
        next.latestSerial=e.serial;next.latestDigest=e.sha256;
    }
    next.entries=entries.size();next.recoverable=true;
    *output=std::move(next);if(error)error->clear();return true;
}
inline bool append(const std::vector<Entry>& current,const Entry& proposed,
                   std::vector<Entry>* output,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(!output||current.size()>=8192)return fail("Journal capacity exceeded.");
    Review prior;
    if(!current.empty()&&!verify(current,&prior,error))return false;
    if(!current.empty()&&(proposed.serial!=prior.latestSerial+1||
       proposed.previousSha256!=prior.latestDigest||
       proposed.documentId!=current.front().documentId))
        return fail("Checkpoint does not extend the saved revision head.");
    auto next=current;next.push_back(proposed);
    Review validated;
    if(!verify(next,&validated,error))return false;
    *output=std::move(next);if(error)error->clear();return true;
}
} // namespace cad::journal30
