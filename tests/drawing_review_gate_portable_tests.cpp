#include "core/DrawingReviewGate.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace cad::drawing_audit;
static int checks=0;static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
int main(){try{
    std::vector<Source> before{{"A","geom1","meta1"}},after{{"A","geom2","meta1"}};
    std::vector<Annotation> old{{"D1","A","geom1","meta1",true,false}},
        updated{{"D1","A","geom2","meta1",true,false}};
    DrawingReviewGateResult result;std::string err;
    check(assessDrawingReviewReadiness(before,old,after,updated,{}, {},{},&result,&err),"revision review");
    check(!result.readyForIndependentApproval,"unreviewed change should block");
    check(result.unreviewedBodyIds.size()==1&&result.unreviewedAnnotationIds.size()==1,"both review kinds tracked");
    const std::vector<BodyReviewAcknowledgement> bodyReview{{"A","geom2","meta1","QA"}};
    const std::vector<AnnotationReviewAcknowledgement> annoReview{{"D1","A","geom2","meta1","Engineer"}};
    check(assessDrawingReviewReadiness(before,old,after,updated,bodyReview,annoReview,{},&result,&err),"review stamps match");
    check(result.readyForIndependentApproval&&result.reviewedBodies==1&&result.reviewedAnnotations==1,"complete signoff readiness");
    updated[0].capturedGeometryToken="geom1";
    check(assessDrawingReviewReadiness(before,old,after,updated,bodyReview,{},{},&result,&err),"stale annotations are disposition");
    check(!result.readyForIndependentApproval&&!result.staleReferences.empty(),"stale reference cannot be reviewed away");
    updated[0].capturedGeometryToken="geom2";
    auto copy=result;
    check(!assessDrawingReviewReadiness(before,old,after,updated,{{"A","geom1","meta1","QA"}},annoReview,{},&result,&err),"obsolete body review refused");
    check(result.staleReferences.size()==copy.staleReferences.size(),"malformed review preserves output");
    check(!assessDrawingReviewReadiness(before,old,after,updated,bodyReview,{{"D1","A","geom1","meta1","QA"}},{},&result,&err),"obsolete annotation stamp refused");
    check(!assessDrawingReviewReadiness(before,old,after,updated,{bodyReview[0],bodyReview[0]},annoReview,{},&result,&err),"duplicate body stamp refused");
    check(!assessDrawingReviewReadiness(before,old,after,updated,bodyReview,{annoReview[0],annoReview[0]},{},&result,&err),"duplicate annotation stamp refused");
    updated.clear();
    check(!assessDrawingReviewReadiness(before,old,after,updated,bodyReview,{},{},&result,&err),"empty annotation inventory malformed");
    updated={{"D2","A","geom2","meta1",true,false}};
    check(assessDrawingReviewReadiness(before,old,after,updated,bodyReview,{},{},&result,&err),"replaced annotation review");
    check(!result.readyForIndependentApproval,"removed annotation must not silently pass");
    check(assessDrawingReviewReadiness(before,old,after,updated,bodyReview,
        {{"D2","A","geom2","meta1","Engineer"}},
        {{"D1","A","geom1","meta1","QA"}},&result,&err),"acknowledged removal");
    check(result.readyForIndependentApproval,"explicitly reviewed replacement is eligible");
    check(!assessDrawingReviewReadiness(before,old,after,updated,bodyReview,
        {{"D2","A","geom2","meta1","Engineer"}},
        {{"D1","A","obsolete","meta1","QA"}},&result,&err),"outdated removal stamp refused");
    std::cout<<checks<<" drawing review readiness assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
