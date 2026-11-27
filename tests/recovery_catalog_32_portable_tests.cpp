#include "../src/core/RecoveryCatalog32.h"
#include <cassert>
#include <iostream>
using namespace cad;
int main(){
    std::vector<recovery32::Entry> entries;
    
    for(int i=1;i<=256;++i){
        recovery32::Entry e;
        e.metadata.path="/recovery/"+std::to_string(i)+".cadscene";
        const std::string index=std::to_string(i);
        e.metadata.sha256=std::string(64-index.size(),'b')+index;
        e.metadata.previousSha256=i==1?"":entries.back().metadata.sha256;
        e.metadata.source="/project/main.cadscene";
        e.metadata.identity="part:"+std::to_string(i);
        e.metadata.serial=i;e.metadata.revision=i;e.metadata.bytes=1024;
        e.exists=true;e.digestMatches=true;e.insideRecoveryDirectory=true;
        e.regularNonLinkedFile=true;
        entries.push_back(std::move(e));
    }
    recovery32::Catalog c;std::string error;
    assert(recovery32::review(entries,&c,&error)&&c.verified==256&&c.recoverable);
    assert(recovery32::canRestore(c,255,256));
    entries[29].digestMatches=false;
    assert(recovery32::review(entries,&c,&error)&&c.verified==255&&!recovery32::canRestore(c,29,256));
    entries[29].digestMatches=true;entries[30].insideRecoveryDirectory=false;
    assert(recovery32::review(entries,&c,&error)&&!recovery32::canRestore(c,30,256));
    entries[30].insideRecoveryDirectory=true;entries[32].regularNonLinkedFile=false;
    assert(recovery32::review(entries,&c,&error)&&!recovery32::canRestore(c,32,256));
    entries[32].regularNonLinkedFile=true;
    entries[40].metadata.previousSha256="invalid";
    assert(!recovery32::review(entries,&c,&error));
    entries[40].metadata.previousSha256=entries[39].metadata.sha256;
    entries[41].metadata.path=entries[40].metadata.path;
    assert(!recovery32::review(entries,&c,&error));
    entries[41].metadata.path="/recovery/42.cadscene";
    assert(recovery32::review(entries,&c,&error)&&c.invalid.empty());
    std::cout<<"PASS Sprint32 recovery catalog integrity and restore gates (256 entries)\n";
}
