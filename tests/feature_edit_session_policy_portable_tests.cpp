#include "core/FeatureEditSessionPolicy.h"
#include <iostream>
#include <stdexcept>
using namespace cad::edit_session;
namespace {int checks=0;void req(bool ok){++checks;if(!ok)throw std::runtime_error("Feature-edit review regression #"+std::to_string(checks));}}
int main(){try{
    Permit p; p.designFingerprint="current-design-revision";
    p.proposalDigest=std::string(64,'a');p.previewDigest=std::string(64,'b');
    p.roots={{"body-1","r1"},{"body-2","r2"}};
    p.impact.roots=2;p.impact.changed=3;
    p.impact.changedBodies={"body-1","body-2","downstream"};
    p.impact.staleSheets={"drawing-1"};p.impact.staleAnnotations={"drawing-1:dim-4"};
    std::string error;
    req(validatePermit(p,&error));
    const auto current=p.roots;
    req(mayCommit(p,p.designFingerprint,current,p.proposalDigest,p.previewDigest,{"drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,"wrong",current,p.proposalDigest,p.previewDigest,{"drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,current,std::string(64,'c'),p.previewDigest,{"drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,current,p.proposalDigest,std::string(64,'c'),{"drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,{{"body-1","r1"},{"body-2","new"}},p.proposalDigest,p.previewDigest,{"drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,current,p.proposalDigest,p.previewDigest,{},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,current,p.proposalDigest,p.previewDigest,{"drawing-1"},{},&error));
    req(!mayCommit(p,p.designFingerprint,current,p.proposalDigest,p.previewDigest,{"drawing-1","drawing-1"},{"drawing-1:dim-4"},&error));
    req(!mayCommit(p,p.designFingerprint,{{"body-1","r1"}},p.proposalDigest,p.previewDigest,{"drawing-1"},{"drawing-1:dim-4"},&error));
    auto changed=p;changed.roots[0].id="unrelated";req(!validatePermit(changed,&error));
    changed=p;changed.proposalDigest="bad";req(!validatePermit(changed,&error));
    changed=p;changed.roots.push_back(changed.roots[0]);req(!validatePermit(changed,&error));
    changed=p;changed.impact.changedBodies={"body-1"};req(!validatePermit(changed,&error));
    for(int i=0;i<750;++i){
        auto variant=p;
        variant.roots[1].geometryToken="revision-"+std::to_string(i);
        req(validatePermit(variant,&error));
        req(mayCommit(variant,variant.designFingerprint,variant.roots,variant.proposalDigest,variant.previewDigest,
                      {"drawing-1"},{"drawing-1:dim-4"},&error));
        variant.roots[1].geometryToken+="-stale";
        req(!mayCommit(variant,p.designFingerprint,p.roots,p.proposalDigest,p.previewDigest,
                       {"drawing-1"},{"drawing-1:dim-4"},&error));
    }
    std::cout<<checks<<" two-phase edit session policy assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
