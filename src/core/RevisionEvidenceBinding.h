#pragma once
// Sprint 24: common canonical identity comparison. Comparison is independent
// of inventory ordering but NEVER ignores duplicate IDs or any saved field.
// Use for both the old and new scene in a change-controlled manufacturing job.
#include "ProductionChangeImpact.h"
#include <map>
#include <string>
#include <type_traits>
#include <vector>
namespace cad::production {
inline bool sameRevisionRecord(const BodyRecord& a,const BodyRecord& b){
    return a.id==b.id&&a.geometryToken==b.geometryToken&&
        a.metadataToken==b.metadataToken&&a.partNumber==b.partNumber&&
        a.revision==b.revision&&a.assemblyPath==b.assemblyPath&&
        a.componentDefinitionId==b.componentDefinitionId&&a.dependsOn==b.dependsOn;
}
inline bool sameRevisionRecord(const SheetRecord& a,const SheetRecord& b){
    return a.sheetId==b.sheetId&&a.ownerId==b.ownerId&&
        a.contentToken==b.contentToken&&a.sourcesCurrent==b.sourcesCurrent&&
        a.sourceIds==b.sourceIds&&a.staleAnnotationIds==b.staleAnnotationIds;
}
template<class T> bool sameRevisionInventory(const std::vector<T>& actual,
                                              const std::vector<T>& evidence){
    static_assert(std::is_same_v<T,BodyRecord>||std::is_same_v<T,SheetRecord>);
    if(actual.size()!=evidence.size())return false;
    std::map<std::string,const T*> a,b;
    const auto key=[](const T& entry)->const std::string&{
        if constexpr(std::is_same_v<T,BodyRecord>)return entry.id;
        else return entry.sheetId;
    };
    for(const auto& value:actual)
        if(key(value).empty()||!a.emplace(key(value),&value).second)return false;
    for(const auto& value:evidence)
        if(key(value).empty()||!b.emplace(key(value),&value).second)return false;
    for(const auto& [id,row]:a)
        if(!b.contains(id)||!sameRevisionRecord(*row,*b.at(id)))return false;
    return true;
}
} // namespace cad::production
