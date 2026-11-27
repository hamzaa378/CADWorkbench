#include "core/ConfigurationReleaseMatrix.h"
#include <iostream>
#include <stdexcept>
using namespace cad::production;
static int checks=0;
static void req(bool x){++checks;if(!x)throw std::runtime_error("variant matrix check "+std::to_string(checks));}
static ConfigurationReleaseInput example(const std::string& name){
 ConfigurationReleaseInput v;v.configurationId=name;
 v.workOrder.jobId="job:"+name;
 v.workOrder.baseline={{"part","geom-1","meta-1","PL-1","B","machine","component",{}}};
 v.workOrder.current=v.workOrder.baseline;
 v.workOrder.oldSheets={{"sheet","part",{"part"},true,{},"sv1"}};
 v.workOrder.currentSheets=v.workOrder.oldSheets;
 v.workOrder.requirements={{"holing",Operation::HoleInspection,"part","geom-1"}};
 HoleEvidence hole;hole.key="holing";hole.sourceId="part";hole.geometryToken="geom-1";
 hole.nominal={{"part","geom-1",1,5,7,6}};
 cad::inspection::IndependentHoleMeasurement actual;
 actual.bodyId="part";actual.geometryToken="geom-1";actual.holeNumber=1;
 actual.measuredDatumXmm=5;actual.measuredDatumYmm=7;
 actual.measuredProjectedXmm=5;actual.measuredProjectedYmm=7;
 actual.actualDiameterMm=6;actual.minimumDiameterMm=5.8;actual.maximumDiameterMm=6.2;
 actual.diametralPositionToleranceMm=0.3;
 hole.measured={actual};v.workOrder.holes={hole};
 auto token=review_detail::snapshot(v.workOrder);
 v.measurements={{Operation::HoleInspection,"holing","evidence:"+name,"CMM probe", "geom-1",token}};
 v.reviewers={{"ENGINEERING","engineer:"+name,v.workOrder.jobId,token},
              {"QUALITY","quality:"+name,v.workOrder.jobId,token},
              {"MANUFACTURING","machine:"+name,v.workOrder.jobId,token}};
 return v;
}
int main(){try{
 ConfigurationReleaseMatrix out;std::string error;
 auto a=example("A"),b=example("B");
 req(buildConfigurationReleaseMatrix({a,b},&out,&error));
 req(out.configurations.size()==2&&out.allReadyForIndependentReview);
 req(out.configurations[0].status=="UNISSUED_REVIEW_ONLY");
 auto good=out;
 req(!buildConfigurationReleaseMatrix({a,a},&out,&error));
 req(out.configurations==good.configurations);
 b.measurements[0].evidenceId=a.measurements[0].evidenceId;
 req(!buildConfigurationReleaseMatrix({a,b},&out,&error));
 b=example("B");b.measurements.clear();
 req(buildConfigurationReleaseMatrix({a,b},&out,&error));
 req(!out.allReadyForIndependentReview&&!out.configurations.back().blockers.empty());
 b=example("B");b.reviewers.pop_back();
 req(buildConfigurationReleaseMatrix({a,b},&out,&error));
 req(!out.allReadyForIndependentReview);
 b=example("B");b.measurements[0].sourceSnapshot="outdated";
 req(!buildConfigurationReleaseMatrix({a,b},&out,&error));
 for(int i=0;i<75;++i){b=example("B");req(buildConfigurationReleaseMatrix({a,b},&out,&error));req(out.allReadyForIndependentReview);}
 std::cout<<checks<<" configuration release matrix checks passed\n";
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
