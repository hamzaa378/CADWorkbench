#pragma once
// Portable Sprint 32 verification policy. No snapshot is trusted merely
// because it appears in a journal. Physical files require independent SHA-256.
#include "AutosaveJournal31.h"
#include <string>
#include <vector>
namespace cad::recovery32 {
struct Entry {autosave31::JournalEntry metadata;bool exists=false;bool digestMatches=false;bool insideRecoveryDirectory=false;bool regularNonLinkedFile=false;};
struct Catalog {std::size_t verified=0;std::vector<std::size_t> invalid;bool recoverable=false;};
inline bool review(const std::vector<Entry>& entries,Catalog* result,std::string* error=nullptr){
    const auto fail=[&](const std::string& message){if(error)*error=message;return false;};
    if(!result||entries.empty()||entries.size()>256)return fail("Expected 1-256 recovery journal entries.");
    std::vector<autosave31::JournalEntry> metadata;metadata.reserve(entries.size());
    for(const auto& entry:entries)metadata.push_back(entry.metadata);
    std::string reason;
    if(!autosave31::verifyJournal(metadata,&reason))return fail(reason);
    Catalog catalog;
    for(std::size_t i=0;i<entries.size();++i){
        const auto& entry=entries[i];
        if(entry.exists&&entry.digestMatches&&entry.insideRecoveryDirectory&&entry.regularNonLinkedFile)
            ++catalog.verified;
        else catalog.invalid.push_back(i);
    }
    catalog.recoverable=catalog.verified>0;
    *result=std::move(catalog);
    if(error)error->clear();
    return true;
}
inline bool canRestore(const Catalog& review,std::size_t index,std::size_t count){
    if(!review.recoverable||index>=count)return false;
    for(const auto invalid:review.invalid)if(invalid==index)return false;
    return true;
}
} // namespace cad::recovery32
