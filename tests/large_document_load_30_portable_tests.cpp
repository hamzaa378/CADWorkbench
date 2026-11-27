#include "core/LargeDocumentLoadPolicy30.h"
#include <iostream>
#include <stdexcept>
using namespace cad::large30;
namespace {int n=0;void check(bool v,const char* why){++n;if(!v)throw std::runtime_error(why);}}
int main(){try{
 State s;check(begin(100*1024*1024,120*1024*1024,&s),"100 MiB rejected");
 for(int i=0;i<100;++i)check(acceptChunk(&s,1024*1024,false),"stream chunk refused");
 check(finish(&s)&&s.complete&&s.chunks==100,"streaming result incorrect");
 check(!acceptChunk(&s,1,false),"allowed data after completion");
 check(!begin(200*1024*1024,120*1024*1024,&s),"budget exceeded without rejection");
 check(!begin(513*1024*1024,1000*1024*1024,&s),"absolute size cap ignored");
 check(begin(100,100,&s),"fresh preflight failed");
 check(!acceptChunk(&s,50,true),"cancellation not enforced");
 check(s.readBytes==0,"cancelled read mutated byte count");
 check(!finish(&s),"incomplete stream accepted");
 check(!acceptChunk(&s,101,false),"over-read accepted");
 check(acceptChunk(&s,100,false)&&finish(&s),"exact read rejected");
 std::cout<<"PASS Sprint30 bounded document preflight: "<<n<<" assertions\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
