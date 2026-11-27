#pragma once
// Sprint 26: restore only to a dedicated *new* directory; NEVER overwrite a
// saved design, an existing recovery checkpoint, or an active work folder.
#include "DocumentRecoveryCheckpointPolicy.h"
#include <algorithm>
#include <cctype>
#include <string>
namespace cad::recovery {
inline std::string normalizedPath(std::string path){
    for(char& c:path){if(c=='\\')c='/';else c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));}
    while(path.size()>1&&path.back()=='/')path.pop_back();
    return path;
}
inline bool validateRestoreDestination(const Checkpoint& snapshot,
      const std::string& selectedNewDirectory,
      const std::string& expectedDigest,std::string* error=nullptr){
    const auto fail=[&](const char* why){if(error)*error=why;return false;};
    if(!validateCheckpoint(snapshot,error))return false;
    const auto selected=normalizedPath(selectedNewDirectory);
    const auto src=normalizedPath(snapshot.sourcePath);
    const auto backup=normalizedPath(snapshot.backupPath);
    if(selected.empty()||selected.size()>4096||selected==src||selected==backup||
       selected=="."||selected=="/"||selected.find("..")!=std::string::npos||
       selected.find('\n')!=std::string::npos||
       selected.find('\r')!=std::string::npos)
        return fail("Invalid restore location: choose a dedicated new directory.");
    if(expectedDigest!=snapshot.contentSha256||!safeHex256(expectedDigest))
        return fail("Recovery source digest does not match its checked checkpoint.");
    if(error)error->clear();
    return true;
}
} // namespace cad::recovery
