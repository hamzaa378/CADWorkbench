#include "core/AutosaveJournal31.h"
#include <iostream>
#include <stdexcept>
using namespace cad::autosave31;
static int checks=0;
static void check(bool v,const char* msg){++checks;if(!v)throw std::runtime_error(msg);}
int main(){try{
    std::vector<JournalEntry> history;std::string error;
    for(int i=0;i<256;++i){
        JournalEntry e;e.path="/snapshots/s"+std::to_string(i);
        // a fixed-width, lower-case digest; independent test data only.
        const auto tail=std::to_string(i);
        e.sha256=std::string(64-tail.size(),'a')+tail;
        e.previousSha256=i?history.back().sha256:"";
        e.source="/work/design.cadscene";e.identity="r"+std::to_string(i);
        e.serial=i+1;e.revision=i+1;e.bytes=100+i;
        history.push_back(e);
        check(verifyJournal(history,&error),"legitimate growing journal rejected");
    }
    auto valid=history;
    history[100].previousSha256="broken";
    check(!verifyJournal(history,&error),"broken parent accepted");history=valid;
    history[80].path=history[79].path;
    check(!verifyJournal(history,&error),"duplicate snapshot accepted");history=valid;
    history[90].serial=1;
    check(!verifyJournal(history,&error),"journal serial rollback accepted");history=valid;
    // User undo/redo can restore an older document revision; journal serial,
    // not the document revision, establishes checkpoint chronology.
    history[90].revision=1;
    check(verifyJournal(history,&error),"legitimate undo history rejected");history=valid;
    history[130].sha256="G"+history[130].sha256.substr(1);
    check(!verifyJournal(history,&error),"malformed hash accepted");history=valid;
    history.push_back(valid.back());
    check(!verifyJournal(history,&error),"journal over capacity accepted");
    std::cout<<"PASS Sprint31 autosave journal: "<<checks<<" checks, 256-entry stress\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
