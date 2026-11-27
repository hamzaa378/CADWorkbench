#include "core/RecoveryRestorePolicy.h"
#include <iostream>
#include <stdexcept>
using namespace cad::recovery;
namespace {int checks=0;void req(bool ok){++checks;if(!ok)throw std::runtime_error("Recovery restore policy regression #"+std::to_string(checks));}}
int main(){try{
    Checkpoint c{"C:\\CAD\\design.cadscene","D:\\Backups\\copy.cadscene",std::string(64,'a'),"geometry-v1",85000};
    std::string reason;
    req(validateRestoreDestination(c,"D:/Restored/NewDesign",c.contentSha256,&reason));
    req(!validateRestoreDestination(c,"D:/Restored/NewDesign",std::string(64,'b'),&reason));
    req(!validateRestoreDestination(c,"C:/CAD/design.cadscene",c.contentSha256,&reason));
    req(!validateRestoreDestination(c,"d:/backups/copy.cadscene",c.contentSha256,&reason));
    req(!validateRestoreDestination(c,"D:/Restored/../Backups",c.contentSha256,&reason));
    req(!validateRestoreDestination(c,"/",c.contentSha256,&reason));
    req(!validateRestoreDestination(c,"",c.contentSha256,&reason));
    auto bad=c;bad.fileBytes=0;
    req(!validateRestoreDestination(bad,"D:/Restored",bad.contentSha256,&reason));
    for(int i=0;i<400;++i){
        const auto dest="D:/Restored/Recovery-"+std::to_string(i);
        req(validateRestoreDestination(c,dest,c.contentSha256,&reason));
    }
    std::cout<<checks<<" restore-to-new-folder policy assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
