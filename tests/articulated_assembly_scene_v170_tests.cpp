#include "core/SceneDocument.h"
#include "core/RobotArmLayout34.h"
#include "core/IndustrialShaftLayout35.h"
#include "core/IndustrialLinearStage36.h"
#include "core/CartesianMachine37.h"
#include "core/IndustrialRobot38.h"
#include "core/BridgeGantry40.h"
#include "core/IndustrialDesign41.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
int checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
void robotArm34(){
    cad::SceneDocument d;QString error,report;QStringList scope;
    check(!d.createRobotArm34({180,150,36,24,12},&error)&&d.parts().isEmpty()&&!d.canUndo(),"invalid starter changed empty document");
    check(d.createRobotArm34({},&error)&&d.parts().size()==8,"create robotic arm");
    QStringList ids;for(const auto& p:d.parts())ids<<p.id;
    check(d.find(ids[6])->componentDefinitionId==d.find(ids[7])->componentDefinitionId,"jaws do not share definition");
    check(d.find(ids[6])->occurrenceId!=d.find(ids[7])->occurrenceId,"jaw occurrence identity collision");
    check(d.assemblyPoseScope34(ids[7],&scope,&error)&&scope.size()==6,"branch scope not resolved");
    check(!d.createRobotArm34({},&error)&&d.parts().size()==8,"nonempty template overwrite");
    check(d.undo()&&d.parts().isEmpty()&&!d.canUndo(),"starter not one undo");
    check(d.redo()&&d.parts().size()==8&&d.find(ids[7]),"starter redo failed");
    QMap<QString,double> targets;for(const auto& id:scope)targets.insert(id,d.find(id)->jointMotionKeyframes[1].value);
    const auto revision=d.documentRevisionSerial();const auto token=d.find(ids[7])->geometryToken;
    QMap<QString,double> sampled;check(d.sampleAssemblyTracks34(ids[7],1,&sampled,&error)&&sampled.size()==6&&sampled.value(ids[2])==15,"scoped saved track sample");
    const auto priorSample=sampled;check(!d.sampleAssemblyTracks34(ids[0],5,&sampled,&error)&&sampled==priorSample,"motion extrapolation accepted");
    check(d.documentRevisionSerial()==revision,"sampling mutated scene");
    check(d.reviewAssemblyPose34(ids[0],targets,false,&report,&error)&&d.documentRevisionSerial()==revision&&d.find(ids[7])->geometryToken==token,"preview modified scene");
    auto bad=targets;bad[ids[2]]=9999;const auto oldReport=report;
    check(!d.reviewAssemblyPose34(ids[0],bad,true,&report,&error)&&report==oldReport&&d.documentRevisionSerial()==revision,"invalid commit modified scene or report");
    check(d.reviewAssemblyPose34(ids[0],targets,true,&report,&error),"commit pose");
    cad::robot34::Layout plan;check(cad::robot34::make({},&plan),"reference plan");
    for(std::size_t i=0;i<plan.bodies.size();++i){const auto* p=d.find(ids[static_cast<qsizetype>(i)]);const auto& q=plan.replay.samples[2].world.at(plan.bodies[i].id).t;
        check(std::hypot(p->placementX-q.x,p->placementY-q.y,p->placementZ-q.z)<1e-6,"native pose differs from reference FK");}
    check(d.undo()&&d.documentRevisionSerial()==revision&&d.find(ids[7])->geometryToken==token,"pose undo failed");
    check(d.redo()&&d.find(ids[2])->jointAngleDegrees==30,"pose redo failed");
    QTemporaryDir dir;check(dir.isValid(),"robot temp dir");const auto path=dir.path()+"/robot.cadscene";
    check(d.saveAs(path,&error),"robot save");cad::SceneDocument reloaded;check(reloaded.load(path,&error)&&reloaded.parts().size()==8,"robot reopen");
    check(reloaded.find(ids[7])->jointMotionKeyframes.size()==3&&reloaded.find(ids[2])->jointAngleDegrees==30,"robot track/pose persistence");
    check(reloaded.evaluateAssemblyMotionStudy(4,&error)&&reloaded.find(ids[2])->jointAngleDegrees==0,"robot motion home failed");
    const auto bom=reloaded.billOfMaterials(&error);bool jaw=false;for(const auto& row:bom)if(row.partNumber=="RA-007"&&row.quantity==2)jaw=true;
    check(jaw,"shared jaw BOM grouping failed");
}
void industrialShaft35(){
    cad::SceneDocument d;QString error,report;QStringList scope;
    check(d.addPrimitive(cad::Primitive::Box,{5,5,5},&error),"create existing reference part");
    const auto existing=d.parts().first().id;const auto token=d.find(existing)->geometryToken;
    const auto revision=d.documentRevisionSerial();
    check(!d.createIndustrialShaft35({20,40,.1,.05,4},"Support A",200,50,0,&report,&error)&&d.parts().size()==1&&d.documentRevisionSerial()==revision,"invalid industrial module mutated document");
    check(d.createIndustrialShaft35({},"Support A",200,50,0,&report,&error)&&d.parts().size()==24,"insert industrial module");
    check(d.find(existing)->geometryToken==token,"existing geometry changed");
    QStringList ids;for(qsizetype i=1;i<d.parts().size();++i)ids<<d.parts()[i].id;
    for(const auto& id:ids){cad::BodyDiagnostics g;check(d.diagnoseBody(id,&g,&error)&&g.valid&&g.solids==1&&g.volume>0,"invalid industrial part");}
    check(d.find(ids[2])->componentDefinitionId==d.find(ids[3])->componentDefinitionId&&d.find(ids[3])->placementRollDegrees==180,"shared flipped bushing");
    check(d.find(ids[7])->componentDefinitionId==d.find(ids[11])->componentDefinitionId,"bolt definition not shared");
    check(d.find(ids[4])->assemblyJointParentBodyId==ids[1]&&d.find(ids[5])->assemblyJointParentBodyId==ids[4]&&d.find(ids[6])->assemblyJointParentBodyId==ids[4],"rotor hierarchy");
    check(d.assemblyPoseScope34(ids[8],&scope,&error)&&scope==QStringList{ids[4]},"scoped industrial joint");
    const auto inserted=d.documentRevisionSerial();
    check(!d.createIndustrialShaft35({},"support a",400,50,0,&report,&error)&&d.documentRevisionSerial()==inserted,"duplicate module not rejected");
    check(d.undo()&&d.parts().size()==1&&d.find(existing)->geometryToken==token,"industrial insertion not one undo");
    check(d.redo()&&d.parts().size()==24&&d.find(ids[4]),"industrial insertion redo");
    QMap<QString,double> targets;check(d.sampleAssemblyTracks34(ids[4],2,&targets,&error)&&targets.value(ids[4])==90,"industrial sample");
    check(d.reviewAssemblyPose34(ids[4],targets,false,&report,&error)&&d.find(ids[4])->jointAngleDegrees==0,"industrial preview mutated scene");
    const double x=d.find(ids[6])->placementX,y=d.find(ids[6])->placementY;
    check(d.reviewAssemblyPose34(ids[4],targets,true,&report,&error),"industrial pose commit");
    check(std::abs(d.find(ids[6])->placementX-200)<1e-7&&std::abs(d.find(ids[6])->placementY-(50+x-200))<1e-7&&std::abs(y-50)<1e-7,"pin did not follow shaft");
    check(d.find(existing)->geometryToken==token,"pose modified unrelated body");
    cad::InterferenceResult intersection;check(d.measureInterference(ids[4],ids[2],&intersection,&error)&&intersection.volume<1e-4,"shaft and bushing overlap at rotated pose");
    check(d.undo()&&d.find(ids[4])->jointAngleDegrees==0,"industrial pose undo");
    const auto bom=d.billOfMaterials(ids,&error);bool washers=false,bush=false,bolts=false,nuts=false;
    for(const auto& row:bom){if(row.partNumber=="SM-WASHER"&&row.quantity==8)washers=true;if(row.partNumber=="SM-BUSH"&&row.quantity==2)bush=true;if(row.partNumber=="SM-BOLT"&&row.quantity==4)bolts=true;if(row.partNumber=="SM-NUT"&&row.quantity==4)nuts=true;}
    check(washers&&bush&&bolts&&nuts,"industrial BOM grouping");
    QTemporaryDir dir;check(dir.isValid(),"industrial temp dir");const auto path=dir.path()+"/shaft-module.cadscene";
    check(d.saveAs(path,&error),"industrial module save");cad::SceneDocument loaded;check(loaded.load(path,&error)&&loaded.parts().size()==24,"industrial module reload");
    check(loaded.find(ids[2])->componentDefinitionId==loaded.find(ids[3])->componentDefinitionId&&loaded.find(ids[4])->jointMotionKeyframes.size()==3,"industrial metadata persistence");
}
void industrialLinearStage36(){
    using namespace cad;SceneDocument d;QString error,report;stage36::Dimensions config;config.toolingPlaten=true;
    check(d.addPrimitive(Primitive::Box,{5,5,5},&error),"create existing reference box");
    const auto unrelated=d.parts().first().id,unrelatedToken=d.find(unrelated)->geometryToken;const auto initial=d.documentRevisionSerial();
    check(!d.createIndustrialLinearStage36(config,"Axis A",0,0,0,&report,&error)&&d.parts().size()==1&&d.documentRevisionSerial()==initial,"stage insertion failed to reject existing-scene overlap");
    check(d.createIndustrialLinearStage36(config,"Axis A",1000,0,0,&report,&error)&&d.parts().size()==36,"stage creation");
    QStringList ids;for(qsizetype i=1;i<d.parts().size();++i)ids<<d.parts()[i].id;
    for(const auto& id:ids){BodyDiagnostics g;check(d.diagnoseBody(id,&g,&error)&&g.valid&&g.solids==1&&g.volume>0,"invalid stage geometry");}
    check(d.find(ids[3])->componentDefinitionId==d.find(ids[4])->componentDefinitionId&&d.find(ids[31])->componentDefinitionId==d.find(ids[34])->componentDefinitionId,"stage reusable definitions");
    check(d.find(ids[30])->assemblyJointParentBodyId==ids[10]&&d.find(ids[31])->assemblyJointParentBodyId==ids[30],"tooling assembly tree");
    check(d.undo()&&d.parts().size()==1&&d.find(unrelated)->geometryToken==unrelatedToken,"stage insertion undo");
    check(d.redo()&&d.parts().size()==36&&d.find(ids[30]),"stage insertion redo");
    stage36::RecipeInfo saved;check(d.industrialLinearStageRecipe36(ids[31],&saved,&error)&&saved.dimensions.toolingPlaten&&saved.dimensions.length==360&&saved.revision=="A","generated stage receipt");
    QStringList scope;check(d.assemblyPoseScope34(ids[31],&scope,&error)&&scope.size()==2&&scope.contains(ids[7])&&scope.contains(ids[10]),"stage joint scope");
    const auto bom=d.billOfMaterials(ids,&error);int quantity=0;for(const auto& row:bom)quantity+=row.quantity;check(bom.size()==14&&quantity==35,"stage BOM grouping");
    check(d.setDrawingSheetSettings(ids[0],DrawingSheetSettings{},&error)&&d.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Current,"stage source drawing setup");
    QTemporaryDir dir;check(dir.isValid(),"stage temp dir");const auto path=dir.path()+"/linear-stage.cadscene";
    check(d.saveAs(path,&error),"stage save");SceneDocument reloaded;check(reloaded.load(path,&error)&&reloaded.parts().size()==36,"stage reopen");
    check(reloaded.industrialLinearStageRecipe36(ids[30],&saved,&error)&&saved.dimensions.length==360,"stage recipe persisted on reopen");
    const auto priorRevision=reloaded.documentRevisionSerial();const auto oldToken=reloaded.find(ids[10])->geometryToken,oldOccurrence=reloaded.find(ids[10])->occurrenceId,oldDefinition=reloaded.find(ids[10])->componentDefinitionId;
    stage36::Dimensions changed=config;changed.length=420;changed.railDiameter=24;changed.carriageLength=120;
    auto wrongInventory=changed;wrongInventory.toolingPlaten=false;
    check(!reloaded.reviseIndustrialLinearStage36(ids[0],wrongInventory,"B",false,&report,&error)&&reloaded.documentRevisionSerial()==priorRevision,"inventory-changing revision must reject");
    check(reloaded.reviseIndustrialLinearStage36(ids[0],changed,"B",false,&report,&error)&&reloaded.documentRevisionSerial()==priorRevision&&reloaded.find(ids[10])->geometryToken==oldToken,"read-only stage revision preview");
    check(reloaded.reviseIndustrialLinearStage36(ids[0],changed,"B",true,&report,&error)&&reloaded.parts().size()==36,"stage revision commit");
    check(reloaded.find(ids[10])->occurrenceId==oldOccurrence&&reloaded.find(ids[10])->componentDefinitionId==oldDefinition&&reloaded.find(ids[10])->geometryToken!=oldToken,"stage revision stable identities and new geometry token");
    check(reloaded.find(ids[10])->jointMaximumMm==127&&reloaded.find(ids[10])->revision=="B"&&reloaded.find(unrelated)->geometryToken==unrelatedToken,"stage interfaces and unrelated part");
    check(reloaded.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Stale,"drawing not marked stale after geometry revision");
    check(reloaded.industrialLinearStageRecipe36(ids[0],&saved,&error)&&saved.revision=="B"&&saved.dimensions.railDiameter==24,"revised recipe bound");
    check(reloaded.undo()&&reloaded.find(ids[10])->geometryToken==oldToken&&reloaded.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Current,"stage revision undo");
    check(reloaded.redo()&&reloaded.find(ids[10])->jointMaximumMm==127,"stage revision redo");
    QMap<QString,double> targets;check(reloaded.sampleAssemblyTracks34(ids[31],2,&targets,&error)&&targets.value(ids[10])==127&&targets.value(ids[7])==90,"stage motion track sample");
    bool overlap=true;const auto beforeMove=reloaded.documentRevisionSerial();const auto toolingX=reloaded.find(ids[30])->placementX;
    check(reloaded.reviewAssemblyPoseChecked36(ids[30],targets,false,&report,&overlap,&error,3)&&!overlap&&reloaded.documentRevisionSerial()==beforeMove,"checked stage preview");
    check(reloaded.reviewAssemblyPoseChecked36(ids[30],targets,true,&report,&overlap,&error,3)&&!overlap&&std::abs(reloaded.find(ids[30])->placementX-toolingX-127)<1e-8,"checked stage commit moves tooling");
    check(!reloaded.industrialLinearStageRecipe36(ids[31],&saved,&error),"pose-modified stage recipe must reject destructive regeneration");
    check(reloaded.undo()&&reloaded.industrialLinearStageRecipe36(ids[0],&saved,&error)&&saved.revision=="B","undo restores valid revision receipt");
    check(reloaded.insertComponentOccurrence(ids[3],3000,0,0,&error)&&!reloaded.industrialLinearStageRecipe36(ids[0],&saved,&error),"external shared definition must prevent regeneration");
    check(reloaded.undo()&&reloaded.industrialLinearStageRecipe36(ids[0],&saved,&error),"removing external instance restores eligibility");
    check(reloaded.saveAs(dir.path()+"/stage-revised.cadscene",&error),"save revised stage");SceneDocument final;check(final.load(dir.path()+"/stage-revised.cadscene",&error)&&final.industrialLinearStageRecipe36(ids[31],&saved,&error)&&saved.revision=="B","revised recipe save/reopen");
}
void cartesianMachine37(){
    using namespace cad;SceneDocument d;QString error,report,label,revision;cartesian37::Dimensions config;
    check(!d.createCartesianMachine37({200,180,160,100,.1},"Bad",&report,&error)&&d.parts().isEmpty()&&!d.canUndo(),"bad Cartesian dimensions mutated scene");
    check(d.createCartesianMachine37(config,"Machine A",&report,&error)&&d.parts().size()==33,"Cartesian creation");
    QStringList ids,scope;for(const auto& p:d.parts()){ids<<p.id;BodyDiagnostics info;check(d.diagnoseBody(p.id,&info,&error)&&info.valid&&info.solids==1,"Cartesian invalid solid");}
    check(d.assemblyPoseScope34(ids.last(),&scope,&error)&&scope.size()==3,"Cartesian scope");
    int quantity=0;const auto bom=d.billOfMaterials(ids,&error);for(const auto& row:bom)quantity+=row.quantity;check(bom.size()==24&&quantity==33,"Cartesian grouped BOM");
    check(d.cartesianMachineRecipe37(ids.last(),&config,&label,&revision,&error)&&revision=="A","Cartesian receipt");
    check(d.undo()&&d.parts().isEmpty()&&d.redo()&&d.parts().size()==33,"Cartesian atomic creation undo redo");
    QTemporaryDir temp;check(temp.isValid(),"Cartesian temp");check(d.saveAs(temp.path()+"/machine.cadscene",&error),"Cartesian save");SceneDocument loaded;check(loaded.load(temp.path()+"/machine.cadscene",&error)&&loaded.cartesianMachineRecipe37(ids.last(),&config,&label,&revision,&error),"Cartesian save/reopen receipt");
    check(loaded.setDrawingSheetSettings(ids[0],DrawingSheetSettings{},&error),"Cartesian drawing setup");const auto oldToken=loaded.find(ids[0])->geometryToken;const auto serial=loaded.documentRevisionSerial();config.x=420;
    check(loaded.reviseCartesianMachine37(ids.last(),config,"B",false,&report,&error)&&loaded.documentRevisionSerial()==serial&&loaded.find(ids[0])->geometryToken==oldToken,"Cartesian nonmutating preview");
    check(loaded.reviseCartesianMachine37(ids.last(),config,"B",true,&report,&error)&&loaded.find(ids[0])->geometryToken!=oldToken&&loaded.find(ids.last())->occurrenceId==d.find(ids.last())->occurrenceId,"Cartesian identity-preserving revision");
    check(loaded.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Stale,"Cartesian stale drawing");
    QMap<QString,double> q;check(loaded.sampleAssemblyTracks34(ids.last(),2,&q,&error)&&q.size()==3,"Cartesian track");const auto before=*loaded.find(ids.last());bool overlap=true;
    check(loaded.reviewAssemblyPoseChecked36(ids.last(),q,true,&report,&overlap,&error,3)&&!overlap,"Cartesian checked pose");const auto* after=loaded.find(ids.last());check(std::abs(after->placementX-before.placementX-155)<1e-7&&std::abs(after->placementY-before.placementY-95)<1e-7&&std::abs(after->placementZ-before.placementZ-65)<1e-7,"Cartesian nested translation");
    check(!loaded.cartesianMachineRecipe37(ids.last(),&config,&label,&revision,&error)&&loaded.undo()&&loaded.cartesianMachineRecipe37(ids.last(),&config,&label,&revision,&error)&&revision=="B","Cartesian edited pose guard and undo");
}
void industrialRobot38(){
    using namespace cad;SceneDocument d;QString error,report,label,revision;robot38::Dimensions config;
    check(!d.createIndustrialRobot38({119,180,.1},"Bad",&report,&error)&&d.parts().isEmpty()&&!d.canUndo(),"invalid robot atomic rejection");
    check(d.createIndustrialRobot38(config,"Robot A",&report,&error)&&d.parts().size()==25,"industrial robot creation");
    QStringList ids,scope;for(const auto& p:d.parts()){ids<<p.id;BodyDiagnostics info;check(d.diagnoseBody(p.id,&info,&error)&&info.valid&&info.solids==1,"robot invalid solid");}
    check(d.assemblyPoseScope34(ids.last(),&scope,&error)&&scope.size()==6,"six robot rotary joints");
    int quantity=0;const auto bom=d.billOfMaterials(ids,&error);for(const auto& row:bom)quantity+=row.quantity;check(bom.size()==16&&quantity==25,"robot grouped BOM");
    check(d.industrialRobotRecipe38(ids.last(),&config,&label,&revision,&error)&&revision=="A","robot receipt");
    check(d.undo()&&d.parts().isEmpty()&&d.redo()&&d.parts().size()==25,"robot atomic creation undo redo");
    QTemporaryDir temp;check(temp.isValid(),"robot temp");check(d.saveAs(temp.path()+"/robot.cadscene",&error),"robot save");SceneDocument loaded;check(loaded.load(temp.path()+"/robot.cadscene",&error)&&loaded.industrialRobotRecipe38(ids.last(),&config,&label,&revision,&error),"robot save reopen receipt");
    check(loaded.setDrawingSheetSettings(ids[0],DrawingSheetSettings{},&error),"robot drawing setup");const auto token=loaded.find(ids[0])->geometryToken;const auto serial=loaded.documentRevisionSerial();config.upper=240;
    check(loaded.reviseIndustrialRobot38(ids.last(),config,"B",false,&report,&error)&&loaded.documentRevisionSerial()==serial&&loaded.find(ids[0])->geometryToken==token,"robot revision preview nonmutating");
    check(loaded.reviseIndustrialRobot38(ids.last(),config,"B",true,&report,&error)&&loaded.find(ids[0])->geometryToken!=token&&loaded.find(ids.last())->occurrenceId==d.find(ids.last())->occurrenceId,"robot revision identity preservation");
    check(loaded.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Stale,"robot stale drawing detection");
    robot38::Layout plan;check(robot38::make(config,&plan),"robot portable plan");robot38::State home;check(robot38::state(plan,{},&home),"robot home target");bool overlap=true;
    const auto rev=loaded.documentRevisionSerial();check(loaded.planIndustrialRobotTarget38(ids.last(),home.tool.x,home.tool.y,home.tool.z,false,&report,&overlap,&error)&&!overlap&&loaded.documentRevisionSerial()==rev,"robot target preview");
    check(!loaded.planIndustrialRobotTarget38(ids.last(),4000,0,0,true,&report,&overlap,&error)&&loaded.documentRevisionSerial()==rev,"robot unreachable blocked atomically");
    const QVector<double> poseSeed{0,0,0,0,0,10};
    check(loaded.planIndustrialRobotPose39(ids.last(),home.tool.x,home.tool.y,home.tool.z,10,0,0,poseSeed,false,&report,&overlap,&error)&&!overlap&&loaded.documentRevisionSerial()==rev,"full TCP pose detached review");
    check(loaded.planIndustrialRobotPose39(ids.last(),home.tool.x,home.tool.y,home.tool.z,10,0,0,poseSeed,true,&report,&overlap,&error)&&!overlap,"full TCP pose commit");
    check(std::abs(loaded.find(ids[static_cast<qsizetype>(plan.rotor[5])])->jointAngleDegrees-10)<1e-8,"full TCP pose rotary coordinate");
    check(loaded.undo()&&loaded.documentRevisionSerial()==rev,"full TCP pose one-step undo");
    QJsonObject worksheet;check(loaded.industrialRobotWorksheet38(ids.last(),{0,10,-10,10,-10,10},2700,7850,2,&worksheet,&error)&&worksheet.value("components").toArray().size()==25&&worksheet.value("joints").toArray().size()==6&&worksheet.value("revision").toString()=="B"&&loaded.documentRevisionSerial()==rev,"robot read-only worksheet");
    QMap<QString,double> q;check(loaded.sampleAssemblyTracks34(ids.last(),6,&q,&error)&&q.size()==6,"robot track");robot38::State expected;check(robot38::state(plan,{0,10,-10,10,-10,10},&expected),"robot FK reference");
    check(loaded.reviewAssemblyPoseChecked36(ids.last(),q,true,&report,&overlap,&error,3)&&!overlap,"robot checked pose");
    const auto* p=loaded.find(ids.last());check(std::abs(p->placementX-expected.poses.back().t.x)<1e-6&&std::abs(p->placementY-expected.poses.back().t.y)<1e-6&&std::abs(p->placementZ-expected.poses.back().t.z)<1e-6,"native robot FK agreement");
    check(!loaded.industrialRobotRecipe38(ids.last(),&config,&label,&revision,&error)&&loaded.undo()&&loaded.industrialRobotRecipe38(ids.last(),&config,&label,&revision,&error)&&revision=="B","robot changed-pose guard and undo");
}
void sampledAssemblyInterference36(){
    using namespace cad;SceneDocument d;QString error,report;QStringList ids;
    for(int i=0;i<3;++i){check(d.addPrimitive(Primitive::Box,{5,5,5},&error),"sampled collision box");const auto id=d.parts().last().id;ids<<id;
        if(i<2)check(d.makeComponent(id,QStringLiteral("Interference component %1").arg(i),&error),"sampled collision component");
        if(i)check(d.translate(id,10*i,0,0,&error),"sampled collision placement");}
    check(d.addPrismaticJoint(ids[0],ids[1],1,0,0,-1,20,&error),"sampled collision prismatic");
    const QMap<QString,double> target{{ids[1],20}};bool overlap=true;const auto revision=d.documentRevisionSerial();
    check(d.reviewAssemblyPoseChecked36(ids[1],target,false,&report,&overlap,&error,1)&&!overlap,"clear target pose");
    check(d.reviewAssemblyPoseChecked36(ids[1],target,false,&report,&overlap,&error,3)&&overlap&&report.contains("Sample 2/3"),"intermediate collision must be detected");
    QString untouched="sentinel";bool sentinel=false;
    check(!d.reviewAssemblyPoseChecked36(ids[1],target,true,&untouched,&sentinel,&error,3)&&untouched=="sentinel"&&!sentinel&&d.documentRevisionSerial()==revision&&d.find(ids[1])->jointTranslationMm==0,"blocked sampled commit mutated state or outputs");
    check(d.reviewAssemblyPoseChecked36(ids[1],target,true,&report,&overlap,&error,1)&&!overlap&&d.find(ids[1])->jointTranslationMm==20,"clear target commit");
    check(d.undo()&&d.find(ids[1])->jointTranslationMm==0,"checked pose undo");
}

void wholeTreePlacement36(){
    using namespace cad;SceneDocument d;QString error,report,root;QStringList ids,scope;
    for(int i=0;i<3;++i){check(d.addPrimitive(Primitive::Box,{5,5,5},&error),"placement box");const auto id=d.parts().last().id;ids<<id;
        check(d.makeComponent(id,QStringLiteral("Placement body %1").arg(i),&error),"placement component");}
    check(d.translate(ids[1],10,0,0,&error)&&d.translate(ids[2],50,0,0,&error),"placement setup");
    check(d.addPrismaticJoint(ids[0],ids[1],1,0,0,-2,20,&error),"placement slide");
    check(d.assemblyPlacementScope36(ids[1],&root,&scope,&error)&&root==ids[0]&&scope.size()==2,"placement root scope");
    const auto before=d.documentRevisionSerial();const auto token=d.find(ids[1])->geometryToken;bool overlap=false;
    check(d.placeAssemblyChecked36(ids[1],50,0,0,0,ids[2],false,&report,&overlap,&error)&&overlap,"placement overlap preview");
    check(!d.placeAssemblyChecked36(ids[1],50,0,0,0,ids[2],true,&report,&overlap,&error)&&d.documentRevisionSerial()==before&&d.find(ids[1])->geometryToken==token,"placement overlap commit must reject");
    check(d.placeAssemblyChecked36(ids[1],50,0,5,90,ids[2],false,&report,&overlap,&error)&&!overlap&&d.documentRevisionSerial()==before,"placement clear preview");
    check(d.placeAssemblyChecked36(ids[1],50,0,5,90,ids[2],true,&report,&overlap,&error)&&!overlap,"placement rigid attach");
    const auto* c=d.find(ids[1]);check(c&&std::abs(c->placementX-50)<1e-8&&std::abs(c->placementY-10)<1e-8&&std::abs(c->placementZ-5)<1e-8&&std::abs(c->jointAxisX)<1e-8&&std::abs(c->jointAxisY-1)<1e-8,"placement preserved child pose and transformed axis");
    check(d.find(ids[0])->assemblyJointParentBodyId==ids[2]&&d.find(ids[0])->assemblyJointType=="Rigid","attachment persisted");
    check(d.undo()&&d.find(ids[0])->assemblyJointParentBodyId.isEmpty()&&d.find(ids[1])->geometryToken==token,"whole placement one undo");
    check(d.redo()&&d.find(ids[0])->assemblyJointParentBodyId==ids[2],"placement redo");
    check(d.drivePrismaticJoint(ids[1],5,&error)&&std::abs(d.find(ids[1])->placementY-15)<1e-8,"placed slide still drives");
    check(d.translate(ids[2],10,0,0,&error)&&std::abs(d.find(ids[1])->placementX-60)<1e-8,"parent drives attached module");
    QTemporaryDir dir;check(dir.isValid(),"placement temp directory");const auto path=dir.path()+"/placed.cadscene";
    check(d.saveAs(path,&error),"placed assembly save");SceneDocument loaded;
    check(loaded.load(path,&error)&&loaded.find(ids[0])->assemblyJointParentBodyId==ids[2]&&std::abs(loaded.find(ids[1])->jointAxisY-1)<1e-8,"placed assembly reopen");
}
void bridgeGantry40(){
    using namespace cad;SceneDocument d;QString error,report,label,revision,rows;bridge40::Dimensions config;
    check(!d.createBridgeGantry40({600,400,200,200,40,20},"Bad",&report,&error)&&d.parts().isEmpty()&&!d.canUndo(),"bad bridge mutated scene");
    check(d.createBridgeGantry40(config,"Bridge A",&report,&error)&&d.parts().size()==14,"bridge creation");
    QStringList ids,scope;for(const auto& p:d.parts()){ids<<p.id;BodyDiagnostics info;check(d.diagnoseBody(p.id,&info,&error)&&info.valid&&info.solids==1,"bridge solid validity");}
    check(d.assemblyPoseScope34(ids.last(),&scope,&error)&&scope.size()==3,"bridge joint count");int qty=0;auto bom=d.billOfMaterials(ids,&error);for(auto row:bom)qty+=row.quantity;check(bom.size()==9&&qty==14,"bridge BOM");
    check(d.bridgeStockDemand40(ids.last(),"STEEL",&rows,&error)&&rows.split('\n').size()==9&&rows.contains("1200.000"),"geometry-derived RHS demand");
    check(d.undo()&&d.parts().isEmpty()&&d.redo()&&d.parts().size()==14,"bridge atomic creation");
    QTemporaryDir dir;check(dir.isValid(),"bridge temp directory");check(d.saveAs(dir.path()+"/bridge.cadscene",&error),"bridge save");SceneDocument loaded;check(loaded.load(dir.path()+"/bridge.cadscene",&error)&&loaded.bridgeGantryRecipe40(ids.last(),&config,&label,&revision,&error)&&revision=="A","bridge receipt reopen");
    check(loaded.setDrawingSheetSettings(ids[0],DrawingSheetSettings{},&error),"bridge drawing settings");const auto token=loaded.find(ids[0])->geometryToken;const auto serial=loaded.documentRevisionSerial();config.length=1400;
    check(loaded.reviseBridgeGantry40(ids.last(),config,"B",false,&report,&error)&&loaded.documentRevisionSerial()==serial&&loaded.find(ids[0])->geometryToken==token,"bridge preview nonmutating");
    check(loaded.reviseBridgeGantry40(ids.last(),config,"B",true,&report,&error)&&loaded.find(ids[0])->geometryToken!=token&&loaded.find(ids.last())->occurrenceId==d.find(ids.last())->occurrenceId,"bridge revision identity");
    check(loaded.drawingSheetSourceStatus(ids[0]).state==DrawingSourceState::Stale,"bridge drawing stale");check(loaded.bridgeStockDemand40(ids.last(),"STEEL",&rows,&error)&&rows.contains("1400.000")&&!rows.contains("1200.000"),"revised measured cut demand");
    QMap<QString,double> target;check(loaded.sampleAssemblyTracks34(ids.last(),2,&target,&error)&&target.size()==3,"bridge tracks");bool overlap=true;const auto before=*loaded.find(ids.last());
    check(loaded.reviewAssemblyPoseChecked36(ids.last(),target,true,&report,&overlap,&error,3)&&!overlap,"bridge checked pose");const auto* after=loaded.find(ids.last());check(std::abs(after->placementX-before.placementX-630)<1e-7&&std::abs(after->placementY-before.placementY-360)<1e-7&&std::abs(after->placementZ-before.placementZ-120)<1e-7,"bridge nested pose translation");
    check(!loaded.bridgeStockDemand40(ids.last(),"STEEL",&rows,&error)&&loaded.undo()&&loaded.bridgeStockDemand40(ids.last(),"STEEL",&rows,&error),"stale pose guard and undo");
}
void structuralMembers41(){
    using namespace cad;SceneDocument d;QString issue,report,rows;const auto input=QString::fromStdString(industrial41::example());
    check(d.createFrameMembers41(input,false,&report,&issue)&&d.parts().isEmpty()&&!d.canUndo(),"frame detached preview");
    check(d.createFrameMembers41(input,true,&report,&issue)&&d.parts().size()==6,"frame creation");
    QStringList ids;for(const auto& p:d.parts()){ids<<p.id;BodyDiagnostics b;check(d.diagnoseBody(p.id,&b,&issue)&&b.valid&&b.solids==1&&b.volume>0,"frame valid solid");}
    for(const auto& p:d.parts())check(p.partNumber==QStringLiteral("FM41-")+p.name.toUpper(),"frame BOM code canonical before signing");
    check(d.frameStockDemand41(ids,&rows,&issue)&&rows.split('\n').size()==6&&rows.contains("1000.000")&&rows.contains("550.000")&&rows.contains("400.000"),"actual measured frame stock");
    const auto serial=d.documentRevisionSerial();const auto prior=report;check(!d.createFrameMembers41(input,true,&report,&issue)&&d.documentRevisionSerial()==serial&&d.parts().size()==6&&report==prior,"reject intersecting members atomically");
    check(d.undo()&&d.parts().isEmpty()&&d.redo()&&d.parts().size()==6,"frame single undo redo");
    QTemporaryDir dir;check(dir.isValid(),"frame temp dir");const auto path=dir.path()+"/frame.cadscene";check(d.saveAs(path,&issue),"frame save");SceneDocument reload;
    if(!reload.load(path,&issue))throw std::runtime_error("frame load: "+issue.toStdString());
    const QString expectedRows=rows;
    if(!reload.frameStockDemand41(ids,&rows,&issue))throw std::runtime_error("frame receipt reopen: "+issue.toStdString());
    check(rows==expectedRows,"frame cut demand identical after reopen");
    for(const auto& p:d.parts())check(reload.find(p.id)&&reload.find(p.id)->partNumber==p.partNumber&&reload.find(p.id)->frameMemberRecipe41==p.frameMemberRecipe41,"frame BOM and receipt unchanged on reopen");
    check(reload.translate(ids[0],0,0,10,&issue)&&!reload.frameStockDemand41(ids,&rows,&issue)&&reload.undo()&&reload.frameStockDemand41(ids,&rows,&issue),"reject transformed stock; undo restores receipt");
    check(reload.setMaterial(ids[0],"other",8000,&issue)&&!reload.frameStockDemand41(ids,&rows,&issue),"material mismatch rejected");
    // A legal 32-character member identifier previously produced a BOM code
    // too long for the loader. Verify both length and exact receipt round trip.
    SceneDocument longName;
    const QString longId="Abcdefghijklmnopqrstuvwxyz123456";
    check(longId.size()==32,"long member fixture length");
    check(longName.createFrameMembers41(longId+" RHS 0 0 0 500 0 0 50 50 3 0 S235 7850",true,&report,&issue),"long member create");
    const auto longPart=longName.parts().front();
    check(longPart.name==longId&&longPart.partNumber.size()==32&&longPart.partNumber==longPart.partNumber.toUpper(),"long BOM code canonical and bounded");
    const auto longPath=dir.path()+"/long-frame.cadscene";
    check(longName.saveAs(longPath,&issue),"long frame save");
    SceneDocument longReload;
    if(!longReload.load(longPath,&issue))throw std::runtime_error("long frame load: "+issue.toStdString());
    if(!longReload.frameStockDemand41(QStringList{longPart.id},&rows,&issue))throw std::runtime_error("long frame receipt: "+issue.toStdString());
    check(longReload.find(longPart.id)&&longReload.find(longPart.id)->partNumber==longPart.partNumber&&rows.contains("500.000"),"long member round trip");
    SceneDocument mixed;const QString paths="R RHS 0 0 0 100 200 300 50 35 3 20 S235 7850\nC CHS 500 0 0 600 200 300 40 40 3 -35 S235 7850\nB RECT 1000 0 0 1100 -200 300 70 30 0 90 S235 7850\nA L 1500 0 0 1500 0 400 60 45 4 45 S235 7850\nI I 2000 0 0 1900 200 -300 100 80 5 -90 S235 7850";check(mixed.createFrameMembers41(paths,true,&report,&issue)&&mixed.parts().size()==5,"all five arbitrary oriented sections");
    QStringList mids;for(const auto& p:mixed.parts())mids<<p.id;check(mixed.frameStockDemand41(mids,&rows,&issue)&&rows.contains("374.166")&&rows.contains("CHS-"),"oriented measured cut lengths");
}
void run(){
    structuralMembers41();
    wholeTreePlacement36();
    industrialLinearStage36();
    sampledAssemblyInterference36();
    cartesianMachine37();
    industrialRobot38();
    bridgeGantry40();
    robotArm34();
    industrialShaft35();
    cad::SceneDocument d;QString error;QStringList ids;
    for(int i=0;i<4;++i){
        check(d.addPrimitive(cad::Primitive::Box,{5,5,5},&error),"create box");
        const QString id=d.parts().last().id;
        check(d.makeComponent(id,QStringLiteral("Loop %1").arg(i),&error),"make independent occurrence");
        ids<<id;
    }
    using J=cad::SceneDocument::ArticulatedNetworkJoint;
    QVector<J> joints;
    const double pi=std::acos(-1.0);
    for(int i=0;i<4;++i){
        J j;j.parentBodyId=ids[i];j.childBodyId=ids[(i+1)%4];
        j.kind=cad::articulated::JointKind::Revolute;
        j.childAtZero.translation={10,0,0};
        j.axis={0,0,1};j.initial=i==0?pi/2:1.55;
        j.minimum=i==0?pi/2:0.8;j.maximum=i==0?pi/2:2.5;j.driven=i==0;
        joints.append(j);
    }
    QVector<double> coordinates;
    check(d.solveArticulatedAssemblyNetwork(ids[0],joints,&coordinates,&error),"scene articulated closure");
    check(coordinates.size()==4,"all joint coordinates returned");
    check(std::abs(d.find(ids[1])->placementY-10)<1e-4,"revolute placement applied");
    check(std::abs(d.find(ids[2])->placementX+10)<1e-4,"second placement applied");
    QTemporaryDir temp;check(temp.isValid(),"temporary dir");
    const auto path=temp.path()+"/articulated.cadscene";
    check(d.saveAs(path,&error),"save solved assembly");
    cad::SceneDocument opened;check(opened.load(path,&error),"reload assembly");
    check(std::abs(opened.find(ids[1])->placementY-10)<1e-4,"placement persisted");
    const double unchanged=d.find(ids[1])->placementY;
    const auto before=coordinates;
    auto wrong=joints;wrong[3].childAtZero.translation.x=60;
    check(!d.solveArticulatedAssemblyNetwork(ids[0],wrong,&coordinates,&error),"unreachable loop rejected");
    check(coordinates==before,"caller output unchanged on error");
    check(std::abs(d.find(ids[1])->placementY-unchanged)<1e-4,"scene unchanged on error");
    check(d.undo(),"single undo");
    check(std::abs(d.find(ids[1])->placementY)<1e-4,"undo returns all components");
    check(d.redo(),"redo");
    check(std::abs(d.find(ids[1])->placementY-10)<1e-4,"redo returns placements");
    // Live articulated definitions must be saved with their ORIGINAL pose
    // references, not with a delta that accumulates on every refresh.
    cad::SceneDocument live;
    check(live.addPrimitive(cad::Primitive::Box,{4,4,4},&error),"live fixed primitive");
    const QString fixed=live.parts().last().id;
    check(live.makeComponent(fixed,"Live fixed",&error),"live fixed occurrence");
    check(live.addPrimitive(cad::Primitive::Box,{3,3,3},&error),"live moving primitive");
    const QString moving=live.parts().last().id;
    check(live.makeComponent(moving,"Live moving",&error),"live moving occurrence");
    J saved;saved.parentBodyId=fixed;saved.childBodyId=moving;
    saved.kind=cad::articulated::JointKind::Fixed;
    saved.initial=0;saved.minimum=0;saved.maximum=0;saved.driven=true;
    check(live.setLiveArticulatedNetwork(fixed,{saved},&error),"save live articulated network");
    check(live.hasLiveArticulatedNetwork()&&live.liveArticulatedJointDefinitions().size()==1,
          "live articulated definitions missing");
    const auto originalToken=live.find(moving)->geometryToken;
    check(live.refreshLiveArticulatedNetwork(&error),"first no-op articulated refresh");
    check(live.find(moving)->geometryToken==originalToken,"no-op refresh changed geometry token");
    check(live.translate(fixed,7,3,0,&error),"move fixed live-articulated occurrence");
    check(live.refreshLiveArticulatedNetwork(&error),"refresh after fixed source edit");
    check(std::abs(live.find(moving)->placementX-7)<1e-4&&
          std::abs(live.find(moving)->placementY-3)<1e-4,
          "linked articulated occurrence failed to follow the fixed frame");
    const auto movedToken=live.find(moving)->geometryToken;
    check(live.refreshLiveArticulatedNetwork(&error),"repeat articulated refresh");
    check(live.find(moving)->geometryToken==movedToken,
          "repeat articulated refresh must not accumulate a transform");
    const QString liveFile=temp.path()+"/live-articulated.cadscene";
    check(live.saveAs(liveFile,&error),"save persistent articulated network");
    cad::SceneDocument loadedLive;
    check(loadedLive.load(liveFile,&error),"reopen persistent articulated network");
    check(loadedLive.hasLiveArticulatedNetwork()&&
          loadedLive.liveArticulatedFixedBodyId()==fixed,"saved articulated graph was lost");
    const auto loadedToken=loadedLive.find(moving)->geometryToken;
    check(loadedLive.refreshLiveArticulatedNetwork(&error),"reopened articulated refresh");
    check(loadedLive.find(moving)->geometryToken==loadedToken,"reopened refresh changed unchanged geometry");
    check(!loadedLive.erase(moving,&error),"deleting one articulated member should be rejected");
    check(loadedLive.removeLiveArticulatedNetwork(),"remove articulated definitions");
    check(loadedLive.undo()&&loadedLive.hasLiveArticulatedNetwork(),"undo did not restore articulated constraints");
    check(loadedLive.redo()&&!loadedLive.hasLiveArticulatedNetwork(),"redo did not remove articulated constraints");

    // Editable driven coordinates keep the original mechanism reference frames,
    // survive save/reopen, and commit atomically with geometry and undo history.
    cad::SceneDocument editable;
    check(editable.addPrimitive(cad::Primitive::Box,{4,4,4},&error),"editable fixed body");
    const QString driveBase=editable.parts().last().id;
    check(editable.makeComponent(driveBase,"Drive reference",&error),"editable fixed component");
    check(editable.addPrimitive(cad::Primitive::Box,{3,3,3},&error),"editable child body");
    const QString driveChild=editable.parts().last().id;
    check(editable.makeComponent(driveChild,"Drive child",&error),"editable moving component");
    J drive;drive.parentBodyId=driveBase;drive.childBodyId=driveChild;
    drive.kind=cad::articulated::JointKind::Revolute;
    drive.axis={0,0,1};drive.driven=true;
    drive.minimum=0;drive.maximum=0;drive.initial=0;
    check(editable.setLiveArticulatedNetwork(driveBase,{drive},&error),"create editable driven joint");
    const auto startPose=editable.find(driveChild)->geometryToken;
    const auto previousDrive=editable.liveArticulatedJointDefinitions()[0].initial;
    QString readOnlyReport="old report";
    check(editable.previewLiveArticulatedJointCoordinate(0,pi/2,&readOnlyReport,&error),
          "read-only driven revolute preview");
    check(readOnlyReport.contains("ARTICULATED POSE PREVIEW")&&
          readOnlyReport.contains("NOMINAL FIT"),"driven preview missing geometry results");
    check(editable.find(driveChild)->geometryToken==startPose&&
          editable.liveArticulatedJointDefinitions()[0].initial==previousDrive,
          "read-only articulated preview mutated document or joints");
    const auto successfulReport=readOnlyReport;
    check(!editable.previewLiveArticulatedJointCoordinate(0,10*pi,&readOnlyReport,&error),
          "out-of-range driven preview accepted");
    check(readOnlyReport==successfulReport&&editable.find(driveChild)->geometryToken==startPose,
          "rejected driven preview mutated geometry or caller report");
    check(!editable.previewLiveArticulatedJointCoordinate(0,pi/2,&readOnlyReport,&error,-1.0),
          "negative required-clearance preview accepted");
    check(readOnlyReport==successfulReport,"invalid clearance overwrote caller report");
    check(!editable.previewLiveArticulatedJointCoordinate(20,pi/2,&readOnlyReport,&error),
          "nonexistent articulated joint preview accepted");
    check(!editable.previewLiveArticulatedJointCoordinate(0,pi/2,nullptr,&error),
          "null preview report accepted");
    check(editable.updateLiveArticulatedJointCoordinate(0,pi/2,&error),"set driven angle");
    check(std::abs(editable.find(driveChild)->placementYawDegrees-90)<1e-4,
          "edited joint did not rotate moving component");
    const auto setPose=editable.find(driveChild)->geometryToken;
    check(editable.refreshLiveArticulatedNetwork(&error),"refresh edited driving coordinate");
    check(editable.find(driveChild)->geometryToken==setPose,
          "refresh reapplied same driven motion");
    check(!editable.updateLiveArticulatedJointCoordinate(0,10*pi,&error),
          "out-of-range driven angle accepted");
    check(editable.find(driveChild)->geometryToken==setPose&&
          std::abs(editable.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-8,
          "failed edit changed current mechanism");
    check(editable.undo(),"undo editable mechanism");
    check(editable.find(driveChild)->geometryToken==startPose&&
          std::abs(editable.liveArticulatedJointDefinitions()[0].initial)<1e-8,
          "undo did not restore both pose and saved driving coordinate");
    check(editable.redo(),"redo editable mechanism");
    check(editable.find(driveChild)->geometryToken==setPose&&
          std::abs(editable.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-8,
          "redo did not restore driving coordinate");
    const QString editFile=temp.path()+"/editable-driving.cadscene";
    check(editable.saveAs(editFile,&error),"save edited driven mechanism");
    cad::SceneDocument reloadedDrive;
    check(reloadedDrive.load(editFile,&error),"reload edited driven mechanism");
    check(std::abs(reloadedDrive.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-8,
          "edited drive angle missing after reload");
    check(reloadedDrive.updateLiveArticulatedJointCoordinate(0,0.0,&error),
          "edit reopened mechanism back to zero");
    check(std::abs(reloadedDrive.find(driveChild)->placementYawDegrees)<1e-4,
          "edited reopened mechanism accumulated stale rotation");

    // Preview a moving prismatic body against a fixed body, and prove the
    // nominal pairwise gap is computed from the proposed, not saved, pose.
    cad::SceneDocument slider;
    check(slider.addPrimitive(cad::Primitive::Box,{4,4,4},&error),"slider fixed box");
    const QString sliderFixed=slider.parts().last().id;
    check(slider.makeComponent(sliderFixed,"Slider fixed",&error),"slider fixed component");
    check(slider.addPrimitive(cad::Primitive::Box,{3,3,3},&error),"slider free box");
    const QString sliderChild=slider.parts().last().id;
    check(slider.makeComponent(sliderChild,"Slider child",&error),"slider child component");
    J slide;slide.parentBodyId=sliderFixed;slide.childBodyId=sliderChild;
    slide.kind=cad::articulated::JointKind::Prismatic;slide.axis={1,0,0};
    slide.driven=true;slide.initial=slide.minimum=slide.maximum=0;
    check(slider.setLiveArticulatedNetwork(sliderFixed,{slide},&error),"slider live joint");
    const QString originalSliderToken=slider.find(sliderChild)->geometryToken;
    QString slideReport;
    check(slider.previewLiveArticulatedJointCoordinate(0,20,&slideReport,&error,2.0),
          "prismatic clearance preview");
    check(slideReport.contains("0 interferences")&&slideReport.contains("Minimum separated pair gap"),
          "prismatic clearance preview missing true proposed gap");
    check(slider.find(sliderChild)->geometryToken==originalSliderToken&&
          std::abs(slider.liveArticulatedJointDefinitions()[0].initial)<1e-12,
          "prismatic preview changed saved pose or driving coordinate");
    check(slider.updateLiveArticulatedJointCoordinate(0,20,&error),"commit previewed slider coordinate");
    check(std::abs(slider.find(sliderChild)->placementX-20)<1e-4,
          "committed prismatic pose disagrees with preview");

    // A moving prismatic slider MUST be checked against its stationary root.
    // Previous workspace exports omitted the fixed member, leaving no pair
    // for a one-moving-body mechanism. No change to the saved slider is made.
    QByteArray sliderWorkspace("keep previous bytes");
    check(slider.buildLiveArticulatedEnvelopeCsv({{0,0.0}},3,2,false,
          &sliderWorkspace,&error)&&
          sliderWorkspace.contains("continuous_translation_sweep_status")&&
          sliderWorkspace.contains("SUPPORTED_TRANSLATION")&&
          sliderWorkspace.contains("swept_aabb_contact_segments")&&
          sliderWorkspace.contains(sliderFixed.toUtf8())&&
          std::abs(slider.liveArticulatedJointDefinitions()[0].initial-20.0)<1e-12,
          "prismatic fixture clearance was omitted from the motion workspace");
    // A complete slider traversal crosses the stationary fixture, but the
    // endpoint and three-intermediate-pose sampling can miss that narrow
    // encounter. The strict commit must fail before checkpoint/geometry edit.
    check(slider.updateLiveArticulatedJointCoordinate(0,-20.0,&error),
          "prepare starting pose for hidden mid-segment fixture collision");
    const auto beforeStrict=slider.find(sliderChild)->geometryToken;
    check(!slider.commitLiveArticulatedCoordinatesChecked({{0,20.0}},0.0,
          true,3,1,false,&error)&&
          slider.find(sliderChild)->geometryToken==beforeStrict&&
          std::abs(slider.liveArticulatedJointDefinitions()[0].initial+20.0)<1e-12,
          "strict commit allowed a translating slider to sweep through the fixture");
    const QByteArray sliderWorkspaceSnapshot=sliderWorkspace;
    check(!slider.buildLiveArticulatedEnvelopeCsv({{0,9999.0}},3,2,false,
          &sliderWorkspace,&error)&&sliderWorkspace==sliderWorkspaceSnapshot,
          "invalid translational sweep overwrote previously valid workspace evidence");

    // Two coupled drives are edited as one graph-wide pose. In particular,
    // no intermediate single-drive transaction may enter the undo history.
    cad::SceneDocument multi;
    QStringList chain;
    for(int i=0;i<3;++i){
        check(multi.addPrimitive(cad::Primitive::Box,{3,3,3},&error),"multi-drive body");
        chain<<multi.parts().last().id;
        check(multi.makeComponent(chain.last(),QStringLiteral("Chain %1").arg(i),&error),
              "multi-drive component");
    }
    J hinge;hinge.parentBodyId=chain[0];hinge.childBodyId=chain[1];
    hinge.kind=cad::articulated::JointKind::Revolute;
    hinge.axis={0,0,1};hinge.driven=true;
    J slide2;slide2.parentBodyId=chain[1];slide2.childBodyId=chain[2];
    slide2.kind=cad::articulated::JointKind::Prismatic;
    slide2.axis={1,0,0};slide2.driven=true;
    check(multi.setLiveArticulatedNetwork(chain[0],{hinge,slide2},&error),
          "save two-drive articulated chain");
    const QString originalSecond=multi.find(chain[2])->geometryToken;
    QString batchReport="original report";
    QMap<int,double> both{{0,pi/2},{1,20.0}};
    check(multi.previewLiveArticulatedCoordinates(both,&batchReport,&error,0.0),
          "preview two coupled drives");
    // Strict sampled-fit mode rejects unsafe geometry without changing the
    // committed network or the caller's previously successful report.
    bool unsafeNominal=false;
    QString largeClearanceReport;
    check(multi.previewLiveArticulatedCoordinates(both,&largeClearanceReport,&error,
            1000000.0,&unsafeNominal)&&unsafeNominal,
          "high-clearance preview should flag unsafe nominal pairs");
    QString strictOutput="unchanged strict output";
    check(!multi.previewLiveArticulatedTrajectory(both,4,&strictOutput,&error,
            1000000.0,true)&&strictOutput=="unchanged strict output"&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "strict unsafe sampled-motion policy was not atomic");
    bool untouchedStatus=true;
    QString badStatusReport="no overwrite";
    check(!multi.previewLiveArticulatedCoordinates({{90,3}},&badStatusReport,&error,
            0.0,&untouchedStatus)&&untouchedStatus&&badStatusReport=="no overwrite",
          "rejected fit preview overwrote status or report");
    QString trajectoryReport="previous trajectory";
    check(multi.previewLiveArticulatedTrajectory(both,4,&trajectoryReport,&error),
          "preview sampled coupled-drive trajectory");
    check(trajectoryReport.contains("SAMPLED ARTICULATED MULTI-DRIVE")&&
          trajectoryReport.contains("FRAME 0/4")&&trajectoryReport.contains("FRAME 4/4")&&
          trajectoryReport.contains("Exact nominal pairs"),
          "motion trajectory did not check its sampled poses and solid fits");
    check(multi.find(chain[2])->geometryToken==originalSecond&&
          std::abs(multi.liveArticulatedJointDefinitions()[0].initial)<1e-12,
          "read-only trajectory unexpectedly committed a pose");
    QString refinedReport="preserve previous";
    check(multi.previewLiveArticulatedTrajectory(both,3,&refinedReport,&error,
            0.0,false,4)&&refinedReport.contains("Base intervals: 3; refinement factor: 4")&&
            refinedReport.contains("FRAME 12/12")&&
            multi.find(chain[2])->geometryToken==originalSecond,
          "refined 12-interval articulated motion preview mutated the committed mechanism");
    // Export the SAME sampled solver results as an audit-ready CSV without
    // committing either drive. Invalid strict paths preserve previous bytes.
    QByteArray motionCsv("previous csv buffer");
    check(multi.buildLiveArticulatedMotionCsv(both,3,4,true,0.0,false,
          &motionCsv,&error)&&motionCsv.startsWith("sample,fraction,progression,")&&
          motionCsv.contains("joint_1_radians")&&motionCsv.contains("joint_2_mm")&&
          motionCsv.contains("12,1,smoothstep,")&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "sampled evidence export lacks real independently solved motion rows");
    // Sampled swept-space envelopes derive from the actual regenerated OCCT
    // solids at every pose, not merely from joint-coordinate extrema.
    QByteArray workspace("previous workspace");
    check(multi.buildLiveArticulatedEnvelopeCsv(both,3,2,false,&workspace,&error)&&
          workspace.startsWith("body_id,body_name,samples,")&&
          workspace.contains("sampled pose AABB")&&
          workspace.contains("UNSUPPORTED_ROTATION")&&
          workspace.contains(",7,")&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "moving-body workspace did not derive sampled B-rep envelopes");
    const QByteArray oldWorkspace=workspace;
    check(!multi.buildLiveArticulatedEnvelopeCsv(both,1,2,false,&workspace,&error)&&
          workspace==oldWorkspace,
          "invalid envelope resolution overwrote the previous CSV");
    check(!multi.buildLiveArticulatedEnvelopeCsv({{0,10*pi}},3,2,true,&workspace,&error)&&
          workspace==oldWorkspace,
          "invalid envelope drive overwrote a valid workspace");
    const QByteArray validMotion=motionCsv;
    check(!multi.buildLiveArticulatedMotionCsv(both,4,1,false,1000000.0,true,
          &motionCsv,&error)&&motionCsv==validMotion,
          "strict failed sampled evidence export overwrote valid output");
    check(!multi.buildLiveArticulatedMotionCsv(both,1,1,false,0.0,false,
          &motionCsv,&error)&&motionCsv==validMotion,
          "invalid sample budget overwrote valid motion evidence");
    const QString refinedSnapshot=refinedReport;
    check(!multi.previewLiveArticulatedTrajectory(both,3,&refinedReport,&error,
            0.0,false,0)&&refinedReport==refinedSnapshot,
          "invalid zero sampling refinement overwrote preview output");
    check(!multi.previewLiveArticulatedTrajectory(both,3,&refinedReport,&error,
            0.0,false,5)&&refinedReport==refinedSnapshot,
          "over-budget motion sampling refinement was silently accepted");
    QString easedReport="unchanged eased report";
    check(multi.previewLiveArticulatedTrajectory(both,4,&easedReport,&error,
          0.0,false,2,true),"ease-in/out multi-drive preview");
    check(easedReport.contains("Progression: ease in/out")&&
          easedReport.contains("FRAME 8/8"),"smoothstep preview report missing geometry samples");
    check(multi.liveArticulatedJointDefinitions()[0].initial==0&&
          multi.liveArticulatedJointDefinitions()[1].initial==0,
          "smoothstep preview committed a mechanism change");
    const QString originalTrajectoryReport=trajectoryReport;
    check(!multi.previewLiveArticulatedTrajectory(both,1,&trajectoryReport,&error)&&
          trajectoryReport==originalTrajectoryReport,
          "invalid sample budget overwrote caller output");
    check(!multi.previewLiveArticulatedTrajectory({{0,10*pi}},4,
          &trajectoryReport,&error)&&trajectoryReport==originalTrajectoryReport,
          "invalid path target was accepted or overwrote the successful trajectory");
    check(!multi.previewLiveArticulatedTrajectory(both,4,&trajectoryReport,&error,-0.1)&&
          trajectoryReport==originalTrajectoryReport,
          "invalid trajectory clearance was accepted or changed output");
    check(batchReport.contains("MULTI-DRIVE PREVIEW")&&
          batchReport.contains("Exact nominal pairs")&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "multi-drive geometry preview mutated the live scene");
    const QString beforeBad=batchReport;
    check(!multi.previewLiveArticulatedCoordinates({{0,10*pi},{1,20.0}},
          &batchReport,&error)&&batchReport==beforeBad,
          "invalid multi-drive preview changed output report");
    check(!multi.updateLiveArticulatedCoordinates({{0,pi/2},{22,20.0}},&error)&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "invalid batch index partially committed mechanism");
    // The policy must be checked by the core commit operation itself,
    // including direct API calls that bypass the UI preview dialog.
    check(!multi.commitLiveArticulatedCoordinatesChecked(both,1000000.0,
            true,3,2,false,&error)&&
          multi.find(chain[2])->geometryToken==originalSecond&&
          std::abs(multi.liveArticulatedJointDefinitions()[0].initial)<1e-12,
          "strict core commit accepted unsafe articulated clearance");
    check(!multi.commitLiveArticulatedCoordinatesChecked(both,-1.0,
            false,3,1,false,&error)&&
          multi.find(chain[2])->geometryToken==originalSecond,
          "invalid core-commit policy changed the mechanism");
    check(multi.commitLiveArticulatedCoordinatesChecked(both,0.0,
            false,3,2,true,&error),
          "checked core API must atomically commit two articulated drives");
    check(std::abs(multi.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-9&&
          std::abs(multi.liveArticulatedJointDefinitions()[1].initial-20.0)<1e-9&&
          multi.find(chain[2])->geometryToken!=originalSecond,
          "multi-drive batch did not update both joint coordinates and pose");
    check(multi.undo()&&multi.find(chain[2])->geometryToken==originalSecond&&
          std::abs(multi.liveArticulatedJointDefinitions()[0].initial)<1e-12&&
          std::abs(multi.liveArticulatedJointDefinitions()[1].initial)<1e-12,
          "multi-drive undo was not atomic");
    check(multi.redo()&&
          std::abs(multi.liveArticulatedJointDefinitions()[1].initial-20.0)<1e-9,
          "multi-drive redo did not restore both coordinates");
    const QString multiPath=temp.path()+"/multi-drive.cadscene";
    check(multi.saveAs(multiPath,&error),"save multi-drive batch");
    cad::SceneDocument reopenedMulti;
    check(reopenedMulti.load(multiPath,&error)&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-9&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[1].initial-20.0)<1e-9,
          "saved multi-drive coordinates were lost");

    // A saved connection can now change its axis, zero-reference offset and
    // meaningful travel limits in one staged solve and one undo checkpoint.
    const auto definitionBefore=reopenedMulti.liveArticulatedJointDefinitions()[0];
    auto editedDefinition=definitionBefore;
    editedDefinition.axis={0,1,0};
    editedDefinition.minimum=0.0;
    editedDefinition.maximum=pi;
    editedDefinition.initial=pi/2;
    editedDefinition.childAtZero.translation={0,0,3};
    // A saved articulation's zero-frame orientation is now user-editable.
    // Rotation is row-major Rz(30 degrees), followed by the existing drive.
    const double frameYaw=pi/6;
    editedDefinition.childAtZero.rotation={{
        std::cos(frameYaw),-std::sin(frameYaw),0,
        std::sin(frameYaw),std::cos(frameYaw),0,
        0,0,1}};
    const QString beforeDefinitionToken=reopenedMulti.find(chain[1])->geometryToken;
    QString definitionPreview="untouched report";
    check(reopenedMulti.previewLiveArticulatedJointDefinitionEdit(0,editedDefinition,
        &definitionPreview,&error),"preview edited joint axis/offset/limits");
    check(definitionPreview.contains("ARTICULATED JOINT-DEFINITION PREVIEW")&&
          reopenedMulti.find(chain[1])->geometryToken==beforeDefinitionToken,
          "definition preview changed committed solid");
    const QString successfulDefinitionReport=definitionPreview;
    auto invalidDefinition=editedDefinition;
    invalidDefinition.axis={0,0,0};
    check(!reopenedMulti.previewLiveArticulatedJointDefinitionEdit(0,invalidDefinition,
        &definitionPreview,&error)&&definitionPreview==successfulDefinitionReport,
        "zero axis preview accepted or overwrote caller report");
    invalidDefinition=editedDefinition;invalidDefinition.childBodyId=chain[0];
    check(!reopenedMulti.replaceLiveArticulatedJointDefinition(0,invalidDefinition,&error),
        "joint retarget by replacement was accepted");
    check(reopenedMulti.replaceLiveArticulatedJointDefinition(0,editedDefinition,&error),
        "commit joint axis/offset/limit edit");
    check(std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].axis.y-1)<1e-10&&
          reopenedMulti.liveArticulatedJointDefinitions()[0].maximum==pi,
          "committed joint axis or limits missing");
    check(std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0]
          .childAtZero.rotation[0]-std::cos(frameYaw))<1e-10,
          "edited reference-frame orientation was not saved");
    const QString changedDefinitionToken=reopenedMulti.find(chain[1])->geometryToken;
    check(changedDefinitionToken!=beforeDefinitionToken,
          "definition edit did not regenerate dependent geometry");
    check(reopenedMulti.replaceLiveArticulatedJointDefinition(0,editedDefinition,&error),
          "no-op joint definition edit");
    check(reopenedMulti.find(chain[1])->geometryToken==changedDefinitionToken,
          "unchanged definition regenerated geometry");
    check(!reopenedMulti.updateLiveArticulatedCoordinates({{0,-0.1}},&error)&&
          reopenedMulti.find(chain[1])->geometryToken==changedDefinitionToken,
          "drive incorrectly bypassed explicit travel limits");
    check(reopenedMulti.updateLiveArticulatedCoordinates({{0,pi/3}},&error),
          "legal drive edit inside explicit limits rejected");
    check(std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].minimum)<1e-10&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].maximum-pi)<1e-10,
          "drive edit silently overwrote explicit limits");
    check(reopenedMulti.undo()&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].initial-pi/2)<1e-9,
          "undo limited drive edit did not restore initial coordinate");
    check(reopenedMulti.undo()&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].axis.z-1)<1e-10&&
          reopenedMulti.find(chain[1])->geometryToken==beforeDefinitionToken,
          "undo did not restore original joint definition and solid");
    check(reopenedMulti.redo()&&
          std::abs(reopenedMulti.liveArticulatedJointDefinitions()[0].axis.y-1)<1e-10,
          "redo did not restore edited joint axis");
    const QString definitionsPath=temp.path()+"/joint-definition-edited.cadscene";
    check(reopenedMulti.saveAs(definitionsPath,&error),"save edited articulated definition");
    cad::SceneDocument savedDefinition;
    check(savedDefinition.load(definitionsPath,&error)&&
          std::abs(savedDefinition.liveArticulatedJointDefinitions()[0].axis.y-1)<1e-10&&
          std::abs(savedDefinition.liveArticulatedJointDefinitions()[0].maximum-pi)<1e-10,
          "joint definition was not persisted on disk");

    // Rebinding must not silently replace the member set or rewrite a saved
    // joint's identity/kinematic parameters. A connected replacement graph is
    // staged and atomically committed; disconnected graphs fail closed.
    cad::SceneDocument rebindScene;
    QStringList rebindIds;
    for(int i=0;i<3;++i){
        check(rebindScene.addPrimitive(cad::Primitive::Box,{2,2,2},&error),
              "create rebind primitive");
        const QString id=rebindScene.parts().last().id;
        check(rebindScene.makeComponent(id,QString("Rebind member %1").arg(i),&error),
              "make rebind occurrence");
        rebindIds<<id;
    }
    J firstLink;firstLink.parentBodyId=rebindIds[0];firstLink.childBodyId=rebindIds[1];
    firstLink.kind=cad::articulated::JointKind::Fixed;
    firstLink.initial=firstLink.minimum=firstLink.maximum=0;
    J secondLink=firstLink;
    secondLink.parentBodyId=rebindIds[1];secondLink.childBodyId=rebindIds[2];
    check(rebindScene.setLiveArticulatedNetwork(rebindIds[0],{firstLink,secondLink},&error),
          "save three-member articulated chain");
    const auto previousRebindToken=rebindScene.find(rebindIds[2])->geometryToken;
    QString rebindPreview="previous preview";
    check(!rebindScene.previewLiveArticulatedJointRebind(1,rebindIds[0],rebindIds[0],
         &rebindPreview,&error)&&rebindPreview=="previous preview",
          "self-join rebind preview incorrectly accepted or mutated report");
    check(!rebindScene.rebindLiveArticulatedJoint(1,rebindIds[0],"foreign-occurrence",&error),
          "rebind accepted a nonexistent occurrence");
    check(!rebindScene.previewLiveArticulatedJointRebind(1,rebindIds[0],rebindIds[1],
          &rebindPreview,&error)&&rebindPreview=="previous preview",
          "disconnected rebind preview incorrectly succeeded");
    check(!rebindScene.rebindLiveArticulatedJoint(1,rebindIds[0],rebindIds[1],&error),
          "disconnected rebind committed");
    check(rebindScene.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[1]&&
          rebindScene.find(rebindIds[2])->geometryToken==previousRebindToken,
          "rejected rebind altered saved link or geometry");
    check(rebindScene.previewLiveArticulatedJointRebind(1,rebindIds[0],rebindIds[2],
          &rebindPreview,&error),"preview valid rebind");
    check(rebindPreview.contains("READ-ONLY ARTICULATED JOINT REBIND PREVIEW")&&
          rebindScene.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[1]&&
          rebindScene.find(rebindIds[2])->geometryToken==previousRebindToken,
          "valid rebind preview mutated committed scene");
    check(rebindScene.rebindLiveArticulatedJoint(1,rebindIds[0],rebindIds[2],&error),
          "commit connected joint rebind");
    check(rebindScene.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[0]&&
          rebindScene.liveArticulatedJointDefinitions()[1].childBodyId==rebindIds[2]&&
          rebindScene.liveArticulatedJointDefinitions()[1].kind==secondLink.kind,
          "rebinding changed joint kind or did not save endpoints");
    check(rebindScene.rebindLiveArticulatedJoint(1,rebindIds[0],rebindIds[2],&error),
          "identical rebind no-op");
    check(rebindScene.undo()&&
          rebindScene.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[1],
          "rebind undo did not restore original joint graph");
    check(rebindScene.redo()&&
          rebindScene.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[0],
          "rebind redo did not restore new joint graph");
    const QString rebindPath=temp.path()+"/rebound-articulated.cadscene";
    check(rebindScene.saveAs(rebindPath,&error),"save rebound articulated graph");
    cad::SceneDocument reloadedRebind;
    check(reloadedRebind.load(rebindPath,&error)&&
          reloadedRebind.liveArticulatedJointDefinitions()[1].parentBodyId==rebindIds[0],
          "rebound graph did not survive save and reopen");
    check(reloadedRebind.refreshLiveArticulatedNetwork(&error),
          "reloaded rebound graph did not resolve");

    // Sprint 15: two mate-definition changes form one graph solve, one
    // geometry update and one undo record. Reject malformed batch atomically.
    const auto beforeBatch=rebindScene.liveArticulatedJointDefinitions();
    const auto beforeBatchToken=rebindScene.find(rebindIds[1])->geometryToken;
    QMap<int,J> mateEdits;
    J editedFirst=beforeBatch[0],editedSecond=beforeBatch[1];
    editedFirst.childAtZero.translation={15,0,0};
    editedSecond.childAtZero.translation={0,16,0};
    mateEdits.insert(0,editedFirst);mateEdits.insert(1,editedSecond);
    QString mateReport="keep report";
    check(rebindScene.previewLiveArticulatedJointDefinitionBatch(mateEdits,
          &mateReport,&error),"multi-joint definition preview");
    check(mateReport.contains("ATOMIC ARTICULATED MATE-DEFINITION")&&
          rebindScene.find(rebindIds[1])->geometryToken==beforeBatchToken,
          "mate batch preview modified live geometry");
    const auto preservedReport=mateReport;
    QMap<int,J> badMates=mateEdits;
    badMates.insert(3,editedFirst);
    check(!rebindScene.previewLiveArticulatedJointDefinitionBatch(badMates,
          &mateReport,&error)&&mateReport==preservedReport,
          "out-of-range mate index or failed preview clobbered report");
    check(!rebindScene.replaceLiveArticulatedJointDefinitionBatch(badMates,&error)&&
          rebindScene.find(rebindIds[1])->geometryToken==beforeBatchToken,
          "invalid multi-joint batch partially modified geometry");
    check(rebindScene.replaceLiveArticulatedJointDefinitionBatch(mateEdits,&error),
          "commit linked mate definition batch");
    check(rebindScene.liveArticulatedJointDefinitions()[0].childAtZero.translation.x==15&&
          rebindScene.liveArticulatedJointDefinitions()[1].childAtZero.translation.y==16,
          "mate batch did not persist both joint frames");
    const auto afterBatchToken=rebindScene.find(rebindIds[1])->geometryToken;
    check(rebindScene.undo()&&
          rebindScene.find(rebindIds[1])->geometryToken==beforeBatchToken&&
          rebindScene.liveArticulatedJointDefinitions()[0].childAtZero.translation.x==0,
          "batch undo failed to restore both joint definitions and solid");
    check(rebindScene.redo()&&
          rebindScene.find(rebindIds[1])->geometryToken==afterBatchToken&&
          rebindScene.liveArticulatedJointDefinitions()[1].childAtZero.translation.y==16,
          "batch redo failed to restore joint definitions and solid");
    const QString batchPath=temp.path()+"/two-mates.cadscene";
    check(rebindScene.saveAs(batchPath,&error),"save multi-joint edit");
    cad::SceneDocument reopenedBatch;
    check(reopenedBatch.load(batchPath,&error)&&
          reopenedBatch.liveArticulatedJointDefinitions()[1].childAtZero.translation.y==16&&
          reopenedBatch.refreshLiveArticulatedNetwork(&error),
          "multi-joint edit not preserved after save/reopen");

    QFile original(liveFile);check(original.open(QIODevice::ReadOnly),"read saved articulated scene");
    QJsonObject archive=QJsonDocument::fromJson(original.readAll()).object();original.close();
    QJsonObject network=archive.value("live_articulated_mates").toObject();
    QJsonArray frames=network.value("reference_poses").toArray();
    QJsonObject frame=frames[0].toObject();
    QJsonObject pose=frame.value("frame").toObject();
    pose.insert("rotation",QJsonArray{1.0,0.0,0.0});
    frame.insert("frame",pose);frames.replace(0,frame);
    network.insert("reference_poses",frames);archive.insert("live_articulated_mates",network);
    const QString corruptFile=temp.path()+"/bad-articulated.cadscene";
    QFile corrupt(corruptFile);check(corrupt.open(QIODevice::WriteOnly),"create corrupted mechanism scene");
    check(corrupt.write(QJsonDocument(archive).toJson(QJsonDocument::Compact))>0,"write corrupt mechanism");
    corrupt.close();
    cad::SceneDocument intact;check(intact.addPrimitive(cad::Primitive::Sphere,{3},&error),"seed protected scene");
    const QString protectedId=intact.parts().first().id;
    check(!intact.load(corruptFile,&error),"corrupt articulated pose was accepted");
    check(intact.parts().size()==1&&intact.find(protectedId),"bad mechanism load changed current scene");

}
}
int main(int argc,char** argv){QCoreApplication app(argc,argv);
try{run();std::cout<<checks<<" scene articulated checks passed\n";return 0;}
catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
