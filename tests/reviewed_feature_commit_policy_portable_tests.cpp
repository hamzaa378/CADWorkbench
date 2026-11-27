#include "core/ReviewedFeatureCommitPolicy.h"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace cad::reviewed_edit;
static int checks=0;
static void req(bool okay){++checks;if(!okay)throw std::runtime_error("reviewed feature gate failure #"+std::to_string(checks));}
static std::string sample(int sheets=1){
    return "ATOMIC_FEATURE_PREVIEW\nroots=2\nchanged=2\nbody_ids=b1,b2\nnewly_stale_sheets="+
        std::to_string(sheets)+"\nnewly_stale_annotations=1\nreview_sheet_ids="+
        (sheets?"dw1":"")+"\nreview_annotation_ids=dw1:dim-1\nstatus=READ_ONLY";
}
int main(){try{
  Preview p;std::string e;
  req(parsePreview(sample(),&p,&e));
  req(p.roots==2&&p.changedBodies==std::vector<std::string>({"b1","b2"}));
  req(!requireExactDrawingAcknowledgement(p,{},{}));
  req(!requireExactDrawingAcknowledgement(p,{"dw1"},{}));
  req(requireExactDrawingAcknowledgement(p,{"dw1"},{"dw1:dim-1"},&e));
  req(!requireExactDrawingAcknowledgement(p,{"dw1","dw1"},{"dw1:dim-1"}));
  req(!requireExactDrawingAcknowledgement(p,{"dw1","other"},{"dw1:dim-1"}));
  const Preview previous=p;
  req(!parsePreview(sample(2),&p,&e));
  req(p.roots==previous.roots&&p.staleSheets==previous.staleSheets);
  for(const auto& bad:std::vector<std::string>{
       "NO_PREVIEW\nroots=1",sample()+"\nstatus=READ_ONLY",sample()+"\nextra=value",
       "ATOMIC_FEATURE_PREVIEW\nroots=\nstatus=READ_ONLY",
       "ATOMIC_FEATURE_PREVIEW\nroots=12x\nstatus=READ_ONLY"})
      req(!parsePreview(bad,&p,&e));
  auto malformed=sample();malformed.replace(malformed.find("b1,b2"),5,"b1,b1");
  req(!parsePreview(malformed,&p,&e));
  for(int i=0;i<200;++i){
      auto t=sample();req(parsePreview(t,&p,&e));
      req(requireExactDrawingAcknowledgement(p,{"dw1"},{"dw1:dim-1"},&e));
  }
  std::cout<<checks<<" reviewed feature edit preflight checks passed\n";
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
