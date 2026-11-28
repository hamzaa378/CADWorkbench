#pragma once
// Kernel-independent policy for one local component family. Identity is a
// declared label digest, not proof of publisher authenticity.
#include <string>
#include <vector>
#include <unordered_set>
namespace cad::revision62 {
struct Binding { std::string owner, definition, family, digest, version; };
inline bool hexDigest(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
inline bool valid(const Binding& b){return !b.owner.empty()&&b.owner.size()<=64&&!b.definition.empty()&&b.definition.size()<=64&&hexDigest(b.family)&&hexDigest(b.digest)&&!b.version.empty()&&b.version.size()<=160;}
inline bool inventory(const std::vector<Binding>& rows){
    if(rows.size()>128)return false;
    std::unordered_set<std::string> owners;
    for(const auto& b:rows){if(!valid(b)||!owners.insert(b.owner).second)return false;
        if(b.definition!=rows.front().definition||b.family!=rows.front().family||b.digest!=rows.front().digest||b.version!=rows.front().version)return false;}
    return true;
}
inline bool adoption(const std::vector<Binding>& rows,const std::string& family,const std::string& oldDigest,const std::string& oldVersion,const std::string& nextDigest,const std::string& nextVersion){
    return !rows.empty()&&inventory(rows)&&rows.front().family==family&&rows.front().digest==oldDigest&&rows.front().version==oldVersion&&hexDigest(nextDigest)&&nextDigest!=oldDigest&&!nextVersion.empty()&&nextVersion.size()<=160&&nextVersion!=oldVersion;
}
}
