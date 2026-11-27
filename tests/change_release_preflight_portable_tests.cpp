#include "core/ChangeReleasePreflight.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
using namespace cad::production;
static int assertions=0;
static void req(bool pass,const char* why){++assertions;if(!pass)throw std::runtime_error(why);}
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
int main(){try {
 auto job=example();
 // Real saved baseline differs from current revision. The earlier release
 // exporter failed to compare its old work-order inventory to this baseline.
 job.baseline[0].geometryToken="g2";
 job.baseline[0].revision="A";
 job.designReviews={{"plate","g3","m3","senior-engineer"}};
 const auto actualPrevious=job.baseline;
 const auto actualCurrent=job.current;
 const auto actualOldSheets=job.oldSheets;
 const auto actualCurrentSheets=job.currentSheets;
 const auto snapshot=review_detail::snapshot(job);
 std::vector<MeasurementProvenance> provenance;
 for(const auto& r:job.requirements)provenance.push_back({
    r.operation,r.key,"trace:"+r.key,"inspection-lab",r.geometryToken,snapshot});
 std::vector<IndependentReview> reviewers={
    {"ENGINEERING","lead-1",job.jobId,snapshot},
    {"QUALITY","checker-2",job.jobId,snapshot},
    {"MANUFACTURING","operator-3",job.jobId,snapshot}};
 ChangeReleasePreflightResult out;std::string err;
 req(assessChangeReleasePreflight(actualPrevious,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"valid preflight parse");
 req(out.readyForUnissuedHandoff,"valid changed-part release preflight ready");
 req(out.affectedParts==std::vector<std::string>{"plate"},"affected part inventory");
 req(out.affectedDrawings==std::vector<std::string>{"drawing-job"},"affected drawing inventory");
 req(out.status=="UNISSUED_REVIEW_ONLY","review cannot grant approval");
 const auto passed=out;
 // Stale prior design can never pass an otherwise-current job.
 auto changedPrior=actualPrevious;changedPrior[0].geometryToken="different";
 req(!assessChangeReleasePreflight(changedPrior,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"mismatched prior geometry refused");
 req(out.readyForUnissuedHandoff==passed.readyForUnissuedHandoff,"atomic output on failure");
 auto changedOldSheets=actualOldSheets;changedOldSheets[0].contentToken="new-old-drawing";
 req(!assessChangeReleasePreflight(actualPrevious,actualCurrent,changedOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"mismatched previous drawing refused");
 auto changedCurrent=actualCurrent;changedCurrent[0].metadataToken="m999";
 req(!assessChangeReleasePreflight(actualPrevious,changedCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"current scene edit refused");
 // Reordering the saved inventory must NOT count as a geometry change.
 auto orderedPrevious=actualPrevious;std::reverse(orderedPrevious.begin(),orderedPrevious.end());
 auto orderedCurrent=actualCurrent;std::reverse(orderedCurrent.begin(),orderedCurrent.end());
 req(assessChangeReleasePreflight(orderedPrevious,orderedCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"order-invariant source comparison");
 req(out.readyForUnissuedHandoff,"reorder must remain ready");
 // Duplicate stable identities must never be silently resolved by a map.
 auto duplicate=actualPrevious;duplicate[1]=duplicate[0];
 req(!assessChangeReleasePreflight(duplicate,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"duplicate body refused");
 req(assessChangeReleasePreflight(actualPrevious,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{},&out,&err),"missing acknowledgement reported");
 req(!out.readyForUnissuedHandoff&&!out.blockers.empty(),"missing drawing acknowledgement blocks handoff");
 req(assessChangeReleasePreflight(actualPrevious,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"reset valid state");
 provenance.pop_back();
 req(assessChangeReleasePreflight(actualPrevious,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"missing independent evidence reported");
 req(!out.readyForUnissuedHandoff&&!out.blockers.empty(),"missing evidence blocks");
 provenance.push_back({job.requirements.back().operation,job.requirements.back().key,
      "trace:"+job.requirements.back().key,"inspection-lab",
      job.requirements.back().geometryToken,snapshot});
 reviewers[1].reviewer=reviewers[0].reviewer;
 req(!assessChangeReleasePreflight(actualPrevious,actualCurrent,actualOldSheets,actualCurrentSheets,
      job,provenance,reviewers,{"drawing-job"},&out,&err),"reviewer independence enforced");
 std::cout << assertions << " paired-revision release preflight checks PASS\n";
} catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return 1;}}
