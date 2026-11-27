#include "core/IndustrialLinearStage36.h"
#include <iostream>
#include <random>
#include <stdexcept>
using namespace cad::stage36;
namespace {
std::size_t checks=0;
void ck(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
bool near(double a,double b){return std::abs(a-b)<1e-9*std::max(1.0,std::abs(b));}
void verify(const Dimensions& d){
    Layout p;std::string why;ck(make(d,&p,&why),"valid stage rejected");
    const auto r=d.railDiameter/2,s=d.screwDiameter/2,half=d.railSpacing/2,C=d.carriageLength,L=d.length;
    ck(p.definitions.size()==(d.toolingPlaten?14:12)&&p.bodies.size()==(d.toolingPlaten?35:30),"part count");
    ck(near(p.travel,(L-40-C-6)/2)&&p.travel>=12,"stroke");
    ck(near(p.railBore,2*(r+d.radialClearance))&&near(p.driveBore,2*(s+d.radialClearance)),"running clearances");
    ck(near(p.carriageRailSeat,2*(r+4+.08))&&near(p.railWall,4-d.radialClearance),"bearing seat and wall");
    ck(p.carriage==10&&p.screw==7,"moving coordinate indices");
    std::vector<int> counts(p.definitions.size());int moving=0,rotary=0,slide=0;
    for(std::size_t i=0;i<p.bodies.size();++i){const auto& b=p.bodies[i];ck(b.definition<p.definitions.size(),"definition index");ck(i==0||b.parent<i,"parent order");++counts[b.definition];moving+=b.slides;rotary+=b.joint==Joint::Rotary;slide+=b.joint==Joint::Slide;ck(std::isfinite(b.at.x)&&std::isfinite(b.at.y)&&std::isfinite(b.at.z),"invalid placement");if(b.slides&&i!=p.carriage)ck(p.bodies[b.parent].slides,"moving child detached from slide");}
    ck(moving==(d.toolingPlaten?9:4)&&rotary==1&&slide==1,"moving group");
    ck(counts[1]==2&&counts[2]==2&&counts[3]==2&&counts[5]==2&&counts[7]==2&&counts[9]==4&&counts[10]==8&&counts[11]==4,"repeated part counts");
    for(const auto& def:p.definitions){ck(!def.ops.empty()&&!def.ops.front().cut&&std::isfinite(def.volume)&&def.volume>0,"invalid machining recipe or oracle");for(const auto& op:def.ops){ck(std::isfinite(op.a)&&std::isfinite(op.b)&&op.a>0&&op.b>0,"invalid tool dimensions");if(op.kind==Kind::Box)ck(op.c>0,"invalid box");}}
    const auto& car=p.bodies[p.carriage];ck(near(car.at.x-p.travel,23)&&near(car.at.x+p.travel+C,L-23),"ends have 3mm stop gap");
    for(std::size_t j:{std::size_t(3),std::size_t(4)}){ck(near(p.bodies[j].at.z,p.axisHeight)&&near(std::abs(p.bodies[j].at.y),half),"rail centre");ck(near(p.bodies[j+8].at.y,p.bodies[j].at.y)&&near(p.bodies[j+8].at.z,p.axisHeight),"guide sleeve coaxiality");}
    ck(near(p.bodies[7].at.z,p.axisHeight)&&near(p.bodies[13].at.z,p.axisHeight)&&near(p.bodies[13].at.y,0),"drive coaxiality");
    for(int k=0;k<4;++k){const auto i=14+4*k;const auto& b=p.bodies[i];const auto& top=p.bodies[i+1];const auto& lower=p.bodies[i+2];const auto& nut=p.bodies[i+3];ck(near(b.at.x,top.at.x)&&near(b.at.y,top.at.y)&&near(b.at.x,lower.at.x)&&near(b.at.y,lower.at.y)&&near(b.at.x,nut.at.x)&&near(b.at.y,nut.at.y),"bolt stack coaxiality");ck(near(b.at.z+p.definitions[9].ops[1].at.z,top.at.z+2)&&near(nut.at.z+6,lower.at.z),"fastener axial stack");ck(near(b.at.x,p.definitions[0].ops[k+1].at.x)&&near(b.at.y,p.definitions[0].ops[k+1].at.y),"plate drilling alignment");}
    if(d.toolingPlaten){ck(counts[12]==1&&counts[13]==4&&p.bodies[30].parent==p.carriage,"platen hierarchy");ck(p.definitions[12].ops.size()==18&&near(p.carriageTop,p.bodies[30].at.z+12),"counterbore / pilot recipe");for(int k=0;k<4;++k){const auto& b=p.bodies[31+k];const auto& hole=p.definitions[12].ops[1+2*k];const auto& blind=p.definitions[6].ops[4+k];ck(near(b.at.x,p.bodies[30].at.x+hole.at.x)&&near(b.at.y,hole.at.y)&&near(blind.at.x,hole.at.x)&&near(blind.at.y,hole.at.y),"tooling hole mating alignment");ck(b.parent==30&&near(b.at.z+12,p.bodies[30].at.z+7),"recessed bolt head seat");}}
    Duty a;a.screwRootDiameter=d.screwDiameter*.75;a.unsupportedLength=L;Sizing b;ck(size(d,a,&b),"valid sizing rejected");ck(near(b.screwRpm,300)&&near(b.driveTorqueNm,250*5/(2*std::numbers::pi*.35*1000)),"drive sizing oracle");ck(near(b.inputPowerW,b.driveTorqueNm*2*std::numbers::pi*b.screwRpm/60),"torque power identity");ck(b.eulerLoadN>0&&near(b.bucklingRatio,b.eulerLoadN/a.axialForceN)&&b.railDeflectionMm>0&&b.railBendingMPa>0,"mechanical estimate signs");
    Sizing b2;a.axialForceN*=2;a.railLoadN*=2;ck(size(d,a,&b2)&&near(b2.driveTorqueNm,2*b.driveTorqueNm)&&near(b2.inputPowerW,2*b.inputPowerW)&&near(b2.bucklingRatio,b.bucklingRatio/2)&&near(b2.railDeflectionMm,2*b.railDeflectionMm),"load scaling");
    a.unsupportedLength*=2;Sizing b3;ck(size(d,a,&b3)&&near(b3.eulerLoadN,b2.eulerLoadN/4),"Euler length scaling");
    Tolerances t;FitReview fit;ck(toleranceReview(d,t,&fit),"valid tolerance input rejected");
    ck(near(fit.minimumRunning,d.radialClearance-.0225)&&near(fit.maximumRunning,d.radialClearance+.0225)&&near(fit.minimumSeat,.0575),"bilateral radial tolerance arithmetic");
    ck(near(fit.effectiveGuideGap,fit.minimumRunning-.020-(C-2)*std::tan(.010*std::numbers::pi/180)),"guide alignment allowance");
    ck(near(fit.effectiveBoltGap,.3775)&&near(fit.minimumEndGap,2.8),"bolt / axial stop tolerance");
    t.guideCentreOffset=1;ck(toleranceReview(d,t,&fit)&&fit.risk&&fit.effectiveGuideGap<0,"unsafe tolerance stack not flagged");
    t={0,0,0,0,0,0,0};ck(toleranceReview(d,t,&fit)&&!fit.risk&&near(fit.effectiveGuideGap,d.radialClearance),"zero tolerance baseline");
}
}
int main(){try{
    verify({});Dimensions defaultFixture;defaultFixture.toolingPlaten=true;verify(defaultFixture);
    for(double L:{240.,600.})for(double w:{80.,160.})for(double r:{16.,28.})for(double c:{60.,160.})for(double s:{12.,16.})for(double gap:{.05,.25})for(bool fixture:{false,true})verify({L,w,r,c,s,gap,fixture});
    std::mt19937 rng(36);std::uniform_real_distribution<double> u(0,1);for(int i=0;i<600;++i)verify({240+360*u(rng),80+80*u(rng),16+12*u(rng),60+100*u(rng),12+4*u(rng),.05+.2*u(rng),i%2==0});
    Layout p;ck(make({},&p),"baseline");const auto count=p.bodies.size();std::string reason;const auto nan=std::numeric_limits<double>::quiet_NaN();
    for(auto d:{Dimensions{239},Dimensions{601},Dimensions{360,79},Dimensions{360,100,29},Dimensions{360,100,20,161},Dimensions{360,100,20,100,17},Dimensions{360,100,20,100,16,.049},Dimensions{nan}})ck(!make(d,&p,&reason)&&!reason.empty()&&p.bodies.size()==count,"invalid layout modified output");
    ck(!make({},nullptr),"null layout output accepted");Sizing b;ck(size({}, {}, &b),"baseline sizing");const auto rpm=b.screwRpm;
    for(int k=0;k<9;++k){Duty a;switch(k){case 0:a.axialForceN=0;break;case 1:a.speedMmS=nan;break;case 2:a.leadMm=0;break;case 3:a.efficiency=0;break;case 4:a.steelE=-1;break;case 5:a.screwRootDiameter=17;break;case 6:a.unsupportedLength=0;break;case 7:a.effectiveLengthFactor=0;break;case 8:a.railLoadN=nan;break;}ck(!size({},a,&b,&reason)&&b.screwRpm==rpm&&!reason.empty(),"invalid sizing modified output");}
    ck(!size({}, {},nullptr),"null sizing output accepted");
    FitReview f;ck(toleranceReview({}, {},&f),"default tolerance worksheet");const double fitValue=f.effectiveGuideGap;
    for(int k=0;k<7;++k){Tolerances t;switch(k){case 0:t.boreDiameterPlusMinus=-1;break;case 1:t.shaftDiameterPlusMinus=nan;break;case 2:t.guideCentreOffset=3;break;case 3:t.guideAngleDegrees=2;break;case 4:t.driveCentreOffset=nan;break;case 5:t.boltCentreOffset=-1;break;case 6:t.axialStopStack=11;break;}ck(!toleranceReview({},t,&f,&reason)&&f.effectiveGuideGap==fitValue,"invalid tolerance changed output");}
    ck(!toleranceReview({}, {},nullptr),"null tolerance output accepted");std::cout<<"Industrial linear stage: "<<checks<<" assertions passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
