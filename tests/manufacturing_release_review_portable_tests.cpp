#include "core/ManufacturingReleaseReview.h"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace cad::production;
static int checks=0;static void req(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
static WorkOrderEvidence example(){
 WorkOrderEvidence w;
 w.jobId="fixture-assembly-revision-3";
 w.baseline={{"plate","g3","m3","PL-1","B","Line1","PL-1",{}},
             {"pin","g4","m4","PI-1","C","Line1","PI-1",{}}};
 w.current=w.baseline;
 w.currentSheets={{"drawing-job","plate",{"plate","pin"},true,{}}};
 w.oldSheets=w.currentSheets;
 w.requirements={{"hole-job",Operation::HoleInspection,"plate","g3"},
                 {"bend-job",Operation::BendPlanning,"plate","g3"},
                 {"fit-job",Operation::ThermalFit,"fit-job",""},
                 {"drawing-job",Operation::DrawingReview,"drawing-job",""}};
 HoleEvidence h;h.key="hole-job";h.sourceId="plate";h.geometryToken="g3";
 h.nominal={{"plate","g3",1,10,20,8}};
 cad::inspection::IndependentHoleMeasurement m;
 m.bodyId="plate";m.geometryToken="g3";m.holeNumber=1;
 m.measuredDatumXmm=10;m.measuredDatumYmm=20;
 m.measuredProjectedXmm=10;m.measuredProjectedYmm=20;
 m.actualDiameterMm=8;m.minimumDiameterMm=7.9;m.maximumDiameterMm=8.1;
 m.diametralPositionToleranceMm=0.5;
 h.measured={m};w.holes={h};
 BendEvidence bend;bend.key="bend-job";bend.sourceId="plate";bend.geometryToken="g3";
 std::string error;
 if(!cad::sheet::inspectBendSequence({20,20,20},1,{{90,2,0.33},{-90,2,0.33}},&bend.development,&error))
   throw std::runtime_error("test fixture bends invalid: "+error);
 bend.operations={{1,3,{}},{2,3,{1}}};bend.limits={10,125};w.bends={bend};
 ThermalEvidence thermal;thermal.key="fit-job";thermal.sources={{"plate","g3"},{"pin","g4"}};
 cad::workshop::ThermalToleranceTerm term;
 term.dimension={"gap",2.0,-0.1,0.1,1};term.alphaPerKelvin=1e-5;term.referenceTemperatureC=20;
 thermal.terms={term};thermal.lowC=0;thermal.highC=80;
 thermal.minGapMm=1;thermal.maxGapMm=3;w.fits={thermal};
 DrawingEvidence drawing;drawing.key="drawing-job";
 drawing.previousSources={{"plate","g3","m3"},{"pin","g4","m4"}};
 drawing.currentSources=drawing.previousSources;
 drawing.previousAnnotations={{"dimension","plate","g3","m3",true,false}};
 drawing.currentAnnotations=drawing.previousAnnotations;
 w.drawings={drawing};
 return w;
}
int main(){try{
 auto job=example();ReleaseReviewPackage out;std::string err;
 const auto token=cad::production::review_detail::snapshot(job);
 std::vector<MeasurementProvenance> p;
 for(const auto& req:job.requirements)p.push_back({req.operation,req.key,"record:"+req.key,"inspection-lab",req.geometryToken,token});
 std::vector<IndependentReview> reviewers={{"ENGINEERING","engineer-1",job.jobId,token},
                                           {"QUALITY","checker-2",job.jobId,token},
                                           {"MANUFACTURING","technologist-3",job.jobId,token}};
 req(prepareUnissuedReleaseReview(job,p,reviewers,&out,&err),"valid unissued package");
 req(out.reviewComplete&&out.blockers.empty(),"complete review preflight");
 req(out.unissuedManifestJson.find("UNISSUED_REVIEW_ONLY")!=std::string::npos,"unissued invariant");
 req(out.unissuedManifestJson.find("snapshot_digest_is_cryptographic\":false")!=std::string::npos,"non-signature marked");
 auto before=out;
 p[0].sourceSnapshot="stale-design";
 req(!prepareUnissuedReleaseReview(job,p,reviewers,&out,&err),"stale measurement rejected");
 req(out.unissuedManifestJson==before.unissuedManifestJson,"package transactional");
 p[0].sourceSnapshot=token;
 reviewers[1].reviewer="engineer-1";
 req(!prepareUnissuedReleaseReview(job,p,reviewers,&out,&err),"not independent reviewers");
 reviewers[1].reviewer="checker-2";
 p.pop_back();
 req(prepareUnissuedReleaseReview(job,p,reviewers,&out,&err),"missing provenance produces review-blocking report");
 req(!out.reviewComplete&&!out.blockers.empty(),"missing evidence blocks review");
 job.current[0].geometryToken="changed";job.current[0].revision="C";
 req(cad::production::review_detail::snapshot(job)!=token,"geometry revision invalidates source fingerprint");
 auto hostile=example();hostile.jobId="engineering\"\nnew-line";
 req(cad::production::review_detail::snapshot(hostile)!=token,"new identity changes token");
 std::cout<<checks<<" manufacturing release assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
