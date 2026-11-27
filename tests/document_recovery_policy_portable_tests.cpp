#include "core/DocumentRecoveryCheckpointPolicy.h"
#include <iostream>
#include <stdexcept>
using namespace cad::recovery;
int checks=0;void req(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
int main(){try{
    Checkpoint a{"C:/project/v1.cadscene","D:/recovery/v1-copy.cadscene",std::string(64,'a'),"rev1",4096};
    std::string err;
    req(validateCheckpoint(a,&err),"normal checkpoint");
    req(validateRecoveryCatalog({a},&err),"valid catalog");
    auto b=a;b.backupPath="D:/recovery/v2-copy.cadscene";
    req(validateRecoveryCatalog({a,b},&err),"unique checkpoint destinations");
    b.backupPath=a.backupPath;
    req(!validateRecoveryCatalog({a,b},&err),"duplicate backup forbidden");
    b=a;b.backupPath=b.sourcePath;
    req(!validateCheckpoint(b,&err),"source overwritten forbidden");
    b=a;b.contentSha256=std::string(64,'z');
    req(!validateCheckpoint(b,&err),"invalid checksum forbidden");
    b=a;b.fileBytes=0;
    req(!validateCheckpoint(b,&err),"empty backup forbidden");
    b=a;b.fileBytes=513ULL*1024*1024;
    req(!validateCheckpoint(b,&err),"oversize backup forbidden");
    std::cout<<checks<<" recovery policy assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
