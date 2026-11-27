#include "core/RevisionJournal30.h"
#include <iostream>
#include <stdexcept>
using namespace cad::journal30;
namespace{int count=0;void check(bool b,const char* why){++count;if(!b)throw std::runtime_error(why);}}
int main(){try{
 std::vector<Entry> history;std::string why;Review reviewed;
 for(int i=1;i<=500;++i){
   Entry e;e.documentId="gearbox";e.checkpointPath="checkpoint-"+std::to_string(i);
   e.sha256=std::string(64,'a'+i%6);const auto value=std::to_string(i);e.sha256.replace(8-value.size(),value.size(),value);
   // numeric digit prefix may be <8, remaining are hex chars.
   e.previousSha256=history.empty()?"":history.back().sha256;
   e.serial=i;e.sizeBytes=1024*i;e.committed=true;
   std::vector<Entry> next;
   check(append(history,e,&next,&why),"valid append rejected");history=std::move(next);
 }
 check(verify(history,&reviewed),"500 revision journal rejected");
 check(reviewed.entries==500&&reviewed.latestSerial==500&&reviewed.recoverable,"wrong journal head");
 auto old=history;Entry bad=history.back();bad.serial+=2;bad.checkpointPath="new";bad.sha256=std::string(64,'f');
 check(!append(history,bad,&history),"serial gap accepted");
 check(history.size()==old.size()&&history.back().sha256==old.back().sha256,"atomic append clobbered earlier journal");
 bad.serial=501;bad.previousSha256=std::string(64,'0');
 check(!append(history,bad,&history),"forked previous hash accepted");
 bad.previousSha256=old.back().sha256;bad.documentId="other";
 check(!append(history,bad,&history),"mixed document identity accepted");
 bad.documentId="gearbox";bad.checkpointPath=old[0].checkpointPath;
 check(!append(history,bad,&history),"duplicate checkpoint path accepted");
 bad.checkpointPath="unique";bad.committed=false;
 check(!append(history,bad,&history),"uncommitted journal accepted");
 bad.committed=true;bad.sha256="notSHA";
 check(!append(history,bad,&history),"invalid digest accepted");
 std::cout<<"PASS Sprint30 revision journal: "<<count<<" assertions, 500 checkpoint chain\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
