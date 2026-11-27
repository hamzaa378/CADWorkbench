#pragma once
// Sprint 25: explicit, collision-resistant recovery checkpoint naming and
// verification. Native Qt adapter writes an exact copy of a SAVED file with
// QSaveFile and SHA-256. Recovery never changes the active CAD document.
#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <vector>
namespace cad::recovery {
struct Checkpoint {
    std::string sourcePath,backupPath;
    std::string contentSha256,designRevision;
    std::size_t fileBytes=0;
};
inline bool safeHex256(const std::string& s){
    return s.size()==64&&std::all_of(s.begin(),s.end(),[](unsigned char c){
        return std::isdigit(c)||(c>='a'&&c<='f');});
}
inline bool validateCheckpoint(const Checkpoint& x,std::string* error=nullptr){
    const auto fail=[&](const std::string& msg){if(error)*error=msg;return false;};
    if(x.sourcePath.empty()||x.backupPath.empty()||x.sourcePath==x.backupPath||
       x.sourcePath.size()>4096||x.backupPath.size()>4096||x.designRevision.empty()||
       x.designRevision.size()>256||!safeHex256(x.contentSha256)||
       x.fileBytes==0||x.fileBytes>512ULL*1024*1024)
        return fail("Checkpoint path, digest, revision or size invalid.");
    return true;
}
inline bool validateRecoveryCatalog(const std::vector<Checkpoint>& entries,
                                    std::string* error=nullptr){
    if(entries.size()>1024){if(error)*error="Too many recovery records.";return false;}
    std::set<std::string> destinations;
    for(const auto& item:entries){
        if(!validateCheckpoint(item,error))return false;
        if(!destinations.insert(item.backupPath).second){
            if(error)*error="Recovery destination reused by two checkpoints.";
            return false;
        }
    }
    if(error)error->clear();
    return true;
}
} // namespace cad::recovery
