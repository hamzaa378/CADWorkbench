#pragma once
// Reusable recovery-journal invariant validator. On-disk hashes must also be
// checked against snapshot bytes by the native adapter before recovery.
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <vector>
namespace cad::autosave31 {
struct JournalEntry {std::string path,sha256,previousSha256,source,identity;
                     std::uint64_t serial=0,revision=0,bytes=0;};
inline bool lowerHex256(const std::string& value){
    return value.size()==64&&std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline bool verifyJournal(const std::vector<JournalEntry>& entries,std::string* error=nullptr){
    const auto fail=[&](const std::string& why){if(error)*error=why;return false;};
    if(entries.size()>256)return fail("Journal exceeds bounded capacity.");
    std::set<std::string> paths,digests;
    for(std::size_t i=0;i<entries.size();++i){
        const auto& e=entries[i];
        if(e.path.empty()||e.path.size()>4096||e.identity.empty()||
           e.identity.size()>512||e.bytes==0||e.bytes>96ULL*1024*1024||
           !lowerHex256(e.sha256)||!paths.insert(e.path).second||
           !digests.insert(e.sha256).second||e.serial!=i+1||
           (i&&e.previousSha256!=entries[i-1].sha256)||
           (!i&&!e.previousSha256.empty())||
           (i&&e.source!=entries[0].source))
            return fail("Journal fork, stale revision, reused snapshot or invalid metadata.");
    }
    if(error)error->clear();
    return true;
}
} // namespace cad::autosave31
