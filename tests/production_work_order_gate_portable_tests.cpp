#include "core/ProductionWorkOrderGate.h"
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
 auto job=example();WorkOrderGateResult report;std::string error;
 req(assessWorkOrderReadiness(job,&report,&error),"complete work order valid");
 req(report.readyForIndependentReleaseReview&&report.passing==4&&report.blocked==0,"all four services integrated");
 job.holes[0].measured[0].measuredDatumXmm=11;
 job.holes[0].measured[0].measuredProjectedXmm=11;
 req(assessWorkOrderReadiness(job,&report,&error),"nonconforming hole is a valid review");
 req(!report.readyForIndependentReleaseReview&&report.blocked==1,"hole failure blocks shop job");
 job=example();job.bends[0].limits.maximumSupportedAngleDegrees=60;
 req(assessWorkOrderReadiness(job,&report,&error),"tooling exclusion is a valid review");
 req(report.blocked==1&&report.checks[1].accepted==false,"tooling blocks job");
 job=example();job.fits[0].minGapMm=5;job.fits[0].maxGapMm=8;
 req(assessWorkOrderReadiness(job,&report,&error),"thermal noncompliance is a valid review");
 req(report.blocked==1&&report.checks[2].accepted==false,"thermal failure blocks job");
 job=example();job.drawings[0].currentAnnotations[0].capturedGeometryToken="stale";
 req(assessWorkOrderReadiness(job,&report,&error),"drawing stale is a valid review");
 req(report.blocked==1&&report.checks[3].accepted==false,"drawing stale blocks job");
 job=example();job.current[0].geometryToken="g5";
 WorkOrderGateResult prior=report;
 req(!assessWorkOrderReadiness(job,&report,&error),"stale hole revision hard rejected");
 req(report.blocked==prior.blocked,"hard failure output atomic");
 job=example();job.current[0].geometryToken="g5";job.current[0].revision="C";
 job.holes[0].geometryToken="g5";job.holes[0].nominal[0].geometryToken="g5";
 job.holes[0].measured[0].geometryToken="g5";job.requirements[0].geometryToken="g5";
 job.bends[0].geometryToken="g5";job.requirements[1].geometryToken="g5";
 job.fits[0].sources[0].second="g5";
 job.drawings[0].currentSources[0].geometryToken="g5";
 job.drawings[0].currentAnnotations[0].capturedGeometryToken="g5";
 req(assessWorkOrderReadiness(job,&report,&error),"modified geometry parsed");
 req(!report.readyForIndependentReleaseReview,"missing changed-body review blocks job");
 job.designReviews={{"plate","g5","m3","independent-checker"}};
 job.drawings[0].bodyReviews={{"plate","g5","m3","independent-checker"}};
 job.drawings[0].annotationReviews={{"dimension","plate","g5","m3","independent-checker"}};
 req(assessWorkOrderReadiness(job,&report,&error),"revision-bound reviews accepted");
 req(report.readyForIndependentReleaseReview,"controlled design change passes with signatures");
 job.designReviews[0].geometryToken="g3";
 req(!assessWorkOrderReadiness(job,&report,&error),"stale review token rejected");
 job=example();job.currentSheets[0].sourcesCurrent=false;
 req(assessWorkOrderReadiness(job,&report,&error),"stale saved drawing is a valid noncompliant result");
 req(!report.readyForIndependentReleaseReview&&report.blocked==1,"stale sheet blocks release even with current exported annotations");
 job=example();job.drawings[0].currentSources.pop_back();
 req(!assessWorkOrderReadiness(job,&report,&error),"missing saved sheet source rejects fabricated drawing evidence");
 job=example();job.holes.push_back(job.holes[0]);
 req(!assessWorkOrderReadiness(job,&report,&error),"duplicated evidence rejected");
 std::cout<<checks<<" multi-discipline work order assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
