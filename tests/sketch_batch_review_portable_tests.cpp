#include "core/SketchBatchReviewPolicy.h"
#include <stdexcept>
#include <iostream>
using namespace cad::sketch_batch;
namespace {int checks=0;void expect(bool ok){++checks;if(!ok)throw std::runtime_error("Sketch review #"+std::to_string(checks));}}
int main(){try{
    Permit p;p.design="design:7";p.documentRevision=19;
    p.proposalSha256=std::string(64,'a');p.previewSha256=std::string(64,'b');
    p.roots={{"A","ta"},{"B","tb"}};p.changedBodies={"A","B","linked-C"};
    p.staleSheets={"sheet1"};p.staleAnnotations={"sheet1:edge3"};p.assemblyReview={"linked-C"};
    expect(valid(p));
    auto allow=[&](const Permit& x){return mayCommit(x,p.design,p.documentRevision,p.roots,
        p.proposalSha256,p.previewSha256,{"sheet1"},{"sheet1:edge3"},{"linked-C"});};
    expect(allow(p));
    expect(!mayCommit(p,"modified",19,p.roots,p.proposalSha256,p.previewSha256,
                      {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,20,p.roots,p.proposalSha256,p.previewSha256,
                      {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,19,{{"A","ta"},{"B","other"}},p.proposalSha256,p.previewSha256,
                      {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,19,p.roots,std::string(64,'c'),p.previewSha256,
                      {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,19,p.roots,p.proposalSha256,std::string(64,'c'),
                      {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,19,p.roots,p.proposalSha256,p.previewSha256,
                      {},{"sheet1:edge3"},{"linked-C"}));
    expect(!mayCommit(p,p.design,19,p.roots,p.proposalSha256,p.previewSha256,
                      {"sheet1"},{"sheet1:edge3"},{}));
    expect(!mayCommit(p,p.design,19,p.roots,p.proposalSha256,p.previewSha256,
                      {"sheet1"},{"sheet1:edge3","sheet1:edge3"},{"linked-C"}));
    auto modified=p;modified.changedBodies={"linked-C"};expect(!valid(modified));
    modified=p;modified.roots.push_back(modified.roots[0]);expect(!valid(modified));
    modified=p;modified.proposalSha256="invalid";expect(!valid(modified));
    modified=p;modified.assemblyReview={"linked-C","linked-C"};expect(!valid(modified));
    for(int i=0;i<1200;++i){
        auto v=p;v.documentRevision+=i+1;
        expect(valid(v));
        expect(!mayCommit(v,p.design,p.documentRevision,p.roots,p.proposalSha256,p.previewSha256,
                          {"sheet1"},{"sheet1:edge3"},{"linked-C"}));
    }
    std::cout<<checks<<" review/TOCTOU/acknowledgement checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
