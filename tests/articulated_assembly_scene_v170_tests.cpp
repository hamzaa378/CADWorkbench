#include "core/SceneDocument.h"
#include "core/RobotArmLayout34.h"
#include "core/IndustrialShaftLayout35.h"
#include "core/IndustrialLinearStage36.h"
#include "core/CartesianMachine37.h"
#include "core/IndustrialRobot38.h"
#include "core/BridgeGantry40.h"
#include "core/IndustrialDesign41.h"
#include "core/ConveyorMachine46.h"
#include "core/ShapeFeatureTree.h"
#include "core/ModelPackage53.h"
#include "core/ProfileRecipe60.h"
#include "core/ProfileFeature61.h"
#include "core/ExternalComponent62.h"
#include <BRepAdaptor_Surface.hxx>
#include <BRep_Tool.hxx>
#include <TopExp.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Edge.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <gp_Pln.hxx>
#include <gp_Ax1.hxx>
#include <gp_Dir.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Face.hxx>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QtGlobal>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
int checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
// Optional test-only fixture output, requested only by the isolated S65 gate.
// The fixture is saved by the same native document writer used by the application.
void exportUiFixture65(cad::SceneDocument& doc,const QString& name,const cad::ProfileSolidRequest54& request){
    const auto directory=qEnvironmentVariable("CADWORKBENCH_S65_FIXTURE_DIR");
    if(directory.isEmpty())return;
    QDir dir(directory);QString error;
    check(dir.exists(),"S65 fixture directory missing");
    const auto scene=dir.filePath(name+".cadscene"),recipe=dir.filePath(name+".json");
    check(!QFile::exists(scene)&&!QFile::exists(recipe),"S65 fixture refuses overwrite");
    check(doc.saveAs(scene,&error),"S65 native UI fixture save");
    cad::SceneDocument reopened;check(reopened.load(scene,&error),"S65 UI fixture reopen");
    TopoDS_Shape shape;check(reopened.buildProfileSolid54(request,&shape,&error),"S65 recipe fixture remains valid after reopen");
    const auto bytes=QJsonDocument(cad::profile60::encode(request)).toJson(QJsonDocument::Indented);
    QFile file(recipe);check(file.open(QIODevice::WriteOnly|QIODevice::NewOnly)&&file.write(bytes)==bytes.size(),"S65 write UI recipe fixture");
    file.close();
}
// These fixtures are emitted only by the real native CTest writer.
void exportAbFixture77(cad::SceneDocument& doc,const QString& name,QJsonObject metadata){
    const auto directory=qEnvironmentVariable("CADWORKBENCH_AB_FIXTURE_DIR");if(directory.isEmpty())return;
    QDir dir(directory);QString error;check(dir.exists(),"AB fixture directory missing");
    const auto scene=dir.filePath(name+".cadscene"),info=dir.filePath(name+".json");
    check(!QFile::exists(scene)&&!QFile::exists(info),"AB fixture refuses overwrite");
    check(doc.saveAs(scene,&error),"AB native fixture save");cad::SceneDocument loaded;
    check(loaded.load(scene,&error)&&loaded.parts().size()==doc.parts().size(),"AB native fixture reopen");
    metadata.insert("count",int(doc.parts().size()));const auto bytes=QJsonDocument(metadata).toJson(QJsonDocument::Indented);
    QFile file(info);check(file.open(QIODevice::WriteOnly|QIODevice::NewOnly)&&file.write(bytes)==bytes.size(),"AB metadata write");
}
void boundaryFixture77(){
    cad::SceneDocument d;QString error;
    const auto face=BRepBuilderAPI_MakeFace(gp_Pln(gp_Pnt(0,0,0),gp_Dir(0,0,1)),0,60,0,40).Face();
    check(d.addSurfaceBody("QA boundary face",face,&error),"AB boundary source");
    exportAbFixture77(d,"indexed_boundary",{{"indices","1,2,3,4"}});
}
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
void indexedConveyor46(){
    using namespace cad;SceneDocument d;QString issue,report,rows;conveyor46::Input input;conveyor46::Plan plan;
    check(conveyor46::make(input,&plan),"conveyor reference plan");
    auto bad=input;bad.beltWidth=1000;
    check(!d.createConveyorMachine46(bad,true,&report,&issue)&&d.parts().isEmpty()&&!d.canUndo(),"invalid conveyor must not create partial geometry");
    check(d.createConveyorMachine46(input,false,&report,&issue)&&d.parts().isEmpty()&&!d.canUndo(),"conveyor read-only review");
    if(!d.createConveyorMachine46(input,true,&report,&issue))throw std::runtime_error("conveyor create: "+issue.toStdString());
    check(d.parts().size()==22,"conveyor solid inventory");QStringList ids;for(const auto& p:d.parts()){ids<<p.id;BodyDiagnostics b;check(d.diagnoseBody(p.id,&b,&issue)&&b.valid&&b.solids==1,"conveyor valid solid");}
    const auto stockIds=ids.mid(0,14);check(d.frameStockDemand41(stockIds,&rows,&issue)&&rows.split('\n').size()==14,"conveyor frame stock receipts intact");const auto stock=rows;
    check(!d.createConveyorMachine46(input,true,&report,&issue)&&d.parts().size()==22,"nonempty design protected");
    check(d.undo()&&d.parts().isEmpty()&&!d.canUndo()&&d.redo()&&d.parts().size()==22,"conveyor one-step creation undo redo");
    QStringList scope;check(d.assemblyPoseScope34(ids[21],&scope,&issue)&&scope.size()==3,"three indexed motion joints");
    QMap<QString,double> target;check(d.sampleAssemblyTracks34(ids[21],plan.seconds,&target,&issue)&&std::abs(target.value(ids[18])-plan.keys.back().angle)<1e-7&&std::abs(target.value(ids[19])-plan.keys.back().angle)<1e-7&&target.value(ids[21])==input.index,"index and both roller coordinates");
    bool overlap=true;if(!d.reviewAssemblyPoseChecked36(ids[21],target,true,&report,&overlap,&issue,3))throw std::runtime_error("conveyor pose: "+issue.toStdString());
    check(!overlap&&std::abs(d.find(ids[21])->placementX-input.index)<1e-7,"conveyor applied indexed pose");
    check(d.undo()&&d.find(ids[21])->jointTranslationMm==0&&d.redo()&&d.find(ids[21])->jointTranslationMm==input.index,"conveyor pose undo redo");
    QTemporaryDir dir;check(dir.isValid(),"conveyor temp dir");const auto path=dir.path()+"/conveyor.cadscene";check(d.saveAs(path,&issue),"conveyor save");SceneDocument loaded;
    if(!loaded.load(path,&issue))throw std::runtime_error("conveyor load: "+issue.toStdString());
    check(loaded.parts().size()==22&&loaded.find(ids[21])&&loaded.find(ids[21])->jointTranslationMm==input.index&&loaded.find(ids[18])->jointMotionKeyframes.size()==static_cast<qsizetype>(plan.keys.size()),"conveyor pose and track persistence");
    check(loaded.frameStockDemand41(stockIds,&rows,&issue)&&rows==stock,"frame stock unchanged after move and reopen");
    check(loaded.sampleAssemblyTracks34(ids[21],0,&target,&issue)&&loaded.reviewAssemblyPose34(ids[21],target,true,&report,&issue)&&loaded.find(ids[21])->jointTranslationMm==0,"conveyor return to home");
}
void assemblyComposition47(){
    using namespace cad;QString issue,report;SceneDocument src,dst;
    auto body=[&](SceneDocument& doc,const QString& name,double x){check(doc.addPrimitive(Primitive::Box,{5,5,5},&issue),"composition box");auto id=doc.parts().last().id;check(doc.makeComponent(id,name,&issue)&&doc.translate(id,x,0,0,&issue),"composition placement");return id;};
    const auto base=body(src,"Source base",0),slide=body(src,"Source slide",30);check(src.addPrismaticJoint(base,slide,1,0,0,-10,100,&issue)&&src.setJointMotionKeyframes(slide,{{0,0},{2,20}},&issue),"source motion");
    const auto fixed=body(dst,"Destination base",0),drive=body(dst,"Drive",30);check(dst.addRevoluteJoint(fixed,drive,30,0,0,0,0,1,-180,180,&issue)&&dst.setJointMotionKeyframes(drive,{{0,0},{2,30}},&issue),"destination motion");
    const auto adaptiveRevision=src.documentRevisionSerial();QString adaptive="unchanged";
    check(src.reviewAdaptiveMotionClearance75(0,2,3,9,0,1,&adaptive,&issue)&&adaptive.contains("Adaptive all-solid review")&&adaptive.contains("no continuous clearance proof")&&src.documentRevisionSerial()==adaptiveRevision,"B4 adaptive ordinary scan read-only");
    const auto oldAdaptive=adaptive;check(!src.reviewAdaptiveMotionClearance75(0,2,3,2,0,1,&adaptive,&issue)&&adaptive==oldAdaptive,"B4 invalid adaptive budget leaves report unchanged");
    const auto srcRevision=src.documentRevisionSerial(),before=dst.documentRevisionSerial();
    check(!dst.insertAssemblySnapshot47(src,"Collision",0,0,0,0,true,&report,&issue)&&dst.documentRevisionSerial()==before&&dst.parts().size()==2,"overlap rejects entire module");
    check(dst.insertAssemblySnapshot47(src,"Feeder",0,100,0,90,false,&report,&issue)&&dst.documentRevisionSerial()==before&&dst.parts().size()==2,"snapshot preview read only");
    if(!dst.insertAssemblySnapshot47(src,"Feeder",0,100,0,90,true,&report,&issue))throw std::runtime_error("snapshot: "+issue.toStdString());
    check(src.documentRevisionSerial()==srcRevision&&dst.parts().size()==4,"source untouched");const auto ib=dst.parts()[2].id,ic=dst.parts()[3].id;
    check(ib!=base&&ic!=slide&&dst.find(ic)->assemblyJointParentBodyId==ib&&dst.find(ic)->componentDefinitionId!=src.find(slide)->componentDefinitionId,"remapped identities and parent");
    check(std::abs(dst.find(ic)->jointAxisX)<1e-8&&std::abs(dst.find(ic)->jointAxisY-1)<1e-8&&std::abs(dst.find(ic)->placementY-130)<1e-8,"transformed world axis and occurrence");
    check(dst.undo()&&dst.parts().size()==2&&dst.redo()&&dst.parts().size()==4&&dst.find(ic),"atomic module undo and redo");
    const auto revision=dst.documentRevisionSerial();check(!dst.insertAssemblySnapshot47(src,"feeder",0,200,0,0,true,&report,&issue)&&dst.documentRevisionSerial()==revision,"duplicate module name rejected");
    QVector<SceneDocument::TrackTiming47> timing{{drive,1,2}};QVector<SceneDocument::TrackRatio47> ratios{{drive,ic,.5}};auto wrong=ratios;wrong[0].ratio=1000;
    check(!dst.compileSceneMotion47(timing,wrong,true,&report,&issue)&&dst.documentRevisionSerial()==revision,"ratio beyond limit rollback");
    check(dst.compileSceneMotion47(timing,ratios,false,&report,&issue)&&dst.documentRevisionSerial()==revision&&dst.find(ic)->jointMotionKeyframes.last().value==20,"schedule preview no mutation");
    if(!dst.compileSceneMotion47(timing,ratios,true,&report,&issue))throw std::runtime_error("schedule: "+issue.toStdString());
    check(dst.find(drive)->jointMotionKeyframes.last().timeSeconds==5&&dst.find(ic)->jointMotionKeyframes.last().value==15&&dst.find(ic)->jointTranslationMm==0,"tracks saved without pose change");
    check(dst.undo()&&dst.find(ic)->jointMotionKeyframes.last().value==20&&dst.redo()&&dst.find(ic)->jointMotionKeyframes.last().value==15,"atomic schedule undo redo");
    auto rev=dst.documentRevisionSerial();check(dst.reviewSceneMotionTime47(3,false,&report,&issue)&&dst.documentRevisionSerial()==rev,"whole scene pose preview read only");
    if(!dst.reviewSceneMotionTime47(3,true,&report,&issue))throw std::runtime_error("scene pose: "+issue.toStdString());
    check(std::abs(dst.find(drive)->jointAngleDegrees-15)<1e-8&&std::abs(dst.find(ic)->jointTranslationMm-7.5)<1e-8&&std::abs(dst.find(ic)->placementY-137.5)<1e-8,"cross-root physical motion");
    check(dst.undo()&&dst.find(ic)->jointTranslationMm==0&&dst.redo()&&dst.find(ic)->jointTranslationMm==7.5,"pose undo redo");
    QTemporaryDir dir;check(dir.isValid(),"composition temp dir");auto path=dir.path()+"/cell.cadscene";check(dst.saveAs(path,&issue),"composition save");SceneDocument loaded;if(!loaded.load(path,&issue))throw std::runtime_error("composition reopen: "+issue.toStdString());
    check(loaded.parts().size()==4&&loaded.find(ic)->assemblyJointParentBodyId==ib&&loaded.find(ic)->jointMotionKeyframes.last().value==15&&loaded.find(ic)->jointTranslationMm==7.5,"composition and schedule reopen");
    check(loaded.reviewSceneMotionTime47(5,true,&report,&issue)&&loaded.find(ic)->jointTranslationMm==15,"reopened synchronized movement");
    // Explicit absolute anchors must not drift when the current follower pose changes.
    QVector<SceneDocument::TrackRatio47> anchored{{drive,ic,.5,true,0,0}};
    check(loaded.compileSceneMotion47({},anchored,true,&report,&issue)&&loaded.find(ic)->jointMotionKeyframes.last().value==15,"S49 absolute anchors independent of current pose");
    const auto poseSerial=loaded.documentRevisionSerial();const auto savedDrive=loaded.find(drive)->jointMotionKeyframes;const auto savedFollower=loaded.find(ic)->jointMotionKeyframes;
    const auto sameTracks=[](const auto& a,const auto& b){if(a.size()!=b.size())return false;for(int i=0;i<a.size();++i)if(a[i].timeSeconds!=b[i].timeSeconds||a[i].value!=b[i].value)return false;return true;};
    check(loaded.reviewLinkedPose50(anchored,{{drive,40}},false,&report,&issue)&&loaded.documentRevisionSerial()==poseSerial&&loaded.find(ic)->jointTranslationMm==15,"S50 linked preview detached");
    check(!loaded.reviewLinkedPose50(anchored,{{ic,10}},true,&report,&issue)&&loaded.documentRevisionSerial()==poseSerial,"S50 direct follower rejected");
    auto badAnchor=anchored;badAnchor[0].ratio=100;check(!loaded.reviewLinkedPose50(badAnchor,{{drive,40}},true,&report,&issue)&&loaded.documentRevisionSerial()==poseSerial,"S50 follower limit rollback");
    check(loaded.reviewLinkedPose50(anchored,{{drive,40}},true,&report,&issue)&&std::abs(loaded.find(ic)->jointTranslationMm-20)<1e-8&&std::abs(loaded.find(ic)->placementY-150)<1e-8,"S50 cross-root static target");
    check(sameTracks(loaded.find(drive)->jointMotionKeyframes,savedDrive)&&sameTracks(loaded.find(ic)->jointMotionKeyframes,savedFollower),"S50 linked pose leaves saved tracks untouched");
    check(loaded.undo()&&loaded.find(ic)->jointTranslationMm==15&&loaded.redo()&&loaded.find(ic)->jointTranslationMm==20,"S50 linked pose undo redo");
    check(loaded.saveAs(dir.filePath("linked50.cadscene"),&issue),"S50 linked pose save");SceneDocument linkedReopen;check(linkedReopen.load(dir.filePath("linked50.cadscene"),&issue)&&linkedReopen.find(ic)->jointTranslationMm==20&&sameTracks(linkedReopen.find(ic)->jointMotionKeyframes,savedFollower),"S50 linked pose reopen");
    // S64 project-scoped links: stored definitions, not an always-active solver.
    const auto motionSerial=linkedReopen.documentRevisionSerial();QVector<SceneDocument::TrackRatio47> restored;
    auto cyclic=anchored;cyclic.append({ic,drive,2,true,0,0});
    check(!linkedReopen.storeMotionLinks64(cyclic,&issue)&&linkedReopen.documentRevisionSerial()==motionSerial,"S64 cyclic project motion rejected");
    check(linkedReopen.storeMotionLinks64(anchored,&issue)&&linkedReopen.readMotionLinks64(&restored,&issue)&&restored.size()==1&&restored[0].ratio==.5,"S64 store project motion");
    check(linkedReopen.undo()&&!linkedReopen.hasMotionLinks64()&&linkedReopen.redo()&&linkedReopen.hasMotionLinks64(),"S64 project motion undo redo");
    auto motionPath=dir.filePath("motion64.cadscene");check(linkedReopen.saveAs(motionPath,&issue),"S64 save project links");SceneDocument reopenedMotion;
    check(reopenedMotion.load(motionPath,&issue)&&reopenedMotion.readMotionLinks64(&restored,&issue),"S64 reopen project links");
    check(reopenedMotion.reviewLinkedPose50(restored,{{drive,42}},true,&report,&issue)&&std::abs(reopenedMotion.find(ic)->jointTranslationMm-21)<1e-8,"S64 apply saved linked pose");
    reopenedMotion.clearMotionLinks64();check(!reopenedMotion.hasMotionLinks64()&&reopenedMotion.undo()&&reopenedMotion.hasMotionLinks64(),"S64 clear links undo");
    SceneDocument pattern;check(pattern.addPrimitive(Primitive::Box,{5,5,5},&issue),"S64 pattern source");const auto patternId=pattern.parts().first().id;const auto patternSerial=pattern.documentRevisionSerial();
    check(!pattern.reviewRigidPattern64(patternId,{0,0,0},{0,0,1},{{0,1,0,0}},true,&report,&issue)&&pattern.documentRevisionSerial()==patternSerial,"S64 rigid pattern overlap rollback");
    check(pattern.reviewRigidPattern64(patternId,{0,0,0},{0,0,1},{{30,30,0,0},{-60,0,30,0}},false,&report,&issue)&&pattern.parts().size()==1,"S64 rigid pattern preview");
    check(pattern.reviewRigidPattern64(patternId,{0,0,0},{0,0,1},{{30,30,0,0},{-60,0,30,0}},true,&report,&issue)&&pattern.parts().size()==3&&pattern.undo()&&pattern.parts().size()==1&&pattern.redo()&&pattern.parts().size()==3,"S64 rigid pattern atomic undo redo");
    // Real industrial composition: original conveyor keeps stock receipts;
    // imported robot retains tree motion but intentionally loses its source recipe.
    SceneDocument conveyor,robot;conveyor46::Input input;check(conveyor.createConveyorMachine46(input,true,&report,&issue),"cell conveyor");check(robot.createIndustrialRobot38({200,180,.1},"Robot",&report,&issue),"cell robot");
    QStringList stockIds;for(int i=0;i<14;i++)stockIds<<conveyor.parts()[i].id;QString stock,after;check(conveyor.frameStockDemand41(stockIds,&stock,&issue),"cell stock prior");
    if(!conveyor.insertAssemblySnapshot47(robot,"Robot cell",4000,0,0,90,true,&report,&issue))throw std::runtime_error("industrial module: "+issue.toStdString());
    check(conveyor.parts().size()==47&&conveyor.frameStockDemand41(stockIds,&after,&issue)&&after==stock,"47-solid composed cell and existing stock receipts");
    check(conveyor.reviewSceneMotionTime47(0,true,&report,&issue),"composed industrial home pose");
}
void gapClosure48(){
    using namespace cad;SceneDocument d;QString issue,report;
    check(d.addPrimitive(Primitive::Box,{5,5,5},&issue),"S48 component source");const auto source=d.parts().last().id;
    check(d.makeComponent(source,"Reusable",&issue)&&d.insertComponentOccurrence(source,40,0,0,&issue),"S48 insert instance");const auto target=d.parts().last().id,occ=d.find(target)->occurrenceId;
    check(d.setDrawingSheetSettings(target,DrawingSheetSettings{},&issue)&&d.scale(source,2,&issue),"S48 drawing and source edit");
    const auto rev=d.documentRevisionSerial();const auto old=d.find(target)->geometryToken;
    check(d.reviewComponentSynchronization48(source,false,&report,&issue)&&d.documentRevisionSerial()==rev&&d.find(target)->geometryToken==old,"S48 preview detached");
    check(d.reviewComponentSynchronization48(source,true,&report,&issue)&&d.find(target)->occurrenceId==occ&&d.find(target)->geometryToken!=old,"S48 reviewed geometry commit");
    check(d.drawingSheetSourceStatus(target).state==DrawingSourceState::Stale,"S48 sheet becomes stale");
    const auto before=d.documentRevisionSerial();check(d.reviewDrawingRefresh48({target},false,&report,&issue)&&d.documentRevisionSerial()==before&&d.drawingSheetSourceStatus(target).state==DrawingSourceState::Stale,"S48 drawing preview detached");
    check(!d.reviewDrawingRefresh48({target,target},true,&report,&issue)&&d.documentRevisionSerial()==before,"S48 duplicate batch rollback");
    check(d.reviewDrawingRefresh48({target},true,&report,&issue)&&d.drawingSheetSourceStatus(target).state==DrawingSourceState::Current,"S48 reviewed drawing refresh");
    check(d.undo()&&d.drawingSheetSourceStatus(target).state==DrawingSourceState::Stale&&d.redo()&&d.drawingSheetSourceStatus(target).state==DrawingSourceState::Current,"S48 drawing undo redo");
    check(d.addPrimitive(Primitive::Box,{5,5,5},&issue),"S48 obstruction");const auto blocker=d.parts().last().id;check(d.translate(blocker,43,0,0,&issue),"S48 obstacle placement");const auto guard=d.documentRevisionSerial();const auto saved=d.find(target)->geometryToken;
    check(!d.reviewComponentSynchronization48(source,true,&report,&issue)&&d.documentRevisionSerial()==guard&&d.find(target)->geometryToken==saved,"S48 overlap rollback");
    QTemporaryDir dir;check(dir.isValid()&&d.saveAs(dir.filePath("s48.cadscene"),&issue),"S48 save");SceneDocument loaded;check(loaded.load(dir.filePath("s48.cadscene"),&issue)&&loaded.find(target)->occurrenceId==occ&&loaded.drawingSheetSourceStatus(target).state==DrawingSourceState::Current,"S48 reopen reviewed links");
}
void foundations49(){
    using namespace cad;SceneDocument d;QString issue,report;
    for(int i=0;i<2;++i)check(d.addPrimitive(Primitive::Box,{30,20,10},&issue),"S49 drawing source");
    const auto first=d.parts()[0].id,second=d.parts()[1].id;
    for(const auto& id:{first,second}){const auto* p=d.find(id);QMap<QString,double> witness;check(captureStableEdgeAnchor(p->shape,1,&witness,&issue),"S49 witness capture");DrawingEdgeDimensionAnnotation dim;dim.id=id==first?"s49-first":"s49-second";dim.sourceBodyId=id;dim.sourceGeometryToken=p->geometryToken;dim.edgeIndex=1;dim.kind="LENGTH";dim.view="TOP";dim.edgeAnchor=witness;DrawingSheetSettings settings;settings.edgeDimensionAnnotations.append(dim);if(id==second)settings.gdtFrames.append({"s49-gdt",id,p->geometryToken,"POSITION",.1,"A","B","C",20,20});check(d.setDrawingSheetSettings(id,settings,&issue),"S49 saved drawing");}
    check(d.translate(first,2,0,0,&issue)&&d.translate(second,3,0,0,&issue),"S49 source revisions");const auto serial=d.documentRevisionSerial();const auto old=d.find(first)->drawingSettings;
    check(!d.reviewDrawingRepair49({first,second},true,&report,&issue)&&d.documentRevisionSerial()==serial&&d.find(first)->drawingSettings==old,"S49 stale GD&T blocks whole repair batch");
    check(d.reviewDrawingRepair49({first},false,&report,&issue)&&d.documentRevisionSerial()==serial&&d.find(first)->drawingSettings==old,"S49 detached combined drawing preview");
    check(d.reviewDrawingRepair49({first},true,&report,&issue)&&d.drawingSheetSourceStatus(first).state==DrawingSourceState::Current,"S49 combined repair and refresh");
    check(d.undo()&&d.find(first)->drawingSettings==old&&d.redo()&&d.drawingSheetSourceStatus(first).state==DrawingSourceState::Current,"S49 combined repair undo redo");
    QTemporaryDir dir;check(dir.isValid()&&d.saveAs(dir.filePath("s49.cadscene"),&issue),"S49 repair save");SceneDocument reopened;check(reopened.load(dir.filePath("s49.cadscene"),&issue)&&reopened.drawingSheetSourceStatus(first).state==DrawingSourceState::Current&&reopened.drawingSheetSourceStatus(second).staleAnnotationIds.contains("s49-gdt"),"S49 repaired link persistence and GD&T still stale");
}

void modelReuse53(){
    using namespace cad;
    SceneDocument doc;QString error;QTemporaryDir temp;
    check(temp.isValid()&&doc.addPrimitive(Primitive::Box,{20,10,5},&error),"S53 source box");
    const auto source=doc.parts().first();QVector<FaceReference> sections;
    int index=0;
    for(TopExp_Explorer ex(source.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++index;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99)
            sections.append({source.id,source.geometryToken,index});
    }
    check(sections.size()==2,"S53 planar sections");
    const auto rev=doc.documentRevisionSerial();TopoDS_Shape preview;
    check(doc.buildFaceSolid53({sections[0]},false,2,0,10,&preview,&error),"S53 general extrusion");
    GProp_GProps volume;BRepGProp::VolumeProperties(preview,volume);
    check(std::abs(volume.Mass()-2000)<1e-4&&doc.documentRevisionSerial()==rev,"S53 preview volume/no mutation");
    check(!doc.buildFaceSolid53({sections[0]},false,2,0,0,&preview,&error),"S53 in-plane extrusion rejected");
    check(!doc.commitFaceSolid53({sections[0]},false,0,0,10,rev+1,&error),"S53 stale preview rejected");
    check(doc.commitFaceSolid53({sections[0]},false,2,0,10,rev,&error)&&doc.parts().size()==2,"S53 commit");
    check(doc.undo()&&doc.parts().size()==1&&doc.redo()&&doc.parts().size()==2,"S53 atomic undo/redo");
    check(doc.buildFaceSolid53(sections,true,0,0,0,&preview,&error),"S53 solid loft");
    BRepGProp::VolumeProperties(preview,volume);
    check(std::abs(volume.Mass()-1000)<1e-4,"S53 solid loft volume");
    check(!doc.buildFaceSolid53({sections[0],sections[0]},true,0,0,0,&preview,&error),"S53 duplicate section rejected");
    check(doc.commitFaceSolid53(sections,true,0,0,0,doc.documentRevisionSerial(),&error),"S53 loft commit");
    const auto scene=temp.filePath("source.cadscene");
    check(doc.saveAs(scene,&error),"S53 save");
    package53::Package p{{"Bracket","Example author","1.0","Example terms"},{}},decoded;
    check(package53::readBounded(scene,package53::MaxPayload,&p.scene,&error),"S53 package read");
    QByteArray encoded;
    check(package53::encode(p,&encoded,&error)&&package53::decode(encoded,&decoded,&error)&&decoded.scene==p.scene,"S53 package round trip");
    auto bad=encoded;bad.chop(1);
    check(!package53::decode(bad,&decoded,&error)&&decoded.scene==p.scene,"S53 truncated package rejected without mutating output");
    const auto copy=temp.filePath("copy.cadscene");
    check(package53::writeNew(copy,decoded.scene,&error)&&!package53::writeNew(copy,decoded.scene,&error),"S53 no overwrite");
    SceneDocument reopened;check(reopened.load(copy,&error)&&reopened.parts().size()==3,"S53 editable copy");
}

void profileSolids54(){
    using namespace cad;
    SceneDocument doc;QString error;
    check(doc.addPrimitive(Primitive::Box,{20,10,5},&error),"S54 box");
    const auto source=doc.parts().first();FaceReference bottom,top;EdgeReference path;bool reverse=false;
    int index=0;
    for(TopExp_Explorer ex(source.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++index;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()!=GeomAbs_Plane||std::abs(surf.Plane().Axis().Direction().Z())<.99)continue;
        if(std::abs(surf.Plane().Location().Z())<1e-6)bottom={source.id,source.geometryToken,index};
        else top={source.id,source.geometryToken,index};
    }
    index=0;
    for(TopExp_Explorer ex(source.shape,TopAbs_EDGE);ex.More();ex.Next()){
        ++index;auto edge=TopoDS::Edge(ex.Current());edge.Orientation(TopAbs_FORWARD);TopoDS_Vertex a,b;TopExp::Vertices(edge,a,b,true);
        if(a.IsNull()||b.IsNull())continue;const auto p=BRep_Tool::Pnt(a),q=BRep_Tool::Pnt(b);
        if(std::abs(p.Z()-q.Z())>4.99){path={source.id,source.geometryToken,index};reverse=p.Z()>q.Z();break;}
    }
    check(!bottom.partId.isEmpty()&&!top.partId.isEmpty()&&!path.partId.isEmpty(),"S54 source topology");
    const auto rev=doc.documentRevisionSerial();TopoDS_Shape out;
    auto volume=[&]{GProp_GProps props;BRepGProp::VolumeProperties(out,props);return props.Mass();};
    ProfileSolidRequest54 req;req.operation=ProfileOperation54::Revolve;req.sections={bottom};req.x=-5;req.degrees=90;
    check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-200*15*std::acos(-1.0)/2)<1e-3,"S54 quarter revolve");
    req.degrees=-180;check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-200*15*std::acos(-1.0))<1e-3,"S54 signed revolve");
    req.x=10;check(!doc.buildProfileSolid54(req,&out,&error),"S54 axis crossing rejected");
    req.x=-5;req.z=1;check(!doc.buildProfileSolid54(req,&out,&error),"S54 off-plane axis rejected");
    req={};req.operation=ProfileOperation54::Sweep;req.sections={bottom};req.path={path};req.reverseFirstEdge=reverse;
    check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-1000)<1e-4,"S54 straight profile sweep");
    req.path={path,path};check(!doc.buildProfileSolid54(req,&out,&error),"S54 duplicate path rejected");
    req.path={path};req.reverseFirstEdge=!reverse;check(!doc.buildProfileSolid54(req,&out,&error),"S54 wrong start rejected");
    req={};req.sections={top};req.z=5;req.resultMode=ProfileResult54::Join;req.targetId=source.id;req.targetToken=source.geometryToken;
    check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-2000)<1e-4,"S54 join copy");
    req.sections={bottom};req.z=2;req.resultMode=ProfileResult54::Cut;
    check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-600)<1e-4,"S54 cut copy");
    req.resultMode=ProfileResult54::Intersect;
    check(doc.buildProfileSolid54(req,&out,&error)&&std::abs(volume()-400)<1e-4,"S54 intersect copy");
    check(doc.documentRevisionSerial()==rev&&doc.parts().size()==1,"S54 previews non-mutating");
    check(!doc.commitProfileSolid54(req,rev+1,&error),"S54 stale commit rejected");
    check(doc.commitProfileSolid54(req,rev,&error)&&doc.parts().size()==2&&doc.find(source.id)->geometryToken==source.geometryToken,"S54 independent result");
    check(doc.undo()&&doc.parts().size()==1&&doc.redo()&&doc.parts().size()==2,"S54 undo redo");
    QTemporaryDir temp;check(temp.isValid()&&doc.saveAs(temp.filePath("s54.cadscene"),&error),"S54 save");SceneDocument loaded;
    check(loaded.load(temp.filePath("s54.cadscene"),&error)&&loaded.parts().size()==2,"S54 reopen");
    package53::Package a{{"Example","Author","1","Terms"},"scene"},b=a;
    check(package53::compareRevisions54(a,b).contains("Same declared"),"S54 duplicate comparison");
    b.scene="changed";check(package53::compareRevisions54(a,b).contains("CONFLICT"),"S54 version collision");
    b.metadata.version="2";check(package53::compareRevisions54(a,b).contains("Different version"),"S54 revision comparison");
    b.metadata.author="Other";check(package53::compareRevisions54(a,b).contains("Different declared"),"S54 family comparison");
}

void profileClosure55(){
    using namespace cad;
    QString error;TopoDS_Shape output;
    auto volume=[](const TopoDS_Shape& shape){GProp_GProps g;BRepGProp::VolumeProperties(shape,g);return g.Mass();};
    SceneDocument direct;check(direct.addPrimitive(Primitive::Box,{20,10,5},&error),"S55 ordinary solid");
    const auto original=direct.parts().first();FaceReference bottom;
    int i=0;for(TopExp_Explorer ex(original.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++i;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99&&std::abs(surf.Plane().Location().Z())<1e-6)bottom={original.id,original.geometryToken,i};
    }
    check(!bottom.partId.isEmpty(),"S55 bottom face");
    ProfileSolidRequest54 req;req.sections={bottom};req.z=2;req.resultMode=ProfileResult54::Cut;req.targetId=original.id;req.targetToken=original.geometryToken;req.replaceTarget=true;
    const auto rev=direct.documentRevisionSerial();
    check(direct.buildProfileSolid54(req,&output,&error)&&std::abs(volume(output)-600)<1e-4&&direct.documentRevisionSerial()==rev,"S55 direct preview");
    check(!direct.commitProfileSolid54(req,rev+1,&error)&&direct.documentRevisionSerial()==rev,"S55 stale review rejected");
    check(direct.commitProfileSolid54(req,rev,&error)&&direct.parts().size()==1&&direct.find(original.id)->geometryToken!=original.geometryToken&&std::abs(volume(direct.find(original.id)->shape)-600)<1e-4,"S55 direct cut identity");
    check(!direct.buildProfileSolid54(req,&output,&error),"S55 stale face rejected");
    check(direct.undo()&&direct.find(original.id)->geometryToken==original.geometryToken&&direct.redo(),"S55 direct undo redo");
    QTemporaryDir tmp;check(tmp.isValid()&&direct.saveAs(tmp.filePath("direct.cadscene"),&error),"S55 save");
    SceneDocument loaded;check(loaded.load(tmp.filePath("direct.cadscene"),&error)&&loaded.find(original.id)&&std::abs(volume(loaded.find(original.id)->shape)-600)<1e-4,"S55 reopen direct result");
    SceneDocument dependency;
    check(dependency.addPrimitive(Primitive::Box,{20,10,5},&error)&&dependency.addPrimitive(Primitive::Box,{20,10,1},&error),"S55 dependent fixture");
    const auto base=dependency.parts()[0],other=dependency.parts()[1];
    check(dependency.addLinkedBooleanBody(BooleanOp::Common,base.id,other.id,&error),"S55 dependent common");
    const auto result=dependency.parts().last();FaceReference baseBottom;int faceNumber=0;
    for(TopExp_Explorer ex(base.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++faceNumber;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99&&std::abs(surf.Plane().Location().Z())<1e-6)baseBottom={base.id,base.geometryToken,faceNumber};
    }
    req.sections={baseBottom};req.targetId=base.id;req.targetToken=base.geometryToken;req.z=2;
    const auto blockedRevision=dependency.documentRevisionSerial();
    check(!dependency.buildProfileSolid54(req,&output,&error)&&!dependency.commitProfileSolid54(req,blockedRevision,&error)&&dependency.documentRevisionSerial()==blockedRevision&&dependency.find(base.id)->geometryToken==base.geometryToken&&dependency.find(result.id)->geometryToken==result.geometryToken,"S55 dependent failure rolls back preview and commit");
    req.z=.5;
    check(dependency.commitProfileSolid54(req,blockedRevision,&error)&&dependency.linkedBooleanCurrent(result.id)&&std::abs(volume(dependency.find(result.id)->shape)-100)<1e-4,"S55 successful dependent rebuild");
    SceneDocument guarded;check(guarded.addParametricRectangularExtrusion(20,10,5,&error),"S55 parametric fixture");
    check(!guarded.canReplaceProfileTarget55(guarded.parts().first().id,&error),"S55 history protected");
    const auto id=guarded.parts().first().id;
    check(guarded.setDesignConfigurations(id,{{"Wide",{{"width","40 mm"}}}},&error),"S55 named catalog variant");
    check(guarded.saveAs(tmp.filePath("catalog.cadscene"),&error),"S55 catalog saved");
    SceneDocument variant;check(variant.load(tmp.filePath("catalog.cadscene"),&error)&&variant.applyDesignConfiguration(id,"Wide",&error),"S55 detached configuration");
    check(variant.find(id)->activeDesignConfiguration=="Wide"&&std::abs(volume(variant.find(id)->shape)-2000)<1e-4&&std::abs(volume(guarded.find(id)->shape)-1000)<1e-4,"S55 detached variant preserves source");
    // Circular section with an actual inner loop; different radii at each end.
    auto circle=[](const gp_Pnt& p,const gp_Dir& normal,double radius){
        return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(p,normal,gp_Dir(1,0,0)),radius)).Edge()).Wire();
    };
    auto annular=[&](double z,double outer,double inner){
        BRepBuilderAPI_MakeFace make(circle(gp_Pnt(0,0,z),gp_Dir(0,0,1),outer));
        auto hole=circle(gp_Pnt(0,0,z),gp_Dir(0,0,1),inner);hole.Reverse();make.Add(hole);return make.Face();
    };
    SceneDocument hollow;check(hollow.addSurfaceBody("Start",annular(0,10,4),&error)&&hollow.addSurfaceBody("End",annular(30,8,3),&error),"S55 hollow sections");
    req={};req.operation=ProfileOperation54::Loft;for(const auto& part:hollow.parts())req.sections.append({part.id,part.geometryToken,1});
    const double expected=10*std::acos(-1.0)*(100+80+64-16-12-9);
    check(hollow.buildProfileSolid54(req,&output,&error)&&std::abs(volume(output)-expected)<1e-3,"S55 hollow frustum volume");
    exportUiFixture65(hollow,"hollow_loft",req);
    SceneDocument ring;
    check(ring.addSurfaceBody("Profile",BRepBuilderAPI_MakeFace(circle(gp_Pnt(20,0,0),gp_Dir(0,1,0),2)).Face(),&error)&&ring.addSurfaceBody("Path",BRepBuilderAPI_MakeFace(circle(gp_Pnt(0,0,0),gp_Dir(0,0,1),20)).Face(),&error),"S55 closed ring fixtures");
    const auto profile=ring.parts()[0],path=ring.parts()[1];req={};req.operation=ProfileOperation54::Sweep;req.sections={{profile.id,profile.geometryToken,1}};req.path={{path.id,path.geometryToken,1}};
    check(!ring.buildProfileSolid54(req,&output,&error),"S55 closure opt in required");req.allowClosedPath=true;
    check(ring.buildProfileSolid54(req,&output,&error)&&std::abs(volume(output)-160*std::acos(-1.0)*std::acos(-1.0))<1e-3,"S55 closed ring sweep");
    exportUiFixture65(ring,"closed_sweep",req);
}

void engineering60(){
    using namespace cad;QString error,report;TopoDS_Shape output;auto volume=[](const TopoDS_Shape& shape){GProp_GProps p;BRepGProp::VolumeProperties(shape,p);return p.Mass();};
    SceneDocument d;check(d.addPrimitive(Primitive::Box,{40,30,10},&error),"S60 drilling fixture");const auto part=d.parts().first();FaceReference top;int index=0;
    for(TopExp_Explorer it(part.shape,TopAbs_FACE);it.More();it.Next()){++index;BRepAdaptor_Surface surf(TopoDS::Face(it.Current()),true);if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99&&std::abs(surf.Plane().Location().Z()-10)<1e-6)top={part.id,part.geometryToken,index};}
    check(!top.partId.isEmpty(),"S60 top reference");QVector<QVector<double>> vertices;check(d.planarFaceOutline60(top,&vertices,&error)&&vertices.size()==4,"S60 face outline");
    ProfileSolidRequest54 request;request.sections={top};request.z=5;auto recipe=profile60::encode(request);ProfileSolidRequest54 restored;check(profile60::decode(recipe,&restored,&error)&&restored.sections.first().partId==part.id&&restored.z==5&&d.buildProfileSolid54(restored,&output,&error),"S60 recipe round trip");recipe.insert("operation",99);check(!profile60::decode(recipe,&restored,&error),"S60 invalid recipe");
    const auto rev=d.documentRevisionSerial();const QVector<QVector<double>> centers={{10,10,10},{25,20,10}};check(!d.buildFaceHoleBatch60(top,{{1,1,10}},4,5,false,1,&output,&error),"S60 edge clearance rejects");check(!d.buildFaceHoleBatch60(top,{{10,10,10},{12,10,10}},4,5,false,1,&output,&error),"S60 overlap rejects");check(d.buildFaceHoleBatch60(top,centers,4,5,false,1,&output,&error)&&std::abs(volume(output)-(12000-40*std::acos(-1.)))<1e-3,"S60 blind batch volume");check(!d.commitFaceHoleBatch60(top,centers,4,5,false,1,rev+1,&error),"S60 stale review");check(d.commitFaceHoleBatch60(top,centers,4,5,false,1,rev,&error)&&d.parts().size()==1&&d.undo(),"S60 drilling atomic commit undo");
    check(!d.reviewExplicitPattern60(part.id,{{1,0,0}},true,&report,&error)&&d.parts().size()==1,"S60 interference rollback");check(d.reviewExplicitPattern60(part.id,{{50,0,0},{0,40,0}},true,&report,&error)&&d.parts().size()==3&&d.undo()&&d.parts().size()==1,"S60 irregular translation batch");
    auto rectangle=[](double x,double y,double w,double h){SketchModel m;QStringList ids;const QVector<QVector<double>> coords={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};for(int i=0;i<4;++i){auto id=QString("P%1").arg(i);ids<<id;m.points.append({id,coords[i][0],coords[i][1]});SketchConstraint c;c.type=SketchConstraintType::FixedPoint;c.pointA=id;c.fixedX=coords[i][0];c.fixedY=coords[i][1];m.constraints.append(c);}for(int i=0;i<4;++i)m.segments.append({QString("E%1").arg(i),ids[i],ids[(i+1)%4]});return m;};
    QVector<SketchModel> loops={rectangle(0,0,40,30),rectangle(5,5,5,5),rectangle(20,10,10,10)};QStringList ids={"P0","P1","P2","P3"};QVector<QStringList> boundaries={ids,ids,ids};SketchPlane plane{};
    check(d.buildMultiLoopSketch60(loops,boundaries,10,plane,&output,&error)&&std::abs(volume(output)-10750)<1e-3,"S60 two sketch cutouts");loops[2]=rectangle(3,3,5,5);check(!d.buildMultiLoopSketch60(loops,boundaries,10,plane,&output,&error),"S60 crossing sketch cutouts rejected");
    loops[1]=rectangle(0,5,5,5);loops[2]=rectangle(20,10,10,10);
    check(!d.buildMultiLoopSketch60(loops,boundaries,10,plane,&output,&error),"A2 touching outer loop rejected");
    loops[1]=rectangle(5,5,5,5);loops[2]=rectangle(10,5,5,5);
    check(!d.buildMultiLoopSketch60(loops,boundaries,10,plane,&output,&error),"A2 touching prior hole rejected");
    loops[2]=rectangle(10.01,5,5,5);
    check(d.buildMultiLoopSketch60(loops,boundaries,10,plane,&output,&error),"A2 positive web accepted");
    SceneDocument placed;SketchPlane datum;datum.originX=30;datum.originZ=50;datum.normalX=1;datum.normalZ=0;datum.twistDegrees=20;
    auto sketch=rectangle(0,0,20,10);
    check(placed.addConstrainedPolygonExtrusion(sketch,ids,5,&error,datum),"A2 non-XY sketch");
    const auto placedId=placed.parts().first().id;const auto savedDatum=sketchPlaneToJson(datum);const auto savedToken=placed.parts().first().geometryToken;
    check(placed.updateConstrainedPolygonExtrusion(placedId,sketch,ids,5,&error)&&placed.find(placedId)->geometryToken==savedToken,"A2 unchanged numeric edit preserves geometry token");
    check(placed.updateConstrainedPolygonExtrusion(placedId,sketch,ids,8,&error)&&sketchPlaneToJson(placed.find(placedId)->constrainedPolygonPlane)==savedDatum&&std::abs(volume(placed.find(placedId)->shape)-1600)<1e-4,"A2 omitted plane preserves datum and correct volume");
    check(placed.undo()&&placed.find(placedId)->geometryToken==savedToken,"A2 datum edit undo");
    check(placed.updateConstrainedPolygonExtrusion(placedId,sketch,ids,5,&error,SketchPlane{})&&sketchPlaneToJson(placed.find(placedId)->constrainedPolygonPlane)==sketchPlaneToJson(SketchPlane{}),"A2 explicit plane relocation still supported");
    // A3 persistent multi-loop source, linked extrusion, drawing refresh, and rollback.
    SceneDocument multi;
    QVector<SketchModel> savedLoops={rectangle(0,0,40,30),rectangle(5,5,5,5),rectangle(20,10,10,10)};
    const auto creation=multi.documentRevisionSerial();
    check(!multi.commitEditableMultiLoop70(savedLoops,boundaries,10,datum,creation+1,&error),"A3 stale creation rejected");
    check(multi.commitEditableMultiLoop70(savedLoops,boundaries,10,datum,creation,&error),"A3 editable multi-loop create");
    const auto root=multi.parts().first().id;
    check(multi.find(root)->constrainedInnerLoops70.size()==2&&std::abs(volume(multi.find(root)->shape)-10750)<1e-3,"A3 root cutouts and volume");
    check(multi.addLinkedSketchExtrusion(root,4,15,&error),"A3 linked multi-loop extrusion");
    const auto linked=multi.parts().last().id;
    check(std::abs(volume(multi.find(linked)->shape)-4300)<1e-3&&multi.linkedSketchExtrusionCurrent(linked),"A3 linked cutouts preserved");
    check(multi.setDrawingSheetSettings(root,DrawingSheetSettings{},&error),"A3 drawing setup");
    const auto before=multi.documentRevisionSerial();const auto rootToken=multi.find(root)->geometryToken;const auto linkedToken=multi.find(linked)->geometryToken;
    QStringList changed,sheets;QString drawingReport;
    check(!multi.updateConstrainedPolygonExtrusion(root,savedLoops.first(),ids,12,&error)&&multi.documentRevisionSerial()==before,"A3 single-loop editor rejected");
    check(multi.reviewEditableMultiLoop70(root,savedLoops,boundaries,10,datum,before,true,&output,&changed,&error)&&changed.isEmpty()&&multi.documentRevisionSerial()==before,"A3 no-op preserves revision");
    auto modified=savedLoops;modified[1]=rectangle(5,5,8,5);
    auto invalid=modified;invalid[1]=rectangle(0,5,8,5);
    check(!multi.reviewEditableMultiLoop70(root,invalid,boundaries,12,datum,before,true,&output,&changed,&error)&&multi.documentRevisionSerial()==before&&multi.find(linked)->geometryToken==linkedToken,"A3 invalid cutout rolls back all");
    check(multi.reviewEditableMultiLoop70(root,modified,boundaries,12,datum,before,false,&output,&changed,&error,{},&sheets)&&changed.contains(root)&&changed.contains(linked)&&sheets.contains(root)&&multi.find(root)->geometryToken==rootToken,"A3 detached dependency and drawing review");
    check(!multi.reviewEditableMultiLoop70(root,modified,boundaries,12,datum,before,true,&output,&changed,&error,{linked})&&multi.documentRevisionSerial()==before,"A3 unrelated drawing repair rejected");
    check(multi.reviewEditableMultiLoop70(root,modified,boundaries,12,datum,before,true,&output,&changed,&error,{root},&sheets,&drawingReport)&&multi.drawingSheetSourceStatus(root).state==DrawingSourceState::Current,"A3 atomic geometry and unissued drawing refresh");
    check(std::abs(volume(multi.find(root)->shape)-12720)<1e-3&&std::abs(volume(multi.find(linked)->shape)-4240)<1e-3&&multi.linkedSketchExtrusionCurrent(linked),"A3 root and derived volume update");
    check(multi.undo()&&multi.find(root)->geometryToken==rootToken&&multi.find(linked)->geometryToken==linkedToken&&multi.redo(),"A3 one undo redo restores both roots");
    QTemporaryDir multiTmp;check(multiTmp.isValid()&&multi.saveAs(multiTmp.filePath("multi-loop.cadscene"),&error),"A3 persist full recipe");
    SceneDocument reopenedMulti;check(reopenedMulti.load(multiTmp.filePath("multi-loop.cadscene"),&error)&&reopenedMulti.find(root)->constrainedInnerLoops70.size()==2&&reopenedMulti.linkedSketchExtrusionCurrent(linked),"A3 reopen both recipes");
    // Move a hole in the recipe without changing its area or the outer bounds.
    QFile input(multiTmp.filePath("multi-loop.cadscene"));check(input.open(QIODevice::ReadOnly),"A3 inspect recipe file");auto savedRoot=QJsonDocument::fromJson(input.readAll()).object();input.close();
    auto parts=savedRoot.value("parts").toArray();auto item=parts[0].toObject();auto def=item.value("parametric_definition").toObject();auto records=def.value("loops").toArray();auto changedRecord=records[1].toObject();changedRecord.insert("sketch",sketchModelToJson(rectangle(7,5,8,5)));records[1]=changedRecord;def.insert("loops",records);item.insert("parametric_definition",def);parts[0]=item;savedRoot.insert("parts",parts);
    QFile corrupt(multiTmp.filePath("shifted-hole.cadscene"));check(corrupt.open(QIODevice::WriteOnly),"A3 tamper fixture");corrupt.write(QJsonDocument(savedRoot).toJson());corrupt.close();
    const auto reopenedToken=reopenedMulti.find(root)->geometryToken;
    check(!reopenedMulti.load(corrupt.fileName(),&error)&&reopenedMulti.find(root)->geometryToken==reopenedToken,"A3 equal volume different hole rejected transactionally");
    // A4 topology-changing loop count, explicit approval and atomic family refresh.
    QVector<SketchModel> one{savedLoops.first()};QVector<QStringList> oneBoundary{ids};
    auto approve=[](const TopoDS_Shape&,const QStringList&,const QStringList&,const QString&){return true;};
    auto reject=[](const TopoDS_Shape&,const QStringList&,const QStringList&,const QString&){return false;};
    const auto beforeRemove=reopenedMulti.documentRevisionSerial();
    check(!reopenedMulti.reviewEditableMultiLoop70(root,one,oneBoundary,12,datum,beforeRemove,true,&output,&changed,&error,{},nullptr,nullptr,{},reject)&&reopenedMulti.documentRevisionSerial()==beforeRemove,"A4 approval cancellation atomic");
    check(reopenedMulti.reviewEditableMultiLoop70(root,one,oneBoundary,12,datum,beforeRemove,true,&output,&changed,&error,{},nullptr,nullptr,{},approve)&&reopenedMulti.find(root)->constrainedInnerLoops70.isEmpty()&&reopenedMulti.linkedSketchExtrusionCurrent(linked),"A4 remove all cutouts and regenerate");
    check(reopenedMulti.reviewEditableMultiLoop70(root,savedLoops,boundaries,10,datum,reopenedMulti.documentRevisionSerial(),true,&output,&changed,&error)&&reopenedMulti.find(root)->constrainedInnerLoops70.size()==2,"A4 add saved cutouts to ordinary profile");
    // Real bore witness: depth change preserves its axis/radius, radial changes do not.
    SceneDocument jointed;auto borePlate=rectangle(0,0,40,30);borePlate.points.append({"C",20,15});SketchConstraint fixed;fixed.type=SketchConstraintType::FixedPoint;fixed.pointA="C";fixed.fixedX=20;fixed.fixedY=15;borePlate.constraints.append(fixed);borePlate.circles.append({"Bore","C",5,true});
    QVector<SketchModel> jointLoops{borePlate,rectangle(5,5,5,5)};QVector<QStringList> jointBoundaries{ids,ids};
    check(jointed.commitEditableMultiLoop70(jointLoops,jointBoundaries,10,SketchPlane{},jointed.documentRevisionSerial(),&error),"B2 jointed profile source");const auto plateId=jointed.parts().first().id;
    check(jointed.makeComponent(plateId,"Bore plate",&error)&&jointed.insertComponentOccurrence(plateId,60,0,0,&error),"B2 jointed family duplicate");const auto copyId=jointed.parts().last().id;
    check(jointed.addPrimitive(Primitive::Cylinder,{2,10},&error),"B2 jointed shaft");const auto shaftId=jointed.parts().last().id;check(jointed.makeComponent(shaftId,"Guide shaft",&error)&&jointed.translate(shaftId,20,15,20,&error),"B2 shaft placement");
    auto boreFace=[&](const QString& id){const auto* p=jointed.find(id);int n=0;for(TopExp_Explorer it(p->shape,TopAbs_FACE);it.More();it.Next()){++n;if(BRepAdaptor_Surface(TopoDS::Face(it.Current()),true).GetType()==GeomAbs_Cylinder)return FaceReference{id,p->geometryToken,n};}return FaceReference{};};
    check(jointed.bindCylinderJoint71(boreFace(plateId),boreFace(shaftId),-10,10,jointed.documentRevisionSerial(),&error,true),"B2 anchor on editable bore");const auto jointRev=jointed.documentRevisionSerial();const QStringList fitIds{plateId,copyId,shaftId};
    check(!jointed.reviewEditableMultiLoop70(plateId,jointLoops,jointBoundaries,12,SketchPlane{},jointRev,true,&output,&changed,&error,{},nullptr,nullptr,{},approve,false,{},0,false,true)&&jointed.documentRevisionSerial()==jointRev,"B2 jointed edit needs strict fit");
    check(jointed.reviewEditableMultiLoop70(plateId,jointLoops,jointBoundaries,12,SketchPlane{},jointRev,true,&output,&changed,&error,{},nullptr,nullptr,{},approve,false,fitIds,0,true,true)&&changed.contains(copyId)&&jointed.validateCylinderJointAnchors71(&error),"B2 jointed family depth edit and retained witness");
    jointLoops[0].circles[0].radius=6;const auto beforeBoreChange=jointed.documentRevisionSerial();check(!jointed.reviewEditableMultiLoop70(plateId,jointLoops,jointBoundaries,12,SketchPlane{},beforeBoreChange,true,&output,&changed,&error,{},nullptr,nullptr,{},approve,false,fitIds,0,true,true)&&jointed.documentRevisionSerial()==beforeBoreChange,"B2 changed bore radius rejects whole family transaction");
    const SceneDocument::StagedTopologySelector71 noManual=[](const QString&,const Part&,bool,int){return 0;};
    check(jointed.reviewEditableMultiLoop70(plateId,jointLoops,jointBoundaries,12,SketchPlane{},beforeBoreChange,true,&output,&changed,&error,{},nullptr,nullptr,noManual,approve,false,fitIds,0,true,true)&&jointed.find(shaftId)->jointParentCylinderRadius71==6&&jointed.validateCylinderJointAnchors71(&error),"B4 reviewed unique radius repair");
    check(jointed.undo()&&jointed.find(shaftId)->jointParentCylinderRadius71==5&&jointed.redo(),"B4 radius repair undo redo");
    check(jointed.drivePrismaticJoint(shaftId,3,&error),"B5 move saved guide away from zero");
    jointLoops[0].circles[0].radius=7;const auto displacedRev=jointed.documentRevisionSerial();
    check(jointed.reviewEditableMultiLoop70(plateId,jointLoops,jointBoundaries,12,SketchPlane{},displacedRev,true,&output,&changed,&error,{},nullptr,nullptr,noManual,approve,false,fitIds,0,true,true)&&jointed.find(shaftId)->jointParentCylinderRadius71==7&&jointed.find(shaftId)->jointTranslationMm==3,"B5 displaced guide radius edit retains coordinate");
    // AB final: a rotary tree can retain a nonzero angle during a same-axis bore edit.
    SceneDocument rotary;jointLoops[0].circles[0].radius=5;
    check(rotary.commitEditableMultiLoop70(jointLoops,jointBoundaries,10,SketchPlane{},rotary.documentRevisionSerial(),&error),"AB rotary profile");const auto rp=rotary.parts().first().id;
    check(rotary.makeComponent(rp,"Rotary bore plate",&error)&&rotary.insertComponentOccurrence(rp,60,0,0,&error),"AB rotary source family");const auto rc=rotary.parts().last().id;
    check(rotary.addPrimitive(Primitive::Cylinder,{2,10},&error),"AB rotary shaft");const auto rs=rotary.parts().last().id;
    check(rotary.makeComponent(rs,"Rotary shaft",&error)&&rotary.translate(rs,20,15,20,&error),"AB rotary shaft placement");
    auto rotaryFace=[&](const QString& id){const auto* p=rotary.find(id);int n=0;for(TopExp_Explorer it(p->shape,TopAbs_FACE);it.More();it.Next()){++n;if(BRepAdaptor_Surface(TopoDS::Face(it.Current()),true).GetType()==GeomAbs_Cylinder)return FaceReference{id,p->geometryToken,n};}return FaceReference{};};
    check(rotary.bindCylinderJoint71(rotaryFace(rp),rotaryFace(rs),-90,90,rotary.documentRevisionSerial(),&error)&&rotary.driveRevoluteJoint(rs,30,&error),"AB nonzero rotary pose");
    jointLoops[0].circles[0].radius=6;const auto rotaryRev=rotary.documentRevisionSerial();const QStringList rotaryFit{rp,rc,rs};
    check(!rotary.reviewEditableMultiLoop70(rp,jointLoops,jointBoundaries,12,SketchPlane{},rotaryRev,true,&output,&changed,&error,{},nullptr,nullptr,{},approve,false,rotaryFit,0,true,true)&&rotary.documentRevisionSerial()==rotaryRev,"AB unreviewed rotary edit rollback");
    check(rotary.reviewEditableMultiLoop70(rp,jointLoops,jointBoundaries,12,SketchPlane{},rotaryRev,true,&output,&changed,&error,{},nullptr,nullptr,noManual,approve,false,rotaryFit,0,true,true)&&rotary.find(rs)->jointParentCylinderRadius71==6&&rotary.find(rs)->jointAngleDegrees==30&&rotary.validateCylinderJointAnchors71(&error),"AB nonzero rotary radius change retains angle");
    check(rotary.undo()&&rotary.find(rs)->jointParentCylinderRadius71==5&&rotary.redo()&&rotary.find(rs)->jointAngleDegrees==30,"AB rotary undo redo");
    SceneDocument pattern;check(pattern.commitEditableMultiLoop70(savedLoops,boundaries,10,SketchPlane{},pattern.documentRevisionSerial(),&error),"A4 pattern source");
    const auto patternRoot=pattern.parts().first().id;check(pattern.makeComponent(patternRoot,"Plate",&error),"A4 component conversion");
    QString patternReport;auto patternRev=pattern.documentRevisionSerial();
    check(!pattern.reviewLinearComponentPattern71(patternRoot,3,{1,0,0},patternRev,true,&patternReport,&error)&&pattern.parts().size()==1&&pattern.documentRevisionSerial()==patternRev,"A4 overlap rejects pattern");
    check(pattern.reviewLinearComponentPattern71(patternRoot,3,{60,0,0},patternRev,true,&patternReport,&error)&&pattern.parts().size()==3,"A4 safe persistent pattern");
    const auto member=pattern.parts().last().id;const auto memberToken=pattern.find(member)->geometryToken;
    check(!pattern.erase(member,&error),"A4 partial pattern deletion blocked");
    check(pattern.reviewEditableMultiLoop70(patternRoot,one,oneBoundary,12,SketchPlane{},pattern.documentRevisionSerial(),true,&output,&changed,&error,{},nullptr,nullptr,{},approve,false,{},0,false,true)&&changed.contains(member)&&pattern.find(member)->geometryToken!=memberToken,"A4 in-context pattern regeneration preserves IDs");
    check(pattern.saveAs(multiTmp.filePath("reviewed-pattern.cadscene"),&error),"A4 pattern save");SceneDocument patternLoaded;
    check(patternLoaded.load(multiTmp.filePath("reviewed-pattern.cadscene"),&error)&&!patternLoaded.find(member)->componentPattern71.isEmpty(),"A4 pattern reopen");
    check(patternLoaded.reviewLinearComponentPattern71(member,3,{70,0,0},patternLoaded.documentRevisionSerial(),true,&patternReport,&error)&&patternLoaded.find(member)->placementX==140,"A4 pattern refresh spacing and preserve member ID");
    const auto retained=patternLoaded.parts()[1].id;
    check(patternLoaded.reviewLinearComponentPattern71(patternRoot,4,{90,0,0},patternLoaded.documentRevisionSerial(),true,&patternReport,&error)&&patternLoaded.parts().size()==4&&patternLoaded.find(retained)&&patternLoaded.find(member),"B1 grow pattern keeps existing IDs");
    const auto removed=patternLoaded.parts().last().id;
    check(patternLoaded.reviewLinearComponentPattern71(patternRoot,3,{90,0,0},patternLoaded.documentRevisionSerial(),true,&patternReport,&error)&&patternLoaded.parts().size()==3&&!patternLoaded.find(removed)&&patternLoaded.find(retained)&&patternLoaded.undo()&&patternLoaded.find(removed)&&patternLoaded.redo()&&!patternLoaded.find(removed),"B1 shrink pattern with atomic undo redo");
    const auto patternSerial=patternLoaded.documentRevisionSerial();
    check(!patternLoaded.reviewLinearComponentPattern71(patternRoot,4,{100,100,0,180},patternSerial,true,&patternReport,&error)&&patternLoaded.documentRevisionSerial()==patternSerial,"B1 reject repeated circle placements");
    check(patternLoaded.reviewLinearComponentPattern71(patternRoot,4,{100,100,0,90},patternSerial,true,&patternReport,&error)&&patternLoaded.parts().size()==4&&patternLoaded.find(retained)&&patternLoaded.find(retained)->placementYawDegrees==90,"B1 circular pattern retains IDs");
    check(patternLoaded.saveAs(multiTmp.filePath("circular-pattern.cadscene"),&error),"B1 save circle");SceneDocument circularLoaded;
    check(circularLoaded.load(multiTmp.filePath("circular-pattern.cadscene"),&error)&&circularLoaded.find(retained)->componentPattern71.contains("circular_z"),"B1 reopen circle receipt");
    const auto tiltRev=circularLoaded.documentRevisionSerial();
    check(!circularLoaded.reviewLinearComponentPattern71(patternRoot,4,{100,100,0,90,0,0,0},tiltRev,true,&patternReport,&error)&&circularLoaded.documentRevisionSerial()==tiltRev,"B2 zero axis rollback");
    check(circularLoaded.reviewLinearComponentPattern71(patternRoot,4,{100,100,0,90,1,0,0},tiltRev,true,&patternReport,&error)&&circularLoaded.find(retained)->componentPattern71.contains("circular_axis")&&std::abs(circularLoaded.find(retained)->placementRollDegrees-90)<1e-7,"B2 tilted circle retained identity");
    check(circularLoaded.saveAs(multiTmp.filePath("tilted-pattern.cadscene"),&error),"B2 save tilted pattern");SceneDocument tilted;
    check(tilted.load(multiTmp.filePath("tilted-pattern.cadscene"),&error)&&tilted.find(retained)->componentPattern71.contains("circular_axis"),"B2 reopen tilted pattern");
    // Source edit and its fixed nested copies must share one commit/undo.
    SceneDocument nested;check(nested.commitEditableMultiLoop70(savedLoops,boundaries,10,SketchPlane{},nested.documentRevisionSerial(),&error),"B4 nested editable source");const auto nestedRoot=nested.parts().first().id;
    check(nested.makeComponent(nestedRoot,"Nested plate",&error)&&nested.addPrimitive(Primitive::Box,{5,5,5},&error),"B4 nested fixture");const auto fixedChild=nested.parts().last().id;
    check(nested.makeComponent(fixedChild,"Fixed fixture",&error)&&nested.translate(fixedChild,50,0,0,&error),"B4 nested fixture placement");
    auto bottomPlane=[&](const QString& id){const auto* p=nested.find(id);int n=0;for(TopExp_Explorer it(p->shape,TopAbs_FACE);it.More();it.Next()){++n;BRepAdaptor_Surface a(TopoDS::Face(it.Current()),true);if(a.GetType()==GeomAbs_Plane&&std::abs(a.Plane().Axis().Direction().Z())>.99&&std::abs(a.Plane().Location().Z())<1e-7)return FaceReference{id,p->geometryToken,n};}return FaceReference{};};
    check(nested.bindRigidPlaneJoint74(bottomPlane(nestedRoot),bottomPlane(fixedChild),nested.documentRevisionSerial(),&error),"B4 nested plane anchor");
    check(nested.reviewRigidSubassemblyPattern74(nestedRoot,2,{150,0,0},nested.documentRevisionSerial(),true,&patternReport,&error)&&nested.parts().size()==4,"B4 nested pattern fixture");
    QStringList nestedFit;QString nestedCopy;for(const auto& p:nested.parts()){nestedFit<<p.id;if(p.subassemblyPattern74.value("member").toString()==nestedRoot)nestedCopy=p.id;}
    check(!nestedCopy.isEmpty(),"B4 identify nested source copy");const auto nestedToken=nested.find(nestedCopy)->geometryToken;const auto nestedRev=nested.documentRevisionSerial();
    check(nested.reviewEditableMultiLoop70(nestedRoot,savedLoops,boundaries,12,SketchPlane{},nestedRev,true,&output,&changed,&error,{},nullptr,nullptr,noManual,approve,false,nestedFit,0,true,true)&&changed.contains(nestedCopy)&&nested.find(nestedCopy)->geometryToken!=nestedToken,"B4 coordinated nested refresh preserves copy identity");
    check(nested.undo()&&nested.find(nestedCopy)->geometryToken==nestedToken&&nested.redo(),"B4 nested refresh single undo");
    auto circle=[](double x,double z,double r){return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(x,0,z),gp_Dir(0,0,1)),r)).Edge()).Wire();};
    auto section=[&](double z){BRepBuilderAPI_MakeFace face(circle(0,z,15));auto a=circle(-5,z,2),b=circle(5,z,2);a.Reverse();b.Reverse();face.Add(a);face.Add(b);return face.Face();};
    SceneDocument loft;check(loft.addSurfaceBody("First",section(0),&error)&&loft.addSurfaceBody("Second",section(20),&error),"S60 two-bore loft fixture");request={};request.operation=ProfileOperation54::Loft;for(const auto& q:loft.parts())request.sections.append({q.id,q.geometryToken,1});check(!loft.buildProfileSolid54(request,&output,&error),"S60 explicit correspondence required");request.innerLoopOrder={{1,1},{1,2}};check(!loft.buildProfileSolid54(request,&output,&error),"S60 duplicate correspondence rejects");request.innerLoopOrder={{1,2},{1,2}};check(loft.buildProfileSolid54(request,&output,&error)&&std::abs(volume(output)-20*217*std::acos(-1.))<1e-3,"S60 two-bore loft volume");
    exportUiFixture65(loft,"two_bore_loft",request);
}

void mechanicalGeometry63(){
    using namespace cad;QString error;TopoDS_Shape output;auto volume=[](const TopoDS_Shape& shape){GProp_GProps p;BRepGProp::VolumeProperties(shape,p);return p.Mass();};
    SceneDocument d;check(d.addPrimitive(Primitive::Box,{60,40,12},&error),"S63 fixture");auto top=[&](){const auto& p=d.parts().first();int i=0;for(TopExp_Explorer it(p.shape,TopAbs_FACE);it.More();it.Next()){++i;BRepAdaptor_Surface f(TopoDS::Face(it.Current()),true);if(f.GetType()==GeomAbs_Plane&&std::abs(f.Plane().Axis().Direction().Z())>.99&&std::abs(f.Plane().Location().Z()-12)<1e-6)return FaceReference{p.id,p.geometryToken,i};}return FaceReference{};};
    const auto face=top();check(!face.partId.isEmpty(),"S63 top face");const auto rev=d.documentRevisionSerial();const auto pi=std::acos(-1.);
    QVector<QVector<double>> rows={{10,10,12,4,5,1,8,2},{30,10,12,4,5,2,8,90},{45,25,12,6,5,0,0,0}};
    check(d.buildFastenerBatch63(face,rows,1,&output,&error)&&std::abs(volume(output)-(28800-(44+92./3+45)*pi))<1e-3,"S63 mixed blind fastener volumes");
    check(!d.buildFastenerBatch63(face,{{1,1,12,4,5,1,8,2}},1,&output,&error),"S63 head boundary rejects");
    check(!d.buildFastenerBatch63(face,{{10,10,12,4,5,1,8,2},{17,10,12,4,5,1,8,2}},1,&output,&error),"S63 head web rejects");
    check(!d.commitFastenerBatch63(face,rows,1,rev+1,&error),"S63 stale review rejects");
    check(d.commitFastenerBatch63(face,rows,1,rev,&error)&&d.parts().first().id==face.partId,"S63 atomic batch identity");
    const auto trimmed=top();check(!d.buildFastenerBatch63(trimmed,{{14,10,12,2,2,0,0,0}},1,&output,&error),"S63 existing cutout boundary rejects");check(d.buildFastenerBatch63(trimmed,{{45,10,12,2,3,0,0,0}},1,&output,&error),"S63 trimmed face accepts clear fastener");
    check(d.undo()&&std::abs(volume(d.parts().first().shape)-28800)<1e-3,"S63 undo whole batch");const auto blank=top();QVector<QVector<double>> vertices;check(d.planarFaceOutline60(blank,&vertices,&error),"S63 edge outline");const double width=std::hypot(vertices[1][0]-vertices[0][0],vertices[1][1]-vertices[0][1]);
    check(d.buildEdgeFlange63(blank,1,1.5,2,15,90,&output,&error)&&std::abs(volume(output)-(2400*1.5+width*(22.5+pi/2*1.5*2.75)))<1e-3,"S63 exact flange volume");
    const auto r=d.documentRevisionSerial();check(!d.commitEdgeFlange63(blank,1,1.5,2,15,90,r+1,&error),"S63 stale flange review");check(d.commitEdgeFlange63(blank,1,1.5,2,15,90,r,&error)&&d.parts().size()==2&&d.undo()&&d.parts().size()==1,"S63 detached flange atomic undo");
}

void profileHistory61(){
    using namespace cad;QString error;TopoDS_Shape output;
    auto volume=[](const TopoDS_Shape& shape){GProp_GProps g;BRepGProp::VolumeProperties(shape,g);return g.Mass();};
    SceneDocument d;check(d.addParametricRectangularExtrusion(20,10,5,&error),"S61 source fixture");
    const auto source=d.parts().first();FaceReference bottom;int index=0;
    for(TopExp_Explorer ex(source.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++index;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99&&std::abs(surf.Plane().Location().Z())<1e-6)bottom={source.id,source.geometryToken,index};
    }
    check(!bottom.partId.isEmpty(),"S61 planar source");
    ProfileSolidRequest54 request;request.sections={bottom};request.z=-2;
    check(d.commitProfileSolid54(request,d.documentRevisionSerial(),&error,true),"S61 tracked creation");
    const auto result=d.parts().last();check(d.trackedProfileCurrent61(result.id,&error)&&std::abs(volume(result.shape)-400)<1e-4,"S61 identity and volume");
    QStringList impact;check(d.linkedBodyImpact(source.id,&impact,&error)&&impact.contains(result.id),"S61 real graph impact");
    check(!d.erase(source.id,&error),"S61 protected source deletion");
    const auto revision=d.documentRevisionSerial();request.z=-3;
    check(d.reviewTrackedProfile61(result.id,request,revision,false,&output,&error)&&std::abs(volume(output)-600)<1e-4&&d.documentRevisionSerial()==revision,"S61 detached preview");
    check(!d.reviewTrackedProfile61(result.id,request,revision+1,true,nullptr,&error),"S61 stale approval rejected");
    check(d.reviewTrackedProfile61(result.id,request,revision,true,nullptr,&error)&&std::abs(volume(d.find(result.id)->shape)-600)<1e-4,"S61 same body editable result");
    check(d.undo()&&d.find(result.id)->geometryToken==result.geometryToken&&d.redo(),"S61 undo redo");
    const auto unchangedRevision=d.documentRevisionSerial();const auto unchangedToken=d.find(result.id)->geometryToken;
    check(d.reviewTrackedProfile61(result.id,request,unchangedRevision,true,nullptr,&error)&&d.documentRevisionSerial()==unchangedRevision&&d.find(result.id)->geometryToken==unchangedToken,"S69 unchanged edit preserves revision and geometry token");
    const auto beforeDepth=d.find(result.id)->geometryToken;
    check(d.setNamedParameter(source.id,"depth",8,&error)&&d.trackedProfileCurrent61(result.id,&error)&&d.find(result.id)->geometryToken!=beforeDepth&&std::abs(volume(d.find(result.id)->shape)-600)<1e-4,"S61 unchanged face recovered and dependent rebuilt");
    const auto blocked=d.documentRevisionSerial();const auto token=d.find(source.id)->geometryToken;
    check(!d.setNamedParameter(source.id,"width",25,&error)&&d.documentRevisionSerial()==blocked&&d.find(source.id)->geometryToken==token,"S61 changed face rolls back upstream edit");
    ProfileSolidRequest54 saved;QString outputToken;check(profile61::decode(d.find(result.id)->profileFeature61,result.id,&outputToken,&saved,&error),"S61 persisted definition read");
    saved.sections={{result.id,d.find(result.id)->geometryToken,1}};
    check(!d.reviewTrackedProfile61(result.id,saved,blocked,true,nullptr,&error)&&d.documentRevisionSerial()==blocked,"S61 self dependency rejected");
    QTemporaryDir tmp;check(tmp.isValid()&&d.saveAs(tmp.filePath("tracked.cadscene"),&error),"S61 save verified geometry");
    SceneDocument reopened;check(reopened.load(tmp.filePath("tracked.cadscene"),&error)&&reopened.trackedProfileCurrent61(result.id,&error),"S61 reopen tracked geometry");
    QFile file(tmp.filePath("tracked.cadscene"));check(file.open(QIODevice::ReadOnly),"S61 read serialized fixture");auto root=QJsonDocument::fromJson(file.readAll()).object();file.close();auto parts=root.value("parts").toArray();auto corrupt=parts[1].toObject();auto record=corrupt.value("profile_feature_61").toObject();record.insert("owner",source.id);corrupt.insert("profile_feature_61",record);parts[1]=corrupt;root.insert("parts",parts);
    QFile bad(tmp.filePath("corrupt.cadscene"));check(bad.open(QIODevice::WriteOnly),"S61 write corruption fixture");bad.write(QJsonDocument(root).toJson());bad.close();
    check(!reopened.load(bad.fileName(),&error)&&reopened.trackedProfileCurrent61(result.id,&error),"S61 corrupted owner rejected transactionally");
    check(reopened.detachTrackedProfile61(result.id,reopened.documentRevisionSerial(),&error)&&reopened.find(result.id)->profileFeature61.isEmpty()&&reopened.setNamedParameter(source.id,"width",25,&error),"S61 detach releases source constraint");
    check(d.addParametricRectangularExtrusion(30,10,5,&error),"A2 replacement source fixture");
    const auto replacement=d.parts().last();FaceReference replacementBottom;int faceNumber=0;
    for(TopExp_Explorer ex(replacement.shape,TopAbs_FACE);ex.More();ex.Next()){
        ++faceNumber;BRepAdaptor_Surface surf(TopoDS::Face(ex.Current()),true);
        if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.99&&std::abs(surf.Plane().Location().Z())<1e-6)replacementBottom={replacement.id,replacement.geometryToken,faceNumber};
    }
    check(!replacementBottom.partId.isEmpty(),"A2 replacement exact face");
    check(profile61::decode(d.find(result.id)->profileFeature61,result.id,&outputToken,&saved,&error),"A2 prior tracked definition");
    saved.sections={replacementBottom};const auto replacementRevision=d.documentRevisionSerial();const auto priorResultToken=d.find(result.id)->geometryToken;
    check(d.reviewTrackedProfile61(result.id,saved,replacementRevision,false,&output,&error)&&std::abs(volume(output)-900)<1e-4&&d.find(result.id)->geometryToken==priorResultToken,"A2 replacement preview leaves existing result unchanged");
    check(d.reviewTrackedProfile61(result.id,saved,replacementRevision,true,nullptr,&error)&&d.trackedProfileCurrent61(result.id,&error)&&d.find(result.id)->geometryToken!=priorResultToken,"A2 replacement commit retains result identity");
    check(d.undo()&&d.find(result.id)->geometryToken==priorResultToken&&d.redo(),"A2 replacement undo redo");
    check(d.saveAs(tmp.filePath("rebound.cadscene"),&error)&&reopened.load(tmp.filePath("rebound.cadscene"),&error)&&reopened.trackedProfileCurrent61(result.id,&error),"A2 replacement reopen current");

}

void sweepPathRecovery68(){
    using namespace cad;QString error;SceneDocument d;
    check(d.addParametricRectangularExtrusion(20,10,5,&error),"S68 parametric path fixture");const auto pathBody=d.parts().first();
    EdgeReference path;gp_Pnt start,finish;int index=0;
    for(TopExp_Explorer it(pathBody.shape,TopAbs_EDGE);it.More();it.Next()){
        ++index;auto edge=TopoDS::Edge(it.Current());edge.Orientation(TopAbs_FORWARD);TopoDS_Vertex a,b;TopExp::Vertices(edge,a,b,true);if(a.IsNull()||b.IsNull())continue;
        const auto p=BRep_Tool::Pnt(a),q=BRep_Tool::Pnt(b);if(std::abs(p.Z())<1e-7&&std::abs(q.Z())<1e-7&&std::abs(p.X()-q.X())>19.99){path={pathBody.id,pathBody.geometryToken,index};start=p;finish=q;break;}
    }
    check(!path.partId.isEmpty(),"S68 bottom straight path");
    const auto profile=BRepBuilderAPI_MakeFace(gp_Pln(start,gp_Dir(1,0,0)),-1,1,-1,1).Face();
    check(d.addSurfaceBody("Sweep section",profile,&error),"S68 separate perpendicular section");const auto section=d.parts().last();
    ProfileSolidRequest54 request;request.operation=ProfileOperation54::Sweep;request.sections={{section.id,section.geometryToken,1}};request.path={path};
    check(d.commitProfileSolid54(request,d.documentRevisionSerial(),&error,true),"S68 tracked straight sweep");const auto result=d.parts().last();
    check(d.setNamedParameter(pathBody.id,"depth",8,&error)&&d.trackedProfileCurrent61(result.id,&error)&&d.find(result.id)->geometryToken!=result.geometryToken,"S68 unchanged straight edge revision recovered");
    GProp_GProps props;BRepGProp::VolumeProperties(d.find(result.id)->shape,props);check(std::abs(props.Mass()-4*start.Distance(finish))<1e-4,"S68 sweep volume preserved");
    const auto revision=d.documentRevisionSerial();const auto prior=d.find(pathBody.id)->geometryToken;
    check(!d.setNamedParameter(pathBody.id,"width",25,&error)&&d.documentRevisionSerial()==revision&&d.find(pathBody.id)->geometryToken==prior,"S68 changed path rolls back source edit");
    QTemporaryDir tmp;check(tmp.isValid()&&d.saveAs(tmp.filePath("straight-path.cadscene"),&error),"S68 save rebound sweep");SceneDocument reopened;check(reopened.load(tmp.filePath("straight-path.cadscene"),&error)&&reopened.trackedProfileCurrent61(result.id,&error),"S68 reopen rebound sweep");
}

void externalRevision62(){
    using namespace cad;QString error,report;QTemporaryDir tmp;check(tmp.isValid(),"S62 fixture directory");
    auto pack=[&](double width,const QString& version,const QString& author=QStringLiteral("Workshop")){
        SceneDocument source;check(source.addParametricRectangularExtrusion(width,10,5,&error),"S62 source fixture");
        const auto path=tmp.filePath(QUuid::createUuid().toString(QUuid::WithoutBraces)+".cadscene");
        check(source.saveAs(path,&error),"S62 save source");QByteArray scene,bytes;
        check(package53::readBounded(path,package53::MaxPayload,&scene,&error)&&package53::encode({{"Mount",author,version,"Shared for testing"},scene},&bytes,&error),"S62 encode package");return bytes;
    };
    const auto original=pack(20,"1"),next=pack(25,"2"),wide=pack(50,"3"),narrow=pack(18,"4"),wrong=pack(20,"1","Other"),conflict=pack(25,"1");
    SceneDocument d;auto insert=[&](const QByteArray& bytes,double x,bool commit){return d.reviewExternalComponentInsert62(bytes,x,0,0,0,d.documentRevisionSerial(),commit,&report,&error);};
    const auto emptyRev=d.documentRevisionSerial();check(insert(original,0,false)&&d.parts().isEmpty()&&d.documentRevisionSerial()==emptyRev,"S62 detached insert review");
    check(insert(original,0,true)&&insert(original,35,true)&&d.parts().size()==2,"S62 two bound instances");
    const auto a=d.parts().first(),b=d.parts().last();check(a.componentDefinitionId==b.componentDefinitionId&&a.occurrenceId!=b.occurrenceId,"S62 shared definition independent identities");
    const auto rev=d.documentRevisionSerial();check(!insert(original,0,true)&&!insert(next,70,true)&&d.documentRevisionSerial()==rev,"S62 insertion overlap and wrong revision rejected");
    check(!d.duplicate(a.id,100,0,0,&error),"S62 legacy duplication guarded");
    auto update=[&](const QByteArray& before,const QByteArray& after,bool commit){return d.reviewExternalComponentUpdate62(a.id,before,after,d.documentRevisionSerial(),commit,&report,&error);};
    check(!update(wrong,next,true)&&!update(original,conflict,true)&&!update(original,wide,true)&&d.documentRevisionSerial()==rev,"S62 family conflict and overlap rollback");
    check(d.translate(b.id,5,0,0,&error),"S62 instance moved independently");
    const auto moved=d.documentRevisionSerial();check(update(original,next,false)&&d.documentRevisionSerial()==moved&&d.find(a.id)->geometryToken==a.geometryToken,"S62 detached revision review");
    check(!d.reviewExternalComponentUpdate62(a.id,original,next,moved+1,true,&report,&error),"S62 stale approval rejected");
    check(update(original,next,true)&&d.find(a.id)->occurrenceId==a.occurrenceId&&d.find(b.id)->placementX==40&&d.find(a.id)->externalComponent62.value("version").toString()=="2","S62 all occurrences adopted atomically");
    GProp_GProps props;BRepGProp::VolumeProperties(d.find(b.id)->shape,props);check(std::abs(props.Mass()-1250)<1e-4,"S62 revised solid volume");
    check(d.undo()&&d.find(a.id)->externalComponent62.value("version").toString()=="1"&&d.redo(),"S62 revision undo redo");
    const auto path=tmp.filePath("bound.cadscene");check(d.saveAs(path,&error),"S62 persisted binding save");SceneDocument reopened;check(reopened.load(path,&error)&&reopened.find(b.id)->externalComponent62==d.find(b.id)->externalComponent62,"S62 persisted binding reopen");
    QFile file(path);check(file.open(QIODevice::ReadOnly),"S62 read persisted binding");auto root=QJsonDocument::fromJson(file.readAll()).object();file.close();auto parts=root.value("parts").toArray();auto item=parts[1].toObject();item.remove("external_component_62");parts[1]=item;root.insert("parts",parts);
    QFile corrupt(tmp.filePath("mixed.cadscene"));check(corrupt.open(QIODevice::WriteOnly),"S62 corrupt fixture");corrupt.write(QJsonDocument(root).toJson());corrupt.close();check(!reopened.load(corrupt.fileName(),&error)&&reopened.parts().size()==2,"S62 mixed binding rejected transactionally");
    check(reopened.scale(a.id,1.1,&error),"S62 local divergence fixture");const auto diverged=reopened.documentRevisionSerial();
    check(!reopened.reviewExternalComponentUpdate62(a.id,next,narrow,diverged,true,&report,&error)&&error.contains("diverged")&&reopened.documentRevisionSerial()==diverged,"S62 local divergence rejected");
    check(reopened.undo(),"S62 restore original local solid");
    check(reopened.detachExternalComponentFamily62(a.id,reopened.documentRevisionSerial(),&error)&&reopened.find(a.id)->externalComponent62.isEmpty()&&reopened.find(b.id)->externalComponent62.isEmpty(),"S62 detach whole family");
}

void assemblyClosure71(){
    using namespace cad;SceneDocument d;QString error,report;
    auto cylinder=[&](const QString& name,double radius,double x,double z){check(d.addPrimitive(Primitive::Cylinder,{radius,10},&error),"A4 cylinder solid");const auto id=d.parts().last().id;check(d.makeComponent(id,name,&error)&&d.translate(id,x,0,z,&error),"A4 cylinder placement");return id;};
    auto cylindrical=[&](const QString& id){const auto* p=d.find(id);int i=0;for(TopExp_Explorer it(p->shape,TopAbs_FACE);it.More();it.Next()){++i;if(BRepAdaptor_Surface(TopoDS::Face(it.Current()),true).GetType()==GeomAbs_Cylinder)return FaceReference{id,p->geometryToken,i};}return FaceReference{};};
    const auto shaft=cylinder("Shaft",5,0,0),bearing=cylinder("Bearing journal",6,0,20);
    auto rev=d.documentRevisionSerial();check(!d.bindCylinderJoint71(cylindrical(shaft),cylindrical(bearing),-90,90,rev+1,&error),"A4 stale cylindrical binding rejected");
    check(d.bindCylinderJoint71(cylindrical(shaft),cylindrical(bearing),-90,90,rev,&error)&&d.validateCylinderJointAnchors71(&error),"A4 persist coaxial analytic witnesses");
    check(d.driveRevoluteJoint(bearing,30,&error)&&d.validateCylinderJointAnchors71(&error),"A4 cylinder witness follows driven pose");
    check(d.bindCylinderJoint71(cylindrical(shaft),cylindrical(bearing),-90,90,d.documentRevisionSerial(),&error)&&d.find(bearing)->jointAngleDegrees==30,"A4 same-line reassociation at nonzero pose");
    QTemporaryDir tmp;check(tmp.isValid()&&d.saveAs(tmp.filePath("anchors.cadscene"),&error),"A4 anchor save");SceneDocument loaded;check(loaded.load(tmp.filePath("anchors.cadscene"),&error)&&loaded.validateCylinderJointAnchors71(&error)&&loaded.find(bearing)->jointChildCylinderRadius71==6,"A4 anchor reopen");
    const auto gear=cylinder("Follower",10,60,20);check(d.addRevoluteJoint(shaft,gear,60,0,20,0,0,1,-180,180,&error),"A4 follower joint");rev=d.documentRevisionSerial();
    check(!d.reviewExternalGearPair71(bearing,gear,20,40,1,.01,rev,true,&report,&error)&&!d.hasMotionLinks64(),"A4 wrong pitch distance blocked");
    check(d.reviewExternalGearPair71(bearing,gear,20,40,2,.01,rev,false,&report,&error)&&d.documentRevisionSerial()==rev&&!d.hasMotionLinks64(),"A4 nominal gear preview");
    check(d.reviewExternalGearPair71(bearing,gear,20,40,2,.01,rev,true,&report,&error)&&d.hasMotionLinks64(),"A4 persist nominal gear ratio");QVector<SceneDocument::TrackRatio47> links;check(d.readMotionLinks64(&links,&error)&&links.size()==1&&links.first().ratio==-.5&&links.first().leaderAnchor==30,"A4 gear ratio and current-angle anchors");check(links.first().nominalGeometry74.value("module").toDouble()==2&&links.first().nominalGeometry74.value("follower_teeth").toInt()==40,"B3 persistent gear definition");
    check(d.setJointMotionKeyframes(bearing,{{0,30},{2,50}},&error)&&d.setJointMotionKeyframes(gear,{{0,0},{2,-10}},&error),"AB consistent linked tracks");
    check(d.reviewAdaptiveMotionClearance75(0,2,3,9,0,1,&report,&error)&&report.contains("saved absolute transmission links verified"),"AB linked adaptive clearance");
    exportAbFixture77(d,"linked_motion",{{"end",2}});
    check(d.setJointMotionKeyframes(gear,{{0,0},{2,-9}},&error)&&!d.reviewAdaptiveMotionClearance75(0,2,3,9,0,1,&report,&error),"AB inconsistent linked tracks blocked");
    check(d.setJointMotionKeyframes(gear,{{0,0},{2,-10}},&error),"AB restore link track");
    const auto rack=cylinder("Rack placeholder solid",3,100,20);check(d.addPrismaticJoint(shaft,rack,1,0,0,-100,100,&error),"B1 rack travel joint");d.clearMotionLinks64();rev=d.documentRevisionSerial();
    check(!d.reviewRackPinion72(bearing,rack,20,2,.01,{0,21,0},rev,true,&report,&error)&&d.documentRevisionSerial()==rev,"B1 invalid pitch offset rollback");
    check(d.reviewRackPinion72(bearing,rack,20,2,.01,{0,20,0},rev,false,&report,&error)&&!d.hasMotionLinks64(),"B1 rack preview");
    check(d.reviewRackPinion72(bearing,rack,20,2,.01,{0,20,0},rev,true,&report,&error)&&d.readMotionLinks64(&links,&error)&&links.size()==1&&std::abs(links.first().ratio+20*std::acos(-1.)/180)<1e-12,"B1 rack signed travel and saved link");
    d.clearMotionLinks64();const auto guide=cylinder("Sliding guide",4,0,60);rev=d.documentRevisionSerial();
    check(!d.bindCylinderJoint71(cylindrical(shaft),cylindrical(guide),-20,20,rev+1,&error,true),"B2 stale prismatic guide rollback");
    check(d.bindCylinderJoint71(cylindrical(shaft),cylindrical(guide),-20,20,rev,&error,true)&&d.find(guide)->assemblyJointType=="Prismatic","B2 cylindrical prismatic guide");
    check(d.drivePrismaticJoint(guide,10,&error)&&d.validateCylinderJointAnchors71(&error),"B2 axial travel retains witness");
    check(d.bindCylinderJoint71(cylindrical(shaft),cylindrical(guide),-20,20,d.documentRevisionSerial(),&error,true)&&d.find(guide)->jointTranslationMm==10,"B2 guide reassociation preserves travel");
    check(d.saveAs(tmp.filePath("guide.cadscene"),&error),"B2 guide save");SceneDocument guideLoaded;check(guideLoaded.load(tmp.filePath("guide.cadscene"),&error)&&guideLoaded.validateCylinderJointAnchors71(&error)&&guideLoaded.find(guide)->jointTranslationMm==10,"B2 guide reopen");


}

void rigidSubassembly74(){
    using namespace cad; SceneDocument d; QString error,report;
    auto box=[&](const QString& name,double z){check(d.addPrimitive(Primitive::Box,{10,10,10},&error),"B3 fixed member geometry");const auto id=d.parts().last().id;check(d.makeComponent(id,name,&error)&&d.translate(id,0,0,z,&error),"B3 fixed member placement");return id;};
    const auto root=box("Base",0), child=box("Middle",10), leaf=box("Top",20);
    auto plane=[&](const QString& id,double z){const auto* p=d.find(id);int i=0;for(TopExp_Explorer it(p->shape,TopAbs_FACE);it.More();it.Next()){++i;BRepAdaptor_Surface surf(TopoDS::Face(it.Current()),true);if(surf.GetType()==GeomAbs_Plane){const auto pl=surf.Plane();if(std::abs(pl.Axis().Direction().Z())>0.999999&&std::abs(pl.Location().Z()-z)<1e-7)return FaceReference{id,p->geometryToken,i};}}return FaceReference{};};
    // Match the shared plane by enumerating current face locations, not an assumed box origin.
    FaceReference a,b;const auto* rp=d.find(root);int i=0;for(TopExp_Explorer it(rp->shape,TopAbs_FACE);it.More();it.Next()){++i;BRepAdaptor_Surface surf(TopoDS::Face(it.Current()),true);if(surf.GetType()==GeomAbs_Plane&&std::abs(surf.Plane().Axis().Direction().Z())>.999999){auto candidate=plane(child,surf.Plane().Location().Z());if(!candidate.partId.isEmpty()){a={root,rp->geometryToken,i};b=candidate;break;}}}
    check(!a.partId.isEmpty()&&d.bindRigidPlaneJoint74(a,b,d.documentRevisionSerial(),&error)&&d.find(child)->jointPlaneAnchor74,"B3 rigid planar witness");
    check(d.addRigidJoint(child,leaf,&error),"B3 nested fixed tree");
    exportAbFixture77(d,"nested_tree",{{"root",root}});
    auto rev=d.documentRevisionSerial();check(d.reviewRigidSubassemblyPattern74(root,3,{100,0,0},rev,false,&report,&error)&&d.parts().size()==3&&d.documentRevisionSerial()==rev,"B3 subassembly detached preview");
    check(d.reviewRigidSubassemblyPattern74(root,3,{100,0,0},rev,true,&report,&error)&&d.parts().size()==9&&d.validateCylinderJointAnchors71(&error),"B3 fixed tree pattern");
    QStringList ids;for(const auto& p:d.parts())ids<<p.id;
    QTemporaryDir tmp;check(tmp.isValid()&&d.saveAs(tmp.filePath("nested.cadscene"),&error),"B3 pattern save");SceneDocument restored;check(restored.load(tmp.filePath("nested.cadscene"),&error)&&restored.parts().size()==9&&restored.validateCylinderJointAnchors71(&error),"B3 pattern reopen");
    rev=restored.documentRevisionSerial();check(!restored.reviewRigidSubassemblyPattern74(root,3,{1,0,0},rev,true,&report,&error)&&restored.documentRevisionSerial()==rev,"B3 overlap rollback");
    check(restored.reviewRigidSubassemblyPattern74(root,3,{150,0,0},rev,true,&report,&error),"B3 fixed tree refresh");QStringList after;for(const auto& p:restored.parts())after<<p.id;check(ids==after,"B3 retain all occurrence identities");
    rev=restored.documentRevisionSerial();check(restored.reviewRigidSubassemblyPattern74(root,4,{150,0,0},rev,false,&report,&error)&&restored.parts().size()==9&&restored.documentRevisionSerial()==rev,"B4 nested growth preview");
    check(restored.reviewRigidSubassemblyPattern74(root,4,{150,0,0},rev,true,&report,&error)&&restored.parts().size()==12,"B4 nested pattern grow");
    for(const auto& id:ids)check(restored.find(id)!=nullptr,"B4 preserved retained occurrence ID");
    check(restored.reviewRigidSubassemblyPattern74(root,2,{150,0,0},restored.documentRevisionSerial(),true,&report,&error)&&restored.parts().size()==6,"B4 nested pattern shrink");
    check(restored.undo()&&restored.parts().size()==12&&restored.redo()&&restored.parts().size()==6,"B4 pattern resize undo redo");
    check(restored.saveAs(tmp.filePath("resized.cadscene"),&error),"B4 resized save");SceneDocument resized;check(resized.load(tmp.filePath("resized.cadscene"),&error)&&resized.parts().size()==6,"B4 resized reopen");
    const QVector<double> circular{100,0,0,90,0,1,1};
    QStringList beforeCircular;for(const auto& p:restored.parts())beforeCircular<<p.id;
    check(restored.reviewRigidSubassemblyPattern74(root,2,circular,restored.documentRevisionSerial(),true,&report,&error)&&restored.validateCylinderJointAnchors71(&error),"B5 tilted circular subassembly refresh");
    for(const auto& id:beforeCircular)check(restored.find(id)!=nullptr,"B5 circular refresh retains occurrence IDs");
    check(restored.reviewRigidSubassemblyPattern74(root,3,circular,restored.documentRevisionSerial(),true,&report,&error)&&restored.parts().size()==9,"B5 circular subassembly growth");
    check(restored.saveAs(tmp.filePath("circular.cadscene"),&error),"B5 circular save");SceneDocument circularReopen;check(circularReopen.load(tmp.filePath("circular.cadscene"),&error)&&circularReopen.parts().size()==9&&circularReopen.validateCylinderJointAnchors71(&error),"B5 circular reopen");
    const auto circRev=restored.documentRevisionSerial();check(!restored.reviewRigidSubassemblyPattern74(root,3,{100,0,0,180,0,0,1},circRev,true,&report,&error)&&restored.documentRevisionSerial()==circRev,"B5 duplicate angular placement rejected");
    check(restored.reviewRigidSubassemblyPattern74(root,2,circular,restored.documentRevisionSerial(),true,&report,&error),"B5 circular shrink");
    check(restored.detachRigidSubassemblyPattern74(root,restored.documentRevisionSerial(),&error)&&restored.parts().size()==6,"B3 explicit detach retains geometry");
}

void liveCylinderBinding76(){
    using namespace cad;SceneDocument d;QString error,report;
    auto cylinder=[&](const QString& name,double z){check(d.addPrimitive(Primitive::Cylinder,{3,5},&error),"B5 cylinder geometry");const auto id=d.parts().last().id;check(d.makeComponent(id,name,&error)&&d.translate(id,30,10,z,&error),"B5 cylinder placement");return id;};
    const auto root=cylinder("Live fixed",0),child=cylinder("Live rotating",20);
    SceneDocument::ArticulatedNetworkJoint joint;joint.parentBodyId=root;joint.childBodyId=child;joint.kind=articulated::JointKind::Revolute;joint.axis={0,0,1};joint.pivot={30,10,0};joint.minimum=-1;joint.maximum=1;joint.initial=.3;
    check(d.setLiveArticulatedNetwork(root,{joint},&error),"B5 non-origin pivot graph");
    auto face=[&](const QString& id){const auto* p=d.find(id);int n=0;for(TopExp_Explorer f(p->shape,TopAbs_FACE);f.More();f.Next())if(++n&&BRepAdaptor_Surface(TopoDS::Face(f.Current()),true).GetType()==GeomAbs_Cylinder)return FaceReference{id,p->geometryToken,n};return FaceReference{};};
    exportAbFixture77(d,"live_cylinder",{{"parent_face",face(root).faceIndex},{"child_face",face(child).faceIndex}});
    const auto rev=d.documentRevisionSerial();QMap<int,QPair<FaceReference,FaceReference>> edits;edits.insert(0,qMakePair(face(root),face(child)));
    check(d.reviewLiveCylinderReassociation76(edits,0,rev,false,&report,&error)&&d.documentRevisionSerial()==rev,"B5 detached live geometry review");
    check(d.reviewLiveCylinderReassociation76(edits,0,rev,true,&report,&error)&&d.liveArticulatedJointDefinitions().first().parentRadius76==3,"B5 live cylinder binding at nonzero coordinate");
    check(d.updateLiveArticulatedJointCoordinate(0,.7,&error),"B5 bound pivot drive validates cylinders");
    const auto* moved=d.find(child);check(moved&&std::abs(moved->placementX-30)<1e-5&&std::abs(moved->placementY-10)<1e-5,"B5 actual offset pivot preserved");
    QTemporaryDir tmp;check(tmp.isValid()&&d.saveAs(tmp.filePath("live-pivot.cadscene"),&error),"B5 live pivot save");SceneDocument loaded;check(loaded.load(tmp.filePath("live-pivot.cadscene"),&error)&&loaded.liveArticulatedJointDefinitions().first().parentRadius76==3&&loaded.updateLiveArticulatedJointCoordinate(0,.4,&error),"B5 live pivot reopen and drive");
    const auto old=loaded.documentRevisionSerial();check(!loaded.reviewLiveCylinderReassociation76(edits,0,old,true,&report,&error)&&loaded.documentRevisionSerial()==old,"B5 stale geometry token rollback");
}
void run(){
    boundaryFixture77();
    liveCylinderBinding76();
    rigidSubassembly74();
    assemblyClosure71();
    externalRevision62();
    profileHistory61();
    sweepPathRecovery68();
    engineering60();
    mechanicalGeometry63();
    profileClosure55();
    profileSolids54();
    modelReuse53();
    foundations49();
    gapClosure48();
    assemblyComposition47();
    structuralMembers41();
    indexedConveyor46();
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
    const auto adaptiveRevision=multi.documentRevisionSerial();QString adaptiveLive;
    check(multi.reviewAdaptiveLiveClearance75(both,3,9,0,1,true,&adaptiveLive,&error)&&adaptiveLive.contains("Adaptive live network path")&&adaptiveLive.contains("no continuous proof")&&multi.documentRevisionSerial()==adaptiveRevision&&multi.find(chain[2])->geometryToken==originalSecond,"B4 adaptive live graph scan read-only");
    const auto oldAdaptiveLive=adaptiveLive;check(!multi.reviewAdaptiveLiveClearance75({{90,3}},3,9,0,1,true,&adaptiveLive,&error)&&adaptiveLive==oldAdaptiveLive,"B4 invalid adaptive live target preserves report");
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
