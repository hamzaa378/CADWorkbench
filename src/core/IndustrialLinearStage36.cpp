#include "SceneDocument.h"
#include "ExternalComponent62.h"
#include <QTemporaryDir>
#include "IndustrialLinearStage36.h"
#include "CartesianMachine37.h"
#include "IndustrialRobot38.h"
#include "BridgeGantry40.h"
#include "IndustrialDesign41.h"
#include "ConveyorMachine46.h"
#include "AssemblyComposition47.h"
#include "MotionRelations49.h"
#include "MotionProject64.h"
#include "RigidPattern64.h"
#include "ComponentPattern71.h"
#include "SubassemblyPattern74.h"
#include "CylinderJointAnchor71.h"
#include <gp_Ax3.hxx>
#include <gp_Ax1.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Trsf.hxx>
#include <QSet>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <Standard_Failure.hxx>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace cad {
namespace {
// Forward declaration for the earlier industrial motion review callers.
bool motionRigidScope47(const SceneDocument& doc, QString* error, const QStringList* explicitMoving = nullptr);
bool transmissionCurrent74(const SceneDocument& doc,const SceneDocument::TrackRatio47& link,QString* error);
double volume36(const TopoDS_Shape& s){if(s.IsNull())return 0;GProp_GProps p;BRepGProp::VolumeProperties(s,p);return p.Mass();}
TopoDS_Shape tool36(const shaft35::Operation& o){
    using K=shaft35::Kind;const gp_Pnt p(o.at.x,o.at.y,o.at.z);
    if(o.kind==K::Box)return BRepPrimAPI_MakeBox(p,o.a,o.b,o.c).Shape();
    if(o.kind==K::CylinderZ||o.kind==K::CylinderX)return BRepPrimAPI_MakeCylinder(gp_Ax2(p,o.kind==K::CylinderX?gp_Dir(1,0,0):gp_Dir(0,0,1)),o.a,o.b).Shape();
    BRepBuilderAPI_MakePolygon polygon;
    for(int i=0;i<6;++i){const double t=std::numbers::pi*i/3;polygon.Add(gp_Pnt(o.at.x+o.a*std::cos(t),o.at.y+o.a*std::sin(t),o.at.z));}
    polygon.Close();return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(polygon.Wire()).Face(),gp_Vec(0,0,o.b)).Shape();
}

// Positive-volume checks at specified poses. Contacts are not treated as overlap.
// Fail closed for a failed narrow-phase operation and cap work on large scenes.
struct PairAudit36 { int candidatePairs=0; int overlaps=0; double maximum=0; QStringList details; };
bool audit36(const QVector<Part>& parts,const QSet<QString>& scope,PairAudit36* out,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!out||scope.isEmpty()||parts.size()>2000)return fail("Invalid nominal interference scope.");
    QVector<Bnd_Box> boxes;boxes.reserve(parts.size());
    for(const auto& p:parts){Bnd_Box b;if(p.shape.IsNull())return fail("A body has no geometry: "+p.name);BRepBndLib::Add(p.shape,b,false);if(b.IsVoid())return fail("A body has invalid bounds: "+p.name);boxes.append(b);}
    PairAudit36 result;
    for(qsizetype i=0;i<parts.size();++i)for(qsizetype j=i+1;j<parts.size();++j){
        const auto& a=parts[i];const auto& b=parts[j];
        if(!scope.contains(a.id)&&!scope.contains(b.id))continue;
        if(boxes[i].IsOut(boxes[j]))continue;
        if(++result.candidatePairs>4000)return fail("Nominal review exceeded 4000 candidate pairs; reduce the scene scope.");
        BRepAlgoAPI_Common common(a.shape,b.shape);common.Build();
        if(!common.IsDone()||common.HasErrors()||common.Shape().IsNull())return fail(QStringLiteral("Interference calculation failed: %1 / %2").arg(a.name,b.name));
        double overlap=0;for(TopExp_Explorer e(common.Shape(),TopAbs_SOLID);e.More();e.Next())overlap+=std::abs(volume36(e.Current()));
        if(!std::isfinite(overlap))return fail("Non-finite interference result.");
        result.maximum=std::max(result.maximum,overlap);
        if(overlap>1e-4){++result.overlaps;if(result.details.size()<100)result.details<<QStringLiteral("%1 / %2: %3 mm^3").arg(a.name,b.name).arg(overlap,0,'g',10);}
    }
    *out=std::move(result);return true;
}
QString summary36(const PairAudit36& a){
    QString s=QStringLiteral("Candidate pairs: %1 | Positive-volume overlaps (>0.0001 mm^3): %2 | Maximum shared volume: %3 mm^3").arg(a.candidatePairs).arg(a.overlaps).arg(a.maximum,0,'g',10);
    if(!a.details.isEmpty())s+=QStringLiteral("\n")+a.details.join('\n');
    if(a.overlaps>a.details.size())s+=QStringLiteral("\nAdditional overlaps omitted from display.");return s;
}
// A revision receipt binds generation to saved body identities and authoritative
// geometry tokens, placement, joints, motion tracks and BOM fields. Appearance,
// material and drawing settings are intentionally preserved across a revision.
QString signature36(const Part& p){
    QJsonArray values{p.id,p.name,p.geometryToken,p.componentDefinitionId,p.componentName,p.occurrenceId,p.partNumber,p.description,p.revision,p.assemblyPath,p.procurementType,p.supplier,p.supplierPartNumber,
        p.placementX,p.placementY,p.placementZ,p.placementRollDegrees,p.placementPitchDegrees,p.placementYawDegrees,p.assemblyJointType,p.assemblyJointParentBodyId,p.jointOriginX,p.jointOriginY,p.jointOriginZ,p.jointAxisX,p.jointAxisY,p.jointAxisZ,p.jointAngleDegrees,p.jointMinimumDegrees,p.jointMaximumDegrees,p.jointTranslationMm,p.jointMinimumMm,p.jointMaximumMm};
    for(const auto& key:p.jointMotionKeyframes)values.append(QJsonArray{key.timeSeconds,key.value});
    return QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(values).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex());
}
QString receiptDigest36(const QJsonObject& object){
    return QString::fromLatin1(QCryptographicHash::hash(QJsonDocument(object).toJson(QJsonDocument::Compact),QCryptographicHash::Sha256).toHex());
}
QJsonObject receipt36(const stage36::Dimensions& d,const QString& label,const QString& revision,stage36::Point origin,const QVector<Part>& members){
    QJsonArray records;for(const auto& p:members)records.append(QJsonObject{{"id",p.id},{"signature",signature36(p)}});
    QJsonObject receipt{{"schema","cad-industrial-stage-36-v1"},{"label",label},{"revision",revision},
        {"origin",QJsonArray{origin.x,origin.y,origin.z}},{"dimensions",QJsonArray{d.length,d.railSpacing,d.railDiameter,d.carriageLength,d.screwDiameter,d.radialClearance,d.toolingPlaten}},{"members",records}};
    receipt.insert("receipt_sha256",receiptDigest36(receipt));return receipt;
}
struct RecipeScope36 { stage36::RecipeInfo info; QStringList ids; };
// Refuse stale or partial recipes, extra occurrences sharing definitions,
// external joint attachments and any custom geometry/history in the module.
// No source replacement is allowed from an approximate name match.
bool resolveRecipe36(const QVector<Part>& parts,const QString& selected,RecipeScope36* out,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!out||selected.isEmpty())return fail("Select an occurrence in a generated linear stage.");
    const Part* root=nullptr;QJsonArray records;
    for(const auto& p:parts){if(p.industrialStageRecipe36.isEmpty())continue;const auto rs=p.industrialStageRecipe36.value("members").toArray();
        bool contains=false;for(const auto& r:rs)if(r.toObject().value("id").toString()==selected)contains=true;
        if(contains){if(root)return fail("Ambiguous stage recipe membership.");root=&p;records=rs;}
    }
    if(!root)return fail("No generated linear-stage recipe covers this occurrence.");
    auto rec=root->industrialStageRecipe36;const auto checksum=rec.take("receipt_sha256").toString();
    if(checksum.size()!=64||checksum!=receiptDigest36(rec))return fail("Generated stage receipt checksum mismatch; no regeneration permitted.");
    const auto dim=rec.value("dimensions").toArray(),origin=rec.value("origin").toArray();
    if(rec.value("schema").toString()!="cad-industrial-stage-36-v1"||dim.size()!=7||origin.size()!=3||!dim[6].isBool())return fail("Invalid stage recipe structure.");
    for(int i=0;i<6;++i)if(!dim[i].isDouble()||!std::isfinite(dim[i].toDouble()))return fail("Invalid stage recipe dimension.");
    for(int i=0;i<3;++i)if(!origin[i].isDouble()||!std::isfinite(origin[i].toDouble())||std::abs(origin[i].toDouble())>100000)return fail("Invalid stage recipe origin.");
    stage36::Dimensions d{dim[0].toDouble(),dim[1].toDouble(),dim[2].toDouble(),dim[3].toDouble(),dim[4].toDouble(),dim[5].toDouble(),dim[6].toBool()};
    stage36::Layout plan;std::string why;if(!stage36::make(d,&plan,&why)||records.size()!=static_cast<qsizetype>(plan.bodies.size()))return fail("Invalid recipe dimensions or incomplete role inventory.");
    const QString label=rec.value("label").toString(),revision=rec.value("revision").toString();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch()||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(revision).hasMatch())return fail("Invalid stage recipe identity or revision.");
    RecipeScope36 result;result.info={d,label.toStdString(),revision.toStdString(),{origin[0].toDouble(),origin[1].toDouble(),origin[2].toDouble()}};
    QSet<QString> ids,defs;QMap<int,QString> definitions;
    for(qsizetype i=0;i<records.size();++i){
        const auto row=records[i].toObject();const QString id=row.value("id").toString();
        const auto it=std::find_if(parts.cbegin(),parts.cend(),[&](const Part& p){return p.id==id;});
        if(id.isEmpty()||ids.contains(id)||it==parts.cend()||(i==0&&id!=root->id))return fail("Generated stage occurrence is missing or duplicated.");
        const auto& p=*it;const auto& role=plan.bodies[static_cast<std::size_t>(i)];
        if(signature36(p)!=row.value("signature").toString()||p.name!=label+" - "+QString::fromStdString(role.name))return fail("Stage is no longer at its exact generated revision. Undo geometry/pose/BOM edits or create a new module; no user edits will be discarded.");
        if(p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty()||!p.designConfigurations.isEmpty()||!p.parameterLinks.isEmpty()||p.isSurfaceBody)return fail("Custom feature/history on a generated stage prevents replacement.");
        if(i>0&&!p.industrialStageRecipe36.isEmpty())return fail("Nested generated recipe is not supported.");
        const int index=static_cast<int>(role.definition);if(definitions.contains(index)&&definitions.value(index)!=p.componentDefinitionId)return fail("Shared definition identity changed.");
        if(!definitions.contains(index)){if(p.componentDefinitionId.isEmpty()||defs.contains(p.componentDefinitionId))return fail("Invalid reusable definition identity.");definitions.insert(index,p.componentDefinitionId);defs.insert(p.componentDefinitionId);}
        ids.insert(id);result.ids<<id;
        if(i==0&&!p.assemblyJointParentBodyId.isEmpty())return fail("The generated root is attached to another assembly.");
        if(i>0&&p.assemblyJointParentBodyId!=result.ids[static_cast<qsizetype>(role.parent)])return fail("Generated joint hierarchy changed.");
    }
    for(const auto& p:parts)if(!ids.contains(p.id)&&(defs.contains(p.componentDefinitionId)||ids.contains(p.assemblyJointParentBodyId)))return fail("External component occurrences or attached children prevent stage regeneration.");
    *out=std::move(result);return true;
}
}
bool SceneDocument::createIndustrialLinearStage36(const stage36::Dimensions& dimensions,const QString& moduleName,
    double x,double y,double z,QString* report,QString* error){
    auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!report)return fail("Provide an assembly creation report.");
    if(hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Insert this tree assembly into a scene without live constraint networks.");
    const QString label=moduleName.trimmed();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch())return fail("Use a unique module name of 1-40 letters, numbers, spaces, underscores or hyphens.");
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>100000||std::abs(y)>100000||std::abs(z)>100000)return fail("Module origin must be finite and within +/-100000 mm.");
    stage36::Layout plan;std::string why;
    if(!stage36::make(dimensions,&plan,&why))return fail(QString::fromStdString(why));
    if(parts_.size()+static_cast<qsizetype>(plan.bodies.size())>2000)return fail("Scene object limit reached.");
    const QString root=QStringLiteral("Linear stages/")+label;
    const auto equal=[](const QString& a,const QString& b){return a.compare(b,Qt::CaseInsensitive)==0;};
    for(const auto& p:parts_){
        if(equal(p.assemblyPath,root)||p.assemblyPath.startsWith(root+"/",Qt::CaseInsensitive))return fail("That module group already exists. Choose another name.");
        for(const auto& o:plan.bodies)if(equal(p.name,label+" - "+QString::fromStdString(o.name)))return fail("A proposed occurrence name already exists.");
    }
    const auto partPrefix=QStringLiteral("LS-")+QString::fromLatin1(QCryptographicHash::hash(label.toCaseFolded().toUtf8(),QCryptographicHash::Sha256).toHex().left(16))+"-";
    for(const auto& part:parts_)if(part.partNumber.startsWith(partPrefix,Qt::CaseInsensitive))return fail("The generated module part-number prefix already exists. Choose another name.");
    try{
        // Geometry is authored in local definition coordinates. No Boolean tool bodies enter the scene.
        QVector<TopoDS_Shape> definitions;QString issue;
        for(const auto& def:plan.definitions){
            TopoDS_Shape s;
            for(const auto& op:def.ops){
                const auto tool=tool36(op);if(!validShape(tool,&issue))return fail(issue);
                const double before=volume36(s);
                if(s.IsNull()){if(op.cut)return fail("Invalid part recipe.");s=tool;}
                else if(op.cut){BRepAlgoAPI_Cut cut(s,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail(QStringLiteral("Machining failed: %1").arg(QString::fromStdString(def.name)));s=cut.Shape();}
                else {BRepAlgoAPI_Fuse fuse(s,tool);fuse.Build();if(!fuse.IsDone()||fuse.HasErrors())return fail(QStringLiteral("Solid fusion failed: %1").arg(QString::fromStdString(def.name)));s=fuse.Shape();}
                if(!validShape(s,&issue))return fail(issue);
                const double after=volume36(s);
                if(!std::isfinite(before)||!std::isfinite(after)||after<=0||(op.cut&&after>=before-1e-7)||(!op.cut&&after<=before+1e-7))return fail("A machining or additive operation did not change material as expected.");
            }
            int solids=0;for(TopExp_Explorer e(s,TopAbs_SOLID);e.More();e.Next())++solids;
            if(solids!=1)return fail("A part definition did not produce exactly one solid.");
            if(def.volume>0&&std::abs(volume36(s)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail(QStringLiteral("Analytical volume mismatch: %1").arg(QString::fromStdString(def.name)));
            definitions.append(s);
        }
        SceneDocument staged;QStringList ids;QMap<int,QString> first;
        for(const auto& o:plan.bodies){
            const int index=static_cast<int>(o.definition);const auto& def=plan.definitions[o.definition];
            const auto name=label+" - "+QString::fromStdString(o.name);
            const double px=x+o.at.x,py=y+o.at.y,pz=z+o.at.z;
            if(first.contains(index)){
                if(!staged.insertComponentOccurrence(first.value(index),px,py,pz,&issue))return fail(issue);
            }else{
                Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=name;part.shape=definitions[index];
                staged.parts_.append(part);
                if(!staged.makeComponent(part.id,QString::fromStdString(def.name),&issue)||!staged.translate(part.id,px,py,pz,&issue))return fail(issue);
                if(!staged.setPartMetadata(part.id,partPrefix+QString::fromStdString(def.number),QString::fromStdString(def.description),"A",root+"/"+QString::fromStdString(def.group),def.purchased?"Purchased":"Manufactured",QString(),QString(),&issue))return fail(issue);
                if(!staged.setColor(part.id,def.group=="Drive"?"#d0a35b":def.group=="Hardware"?"#8d98a4":def.group=="Slide"?"#648da9":"#8299a9",&issue))return fail(issue);
                first.insert(index,part.id);
            }
            const auto id=staged.parts_.last().id;
            if(!staged.rename(id,name,&issue))return fail(issue);
            ids.append(id);
        }
        // Stage the complete parent-first tree before checking three travel poses.
        QMap<QString,QVector<JointMotionKeyframe>> tracks;
        for(std::size_t i=1;i<plan.bodies.size();++i){
            const auto& o=plan.bodies[i];const auto& parent=ids[static_cast<qsizetype>(o.parent)];const auto& child=ids[static_cast<qsizetype>(i)];
            if(o.joint==stage36::Joint::Slide){
                if(!staged.addPrismaticJoint(parent,child,1,0,0,-plan.travel,plan.travel,&issue))return fail(issue);
                tracks.insert(child,{{0,0},{2,plan.travel},{4,0},{6,-plan.travel},{8,0}});
            }else if(o.joint==stage36::Joint::Rotary){
                if(!staged.addRevoluteJoint(parent,child,x,y,z+plan.axisHeight,1,0,0,-180,180,&issue))return fail(issue);
                tracks.insert(child,{{0,0},{2,90},{4,0},{6,-90},{8,0}});
            }else if(!staged.addRigidJoint(parent,child,&issue))return fail(issue);
        }
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue)||!motionRigidScope47(staged,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& id:ids)scope.insert(id);
        QStringList evidence;int evaluated=0;
        for(double travel:{-plan.travel,0.0,plan.travel}){
            SceneDocument sample;sample.parts_=staged.parts_;
            if(!sample.drivePrismaticJoint(ids[static_cast<qsizetype>(plan.carriage)],travel,&issue))return fail(issue);
            QVector<Part> candidate=parts_;for(const auto& part:sample.parts_)candidate.append(part);
            PairAudit36 audit;if(!audit36(candidate,scope,&audit,&issue))return fail(issue);
            if(audit.overlaps)return fail(QStringLiteral("Stage placement overlaps at slide coordinate %1 mm.\n%2").arg(travel,0,'g',8).arg(summary36(audit)));
            evaluated+=audit.candidatePairs;evidence<<QStringLiteral("Slide %1 mm: %2 candidate pairs, no positive-volume overlap above 0.0001 mm^3.").arg(travel,0,'g',8).arg(audit.candidatePairs);
        }
        QString result=QStringLiteral("Created %1 occurrences from %2 machined/formed definitions. %3 candidate pairs across three slide poses, including existing scene bodies.\n%4\nSmooth screw/nut envelopes, independent rotary and linear coordinates; no helical coupling, continuous sweep, threads, load or manufacturing approval.").arg(ids.size()).arg(definitions.size()).arg(evaluated).arg(evidence.join('\n'));
        staged.parts_[0].industrialStageRecipe36=receipt36(dimensions,label,"A",{x,y,z},staged.parts_);
        QVector<Part> merged=parts_;for(const auto& p:staged.parts_)merged.append(p);
        checkpoint();parts_=std::move(merged);*report=std::move(result);if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Linear stage kernel error: %1").arg(e.what()));}
    catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::industrialLinearStageRecipe36(const QString& selected,stage36::RecipeInfo* info,QString* error) const {
    if(!info){if(error)*error="Provide recipe output.";return false;}
    RecipeScope36 scope;if(!resolveRecipe36(parts_,selected,&scope,error))return false;
    *info=std::move(scope.info);if(error)error->clear();return true;
}

bool SceneDocument::reviseIndustrialLinearStage36(const QString& selected,const stage36::Dimensions& dimensions,
    const QString& newRevision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Generated stage revisions require a report and no live constraint network.");
    try{
        RecipeScope36 old;QString issue;if(!resolveRecipe36(parts_,selected,&old,&issue))return fail(issue);
        const QString revision=newRevision.trimmed().toUpper();
        if(!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(revision).hasMatch()||revision==QString::fromStdString(old.info.revision))return fail("Supply a different revision identifier (1-16 letters, numbers, dots, underscores or hyphens).");
        if(dimensions.toolingPlaten!=old.info.dimensions.toolingPlaten)return fail("Keep the existing tooling option for an identity-preserving revision. Create a separate module for different occurrence inventory.");
        const auto& before=old.info.dimensions;
        if(dimensions.length==before.length&&dimensions.railSpacing==before.railSpacing&&dimensions.railDiameter==before.railDiameter&&dimensions.carriageLength==before.carriageLength&&dimensions.screwDiameter==before.screwDiameter&&dimensions.radialClearance==before.radialClearance)return fail("Change at least one geometric dimension before regenerating.");
        QSet<QString> members;for(const auto& id:old.ids){members.insert(id);QStringList impact;if(!linkedBodyImpact(id,&impact,&issue))return fail(issue);for(const auto& dependent:impact)if(dependent!=id)return fail("Linked feature depends on a stage body. Use a dedicated associative feature rebuild; this module revision will not discard or silently stale it.");}
        // Preserve all unrelated parts, stage a new complete module with the same
        // name/origin, and recheck collisions including existing surrounding parts.
        SceneDocument detached;for(const auto& p:parts_)if(!members.contains(p.id))detached.parts_.append(p);
        const qsizetype first=detached.parts_.size();QString buildReport;
        const auto label=QString::fromStdString(old.info.label);const auto origin=old.info.origin;
        if(!detached.createIndustrialLinearStage36(dimensions,label,origin.x,origin.y,origin.z,&buildReport,&issue))return fail(issue);
        if(detached.parts_.size()-first!=old.ids.size())return fail("Generated occurrence inventory changed unexpectedly.");
        QMap<QString,QString> ids;for(qsizetype i=0;i<old.ids.size();++i)ids.insert(detached.parts_[first+i].id,old.ids[i]);
        QVector<Part> revised;revised.reserve(old.ids.size());
        for(qsizetype i=0;i<old.ids.size();++i){
            Part p=detached.parts_[first+i];const auto* prior=find(old.ids[i]);
            if(!prior||p.name!=prior->name||p.partNumber!=prior->partNumber||p.componentName!=prior->componentName)return fail("Generated role identity differs from the original recipe.");
            p.id=prior->id;p.componentDefinitionId=prior->componentDefinitionId;p.occurrenceId=prior->occurrenceId;
            if(!p.assemblyJointParentBodyId.isEmpty()){if(!ids.contains(p.assemblyJointParentBodyId))return fail("Revised joint parent missing.");p.assemblyJointParentBodyId=ids.value(p.assemblyJointParentBodyId);}
            p.visible=prior->visible;p.color=prior->color;p.materialName=prior->materialName;p.materialDensityKgPerM3=prior->materialDensityKgPerM3;p.materialEngineering=prior->materialEngineering;
            p.hasDrawingSettings=prior->hasDrawingSettings;p.drawingSettings=prior->drawingSettings;
            p.revision=revision;p.industrialStageRecipe36=QJsonObject{}; // reset receipt after identity remap
            // Fresh generated geometry tokens intentionally stale any previous drawing revision evidence.
            revised.append(std::move(p));
        }
        revised[0].industrialStageRecipe36=receipt36(dimensions,label,revision,origin,revised);
        QVector<Part> candidate=parts_;QMap<QString,qsizetype> byId;for(qsizetype i=0;i<candidate.size();++i)byId.insert(candidate[i].id,i);
        for(const auto& p:revised){if(!byId.contains(p.id))return fail("Revised member identity missing.");candidate[byId.value(p.id)]=p;}
        RecipeScope36 confirmed;if(!resolveRecipe36(candidate,selected,&confirmed,&issue))return fail(issue);
        int drawingCount=0;
        for(const auto& p:candidate)if(p.hasDrawingSettings){QStringList sources=p.drawingSettings.sourceBodyIds;if(sources.isEmpty())sources<<p.id;for(const auto& source:sources)if(members.contains(source)){++drawingCount;break;}}
        stage36::Layout a,b;std::string why;if(!stage36::make(before,&a,&why)||!stage36::make(dimensions,&b,&why))return fail("Cannot compare original and proposed interfaces.");
        QString summary=QStringLiteral("Reviewed linear stage revision %1 -> %2. %3 existing body, occurrence and component definition identities retained.\nLength %4 -> %5 mm; total travel %6 -> %7 mm.\nGuide bore %8 -> %9 mm; carriage seat %10 -> %11 mm; drive bore %12 -> %13 mm.\n%14 saved drawing sheet(s) reference this stage; their existing settings remain, with new geometry/revision tokens requiring refresh and annotation review.\nMotion tracks are regenerated for the revised stroke; supplier ratings, actual threads, fits and loads are not approved.\n\n%15")
            .arg(QString::fromStdString(old.info.revision),revision).arg(revised.size()).arg(before.length,0,'g',8).arg(dimensions.length,0,'g',8).arg(2*a.travel,0,'g',8).arg(2*b.travel,0,'g',8)
            .arg(a.railBore,0,'g',8).arg(b.railBore,0,'g',8).arg(a.carriageRailSeat,0,'g',8).arg(b.carriageRailSeat,0,'g',8).arg(a.driveBore,0,'g',8).arg(b.driveBore,0,'g',8).arg(drawingCount).arg(buildReport);
        if(commit){checkpoint();parts_=std::move(candidate);}
        *report=std::move(summary);if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Stage revision kernel error: %1").arg(e.what()));}
    catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

// Independent whole-tree scope; unlike the pose workspace it also accepts
// rigid-only trees. A selected child always resolves the top-level root.
bool SceneDocument::assemblyPlacementScope36(const QString& selected,QString* rootId,QStringList* members,QString* error) const {
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!rootId||!members||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Use independent component trees without live mate networks for this placement workflow.");
    const Part* root=find(selected);QSet<QString> ancestors;
    if(!root||root->componentDefinitionId.isEmpty())return fail("Select a component occurrence.");
    while(!root->assemblyJointParentBodyId.isEmpty()){
        if(ancestors.contains(root->id))return fail("Assembly joint cycle.");ancestors.insert(root->id);
        root=find(root->assemblyJointParentBodyId);if(!root||root->componentDefinitionId.isEmpty())return fail("Missing assembly parent.");
    }
    if(!root->assemblyJointType.isEmpty())return fail("Independent assembly root has an invalid parent joint.");
    QStringList all{root->id};QSet<QString> seen;seen.insert(root->id);
    for(qsizetype i=0;i<all.size();++i)for(const auto& p:parts_)if(p.assemblyJointParentBodyId==all[i]){
        if(seen.contains(p.id)||p.componentDefinitionId.isEmpty()||(p.assemblyJointType!="Rigid"&&p.assemblyJointType!="Prismatic"&&p.assemblyJointType!="Revolute"))return fail("Invalid component tree.");
        all<<p.id;seen.insert(p.id);if(all.size()>128)return fail("Whole-assembly placement supports up to 128 occurrences.");
    }
    *rootId=root->id;*members=std::move(all);if(error)error->clear();return true;
}

bool SceneDocument::placeAssemblyChecked36(const QString& selected,double x,double y,double z,double yawDeltaDegrees,
    const QString& attachParentId,bool commit,QString* report,bool* overlapping,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||!overlapping||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(yawDeltaDegrees)||std::abs(x)>100000||std::abs(y)>100000||std::abs(z)>100000||std::abs(yawDeltaDegrees)>360)return fail("Provide finite target XYZ within +/-100000 mm and world yaw change within +/-360 degrees.");
    try{
        QString rootId,issue;QStringList ids;if(!assemblyPlacementScope36(selected,&rootId,&ids,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& id:ids)scope.insert(id);
        const auto* root=find(rootId);const bool changed=x!=root->placementX||y!=root->placementY||z!=root->placementZ||yawDeltaDegrees!=0;
        if(!attachParentId.isEmpty()){
            const auto* parent=find(attachParentId);if(!parent||scope.contains(attachParentId)||parent->componentDefinitionId.isEmpty())return fail("Select an existing parent component outside the moving tree.");
            QString parentRoot;QStringList parentMembers;if(!assemblyPlacementScope36(attachParentId,&parentRoot,&parentMembers,&issue))return fail(issue);
            if(ids.size()+parentMembers.size()>128)return fail("Combined assembly exceeds the 128-occurrence review scope.");
        }
        for(const auto& id:ids){const auto* p=find(id);
            if(p->hasShapeFeatureTree||p->hasInterleavedHistory||p->hasParametricDefinition||p->hasConstrainedPolygonDefinition||p->hasFoldedSheetMetalDefinition||p->hasLinkedBoolean||p->hasLinkedSketchExtrusion||p->hasInPlaceSketchFeature||!p->linkedFoldedFlatSourceId.isEmpty())return fail("Whole-tree placement currently requires rigid occurrence geometry, not editable linked features.");
            QStringList impacts;if(!linkedBodyImpact(id,&impacts,&issue))return fail(issue);for(const auto& dependent:impacts)if(dependent!=id)return fail("Linked feature depends on a moving component; use its dedicated rebuild workflow.");
        }
        SceneDocument staged;staged.parts_=parts_;
        // The existing world-Z rotation updates all descendant solids and joint
        // axes; translate then places the root at the requested absolute origin.
        if(yawDeltaDegrees!=0&&!staged.rotate(rootId,Axis::Z,yawDeltaDegrees,&issue))return fail(issue);
        const auto* rotated=staged.find(rootId);const double dx=x-rotated->placementX,dy=y-rotated->placementY,dz=z-rotated->placementZ;
        if(!staged.translate(rootId,dx,dy,dz,&issue))return fail(issue);
        if(!attachParentId.isEmpty()&&!staged.addRigidJoint(attachParentId,rootId,&issue))return fail(issue);
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);
        const bool unsafe=audit.overlaps>0;
        if(commit&&unsafe)return fail(QStringLiteral("Assembly placement rejected.\n%1").arg(summary36(audit)));
        QString summary=QStringLiteral("Whole-tree placement of %1 (%2 occurrences).\nTarget root origin (%3, %4, %5) mm | world yaw increment %6 deg.\nRigid attachment: %7.\n%8\nStatic overlap only; contact is allowed. No swept path, fastening, automatic face mate or load approval. Generated-stage dimensional revision is unavailable after placement or attachment unless the operation is undone.")
            .arg(root->name).arg(ids.size()).arg(x,0,'g',10).arg(y,0,'g',10).arg(z,0,'g',10).arg(yawDeltaDegrees,0,'g',10).arg(attachParentId.isEmpty()?QStringLiteral("None"):find(attachParentId)->name).arg(summary36(audit));
        if(commit&&(changed||!attachParentId.isEmpty())){checkpoint();parts_=std::move(staged.parts_);}
        *report=std::move(summary);*overlapping=unsafe;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Whole-tree placement kernel error: %1").arg(e.what()));}
    catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

// Checked pose preview/commit: reuse existing geometry dependency guards and tree solver.
// Preview may report overlap; checked commit may never apply an overlapping pose.
bool SceneDocument::reviewAssemblyPoseChecked36(const QString& selected,const QMap<QString,double>& targets,
    bool commit,QString* report,bool* overlapping,QString* error,int sampleCount){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||!overlapping||sampleCount<1||sampleCount>33)return fail("Provide nominal pose review outputs and 1-33 samples.");
    try{
        QString issue;QStringList movable;
        if(!assemblyPoseScope34(selected,&movable,&issue))return fail(issue);
        if(targets.size()!=movable.size())return fail("Provide a target for every movable coordinate.");
        QMap<QString,double> initial;
        for(const auto& id:movable){const auto* part=find(id);if(!targets.contains(id)||!std::isfinite(targets.value(id)))return fail("Missing or non-finite coordinate.");initial.insert(id,part->assemblyJointType=="Revolute"?part->jointAngleDegrees:part->jointTranslationMm);}
        const Part* root=find(selected);while(root&&!root->assemblyJointParentBodyId.isEmpty())root=find(root->assemblyJointParentBodyId);
        if(!root)return fail("Assembly root missing.");
        QStringList all{root->id};QSet<QString> scope;scope.insert(root->id);
        for(qsizetype i=0;i<all.size();++i)for(const auto& p:parts_)if(p.assemblyJointParentBodyId==all[i]&&!scope.contains(p.id)){scope.insert(p.id);all<<p.id;}
        QVector<Part> finalParts;QString pose;QStringList evidence;bool unsafe=false;int totalPairs=0;
        for(int i=0;i<sampleCount;++i){
            const double fraction=sampleCount==1?1.0:static_cast<double>(i)/(sampleCount-1);
            QMap<QString,double> sample;for(const auto& id:movable)sample.insert(id,fraction==1.0?targets.value(id):initial.value(id)+fraction*(targets.value(id)-initial.value(id)));
            SceneDocument staged;staged.parts_=parts_;
            QString samplePose;if(!staged.reviewAssemblyPose34(selected,sample,true,&samplePose,&issue))return fail(issue);
            PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);
            totalPairs+=audit.candidatePairs;if(totalPairs>12000)return fail("Sampled review exceeded 12000 total candidate pairs; reduce sample count or scene scope.");
            unsafe=unsafe||audit.overlaps>0;
            evidence<<QStringLiteral("Sample %1/%2, %3% of coordinate transition: %4").arg(i+1).arg(sampleCount).arg(100*fraction,0,'f',1).arg(summary36(audit));
            if(i+1==sampleCount){finalParts=std::move(staged.parts_);pose=std::move(samplePose);}
        }
        if(commit&&unsafe)return fail(QStringLiteral("Checked pose rejected.\n%1").arg(evidence.join('\n')));
        const bool changed=initial!=targets;
        QString result=pose+QStringLiteral("\n\nSAMPLED INTERFERENCE REVIEW (selected assembly vs itself and all other scene bodies, including hidden bodies)\n")+evidence.join('\n')+QStringLiteral("\nContacts are permitted; no minimum-clearance, unsampled-path or load guarantee. Samples are linear in joint coordinates, not time-rated motion.");
        if(commit&&changed){checkpoint();parts_=std::move(finalParts);}
        *report=std::move(result);*overlapping=unsafe;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Nominal pose kernel error: %1").arg(e.what()));}
    catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
namespace {
QJsonObject receipt37(const cartesian37::Dimensions& d,const QString& label,const QString& revision,const QVector<Part>& members){
    QJsonArray rows;for(const auto& p:members)rows.append(QJsonObject{{"id",p.id},{"signature",signature36(p)}});
    QJsonObject result{{"schema","cad-cartesian-machine-37-v1"},{"label",label},{"revision",revision},{"dimensions",QJsonArray{d.x,d.y,d.z,d.carriage,d.clearance}},{"members",rows}};
    result.insert("receipt_sha256",receiptDigest36(result));return result;
}
}
bool SceneDocument::cartesianMachineRecipe37(const QString& selected,cartesian37::Dimensions* dimensions,QString* label,QString* revision,QString* error) const{
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    // This first revision workflow deliberately supports only an intact isolated
    // machine, not an attached machine or a mixed document with external parts.
    if(!dimensions||!label||!revision||parts_.size()!=33||!find(selected)||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Select a member of an isolated 33-occurrence Cartesian machine.");
    const auto& root=parts_.front();auto receipt=root.cartesianMachineRecipe37;const auto checksum=receipt.take("receipt_sha256").toString();
    if(checksum.size()!=64||checksum!=receiptDigest36(receipt)||receipt.value("schema").toString()!="cad-cartesian-machine-37-v1")return fail("No intact Cartesian machine generation receipt.");
    const auto dim=receipt.value("dimensions").toArray(),rows=receipt.value("members").toArray();if(dim.size()!=5||rows.size()!=33)return fail("Invalid receipt inventory.");
    for(const auto& v:dim)if(!v.isDouble()||!std::isfinite(v.toDouble()))return fail("Invalid receipt dimension.");
    cartesian37::Dimensions d{dim[0].toDouble(),dim[1].toDouble(),dim[2].toDouble(),dim[3].toDouble(),dim[4].toDouble()};cartesian37::Layout plan;std::string why;if(!cartesian37::make(d,&plan,&why))return fail(QString::fromStdString(why));
    const auto name=receipt.value("label").toString(),rev=receipt.value("revision").toString();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(name).hasMatch()||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(rev).hasMatch())return fail("Invalid machine receipt label/revision.");
    QSet<QString> ids,occurrences;QMap<int,QString> definitions;QSet<QString> uniqueDefinitions;
    for(qsizetype i=0;i<parts_.size();++i){const auto& p=parts_[i];const auto row=rows[i].toObject();const auto& role=plan.bodies[static_cast<size_t>(i)];const int def=static_cast<int>(role.definition);
        if(p.id.isEmpty()||ids.contains(p.id)||p.occurrenceId.isEmpty()||occurrences.contains(p.occurrenceId)||p.componentDefinitionId.isEmpty()||row.value("id").toString()!=p.id||row.value("signature").toString()!=signature36(p)||p.name!=name+" - "+QString::fromStdString(role.name)||p.revision!=rev)return fail("Machine has changed since generation. Undo edits to the exact generated revision before revising dimensions.");
        ids.insert(p.id);occurrences.insert(p.occurrenceId);if(definitions.contains(def)){if(definitions.value(def)!=p.componentDefinitionId)return fail("Shared definition changed.");}else{if(uniqueDefinitions.contains(p.componentDefinitionId))return fail("Definition identity collision.");definitions.insert(def,p.componentDefinitionId);uniqueDefinitions.insert(p.componentDefinitionId);}
        if((i&&!p.cartesianMachineRecipe37.isEmpty())||!p.industrialStageRecipe36.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty()||!p.designConfigurations.isEmpty()||!p.parameterLinks.isEmpty()||p.isSurfaceBody)return fail("Custom history or linked geometry prevents regeneration.");
        QStringList impact;QString issue;if(!linkedBodyImpact(p.id,&impact,&issue))return fail(issue);for(const auto& dependent:impact)if(dependent!=p.id)return fail("A dependent feature prevents regeneration.");
    }
    *dimensions=d;*label=name;*revision=rev;if(error)error->clear();return true;
}
bool SceneDocument::reviseCartesianMachine37(const QString& selected,const cartesian37::Dimensions& dimensions,const QString& revisionText,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report)return fail("Provide revision review output.");cartesian37::Dimensions old;QString label,priorRevision,issue;
    if(!cartesianMachineRecipe37(selected,&old,&label,&priorRevision,&issue))return fail(issue);
    const auto revision=revisionText.trimmed().toUpper();if(revision==priorRevision||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(revision).hasMatch())return fail("Use a different revision identifier (1-16 letters, numbers, dots, underscores or hyphens).");
    if(old.x==dimensions.x&&old.y==dimensions.y&&old.z==dimensions.z&&old.carriage==dimensions.carriage&&old.clearance==dimensions.clearance)return fail("Change at least one dimension.");
    SceneDocument staged;QString creation;if(!staged.createCartesianMachine37(dimensions,label,&creation,&issue))return fail(issue);
    if(staged.parts_.size()!=parts_.size())return fail("Regenerated inventory changed.");
    QMap<QString,QString> remap;for(qsizetype i=0;i<parts_.size();++i)remap.insert(staged.parts_[i].id,parts_[i].id);
    for(qsizetype i=0;i<parts_.size();++i){auto& p=staged.parts_[i];const auto& oldPart=parts_[i];if(p.name!=oldPart.name||p.partNumber!=oldPart.partNumber||p.componentName!=oldPart.componentName)return fail("Regenerated role identity changed.");
        p.id=oldPart.id;p.occurrenceId=oldPart.occurrenceId;p.componentDefinitionId=oldPart.componentDefinitionId;
        if(!p.assemblyJointParentBodyId.isEmpty()){if(!remap.contains(p.assemblyJointParentBodyId))return fail("Missing revised joint parent.");p.assemblyJointParentBodyId=remap.value(p.assemblyJointParentBodyId);}
        p.visible=oldPart.visible;p.color=oldPart.color;p.materialName=oldPart.materialName;p.materialDensityKgPerM3=oldPart.materialDensityKgPerM3;p.materialEngineering=oldPart.materialEngineering;p.hasDrawingSettings=oldPart.hasDrawingSettings;p.drawingSettings=oldPart.drawingSettings;p.revision=revision;p.cartesianMachineRecipe37=QJsonObject{};
    }
    staged.parts_[0].cartesianMachineRecipe37=receipt37(dimensions,label,revision,staged.parts_);cartesian37::Dimensions verify;QString a,b;
    if(!staged.cartesianMachineRecipe37(selected,&verify,&a,&b,&issue))return fail(issue);
    const QString text=QStringLiteral("Cartesian machine revision %1 -> %2. All 33 body/occurrence identities and 24 definition identities retained. Motion tracks regenerated; existing drawing settings retained with fresh geometry tokens requiring drawing refresh/review.\n%3").arg(priorRevision,revision,creation);
    if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=text;if(error)error->clear();return true;
}
// Complete three-axis tree, authored with reusable machined recipes. No live edit
// until all definition, joint, and nominal travel-corner checks pass.
bool SceneDocument::createCartesianMachine37(const cartesian37::Dimensions& d,const QString& moduleName,QString* report,QString* error){
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};
    if(!report||!parts_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Start a new empty design; existing bodies will not be replaced.");
    const QString label=moduleName.trimmed();if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch())return fail("Use a name of 1-40 letters, digits, spaces, underscores or hyphens.");
    cartesian37::Layout plan;std::string why;if(!cartesian37::make(d,&plan,&why))return fail(QString::fromStdString(why));
    try{
        QVector<TopoDS_Shape> definitions;QString issue;
        for(size_t i=0;i<plan.definitions.size();++i){
            const auto& def=plan.definitions[i];TopoDS_Shape s;
            for(const auto& op:def.ops){const auto tool=tool36(op);if(!validShape(tool,&issue))return fail(issue);const double before=volume36(s);
                if(s.IsNull()){if(op.cut)return fail("Invalid first operation.");s=tool;}
                else if(op.cut){BRepAlgoAPI_Cut cut(s,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail("Carriage machining failed.");s=cut.Shape();}
                else{BRepAlgoAPI_Fuse fuse(s,tool);fuse.Build();if(!fuse.IsDone()||fuse.HasErrors())return fail("Component fusion failed.");s=fuse.Shape();}
                if(!validShape(s,&issue))return fail(issue);const double after=volume36(s);if(!std::isfinite(after)||after<=0||(op.cut&&after>=before-1e-7)||(!op.cut&&after<=before+1e-7))return fail("Recipe did not change material as expected.");
            }
            int solids=0;for(TopExp_Explorer e(s,TopAbs_SOLID);e.More();e.Next())++solids;
            if(solids!=1||std::abs(volume36(s)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail("Definition solid count or analytical volume mismatch.");
            // Bake the orientation into definition geometry, retaining pure world-axis joint frames.
            const int a=static_cast<int>(i/8);if(a){gp_Trsf tr;tr.SetRotation(gp_Ax1(gp_Pnt(0,0,0),a==1?gp_Dir(0,0,1):gp_Dir(0,1,0)),a==1?std::numbers::pi/2:-std::numbers::pi/2);s=BRepBuilderAPI_Transform(s,tr,true).Shape();if(!validShape(s,&issue))return fail(issue);}
            definitions.append(s);
        }
        SceneDocument staged;QStringList ids;QMap<int,QString> first;
        for(const auto& o:plan.bodies){const int index=static_cast<int>(o.definition);const auto& def=plan.definitions[o.definition];const QString name=label+" - "+QString::fromStdString(o.name);
            if(first.contains(index)){if(!staged.insertComponentOccurrence(first.value(index),o.at.x,o.at.y,o.at.z,&issue))return fail(issue);}
            else{Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=name;part.shape=definitions[index];staged.parts_.append(part);
                if(!staged.makeComponent(part.id,QString::fromStdString(def.name),&issue)||!staged.translate(part.id,o.at.x,o.at.y,o.at.z,&issue))return fail(issue);
                if(!staged.setPartMetadata(part.id,"CM-"+QString::fromStdString(def.number),QString::fromStdString(def.description),"A","Cartesian machines/"+label+"/"+QString::fromStdString(def.group),def.purchased?"Purchased":"Manufactured",QString(),QString(),&issue))return fail(issue);
                if(!staged.setColor(part.id,o.orientation==0?"#7899b1":o.orientation==1?"#b59a6b":"#749c85",&issue))return fail(issue);first.insert(index,part.id);}
            const auto id=staged.parts_.last().id;if(!staged.rename(id,name,&issue))return fail(issue);ids.append(id);
        }
        QMap<QString,QVector<JointMotionKeyframe>> tracks;
        for(size_t i=1;i<plan.bodies.size();++i){const auto& o=plan.bodies[i];const auto& par=ids[static_cast<qsizetype>(o.parent)];const auto& child=ids[static_cast<qsizetype>(i)];
            if(o.slide){const auto a=cartesian37::axisVector(o.orientation);const double t=plan.travel[o.orientation];if(!staged.addPrismaticJoint(par,child,a.x,a.y,a.z,-t,t,&issue))return fail(issue);tracks.insert(child,{{0,0},{2,t},{4,0},{6,-t},{8,0}});}
            else if(!staged.addRigidJoint(par,child,&issue))return fail(issue);}
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue)||!motionRigidScope47(staged,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& id:ids)scope.insert(id);int pairs=0;
        // Check home and all eight Cartesian box corners. Not continuous clearance certification.
        for(int corner=-1;corner<8;++corner){SceneDocument sample;sample.parts_=staged.parts_;QMap<QString,double> q;
            for(int a=0;a<3;++a)q.insert(ids[static_cast<qsizetype>(plan.slides[a])],corner<0?0:((corner&(1<<a))?1:-1)*plan.travel[a]);
            QString preview;if(!sample.reviewAssemblyPose34(ids.front(),q,true,&preview,&issue))return fail(issue);PairAudit36 audit;if(!audit36(sample.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Machine corner/home has overlap: "+summary36(audit));pairs+=audit.candidatePairs;
        }
        const QString result=QStringLiteral("33 solid occurrences, 24 definitions, three independent prismatic joints. Travel +/- (%1, %2, %3) mm; %4 candidate pairs at home and eight corners, no positive-volume overlap above 0.0001 mm^3. Smooth drives, nominal attachment only; no continuous collision, load rating or manufacturing approval.").arg(plan.travel[0]).arg(plan.travel[1]).arg(plan.travel[2]).arg(pairs);
        staged.parts_[0].cartesianMachineRecipe37=receipt37(d,label,"A",staged.parts_);
        checkpoint();parts_=std::move(staged.parts_);*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Cartesian machine kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

namespace {
QJsonObject receipt38(const robot38::Dimensions& d,const QString& label,const QString& revision,const QVector<Part>& members){
    QJsonArray rows;for(const auto& p:members)rows.append(QJsonObject{{"id",p.id},{"signature",signature36(p)}});
    QJsonObject result{{"schema","cad-industrial-robot-38-v1"},{"label",label},{"revision",revision},{"dimensions",QJsonArray{d.upper,d.fore,d.clearance}},{"members",rows}};
    result.insert("receipt_sha256",receiptDigest36(result));return result;
}
}
bool SceneDocument::industrialRobotRecipe38(const QString& selected,robot38::Dimensions* dimensions,QString* label,QString* revision,QString* error) const{
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    // This first revision workflow deliberately supports only an intact isolated
    // machine, not an attached machine or a mixed document with external parts.
    if(!dimensions||!label||!revision||parts_.size()!=25||!find(selected)||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Select a member of an isolated 25-occurrence industrial robot.");
    const auto& root=parts_.front();auto receipt=root.industrialRobotRecipe38;const auto checksum=receipt.take("receipt_sha256").toString();
    if(checksum.size()!=64||checksum!=receiptDigest36(receipt)||receipt.value("schema").toString()!="cad-industrial-robot-38-v1")return fail("No intact industrial robot generation receipt.");
    const auto dim=receipt.value("dimensions").toArray(),rows=receipt.value("members").toArray();if(dim.size()!=3||rows.size()!=25)return fail("Invalid receipt inventory.");
    for(const auto& v:dim)if(!v.isDouble()||!std::isfinite(v.toDouble()))return fail("Invalid receipt dimension.");
    robot38::Dimensions d{dim[0].toDouble(),dim[1].toDouble(),dim[2].toDouble()};robot38::Layout plan;std::string why;if(!robot38::make(d,&plan,&why))return fail(QString::fromStdString(why));
    const auto name=receipt.value("label").toString(),rev=receipt.value("revision").toString();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(name).hasMatch()||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(rev).hasMatch())return fail("Invalid machine receipt label/revision.");
    QSet<QString> ids,occurrences;QMap<int,QString> definitions;QSet<QString> uniqueDefinitions;
    for(qsizetype i=0;i<parts_.size();++i){const auto& p=parts_[i];const auto row=rows[i].toObject();const auto& role=plan.bodies[static_cast<size_t>(i)];const int def=static_cast<int>(role.definition);
        if(p.id.isEmpty()||ids.contains(p.id)||p.occurrenceId.isEmpty()||occurrences.contains(p.occurrenceId)||p.componentDefinitionId.isEmpty()||row.value("id").toString()!=p.id||row.value("signature").toString()!=signature36(p)||p.name!=name+" - "+QString::fromStdString(role.name)||p.revision!=rev)return fail("Robot has changed since generation. Undo edits to the exact generated revision before revising dimensions.");
        ids.insert(p.id);occurrences.insert(p.occurrenceId);if(definitions.contains(def)){if(definitions.value(def)!=p.componentDefinitionId)return fail("Shared definition changed.");}else{if(uniqueDefinitions.contains(p.componentDefinitionId))return fail("Definition identity collision.");definitions.insert(def,p.componentDefinitionId);uniqueDefinitions.insert(p.componentDefinitionId);}
        if((i&&!p.industrialRobotRecipe38.isEmpty())||!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty()||!p.designConfigurations.isEmpty()||!p.parameterLinks.isEmpty()||p.isSurfaceBody)return fail("Custom history or linked geometry prevents regeneration.");
        QStringList impact;QString issue;if(!linkedBodyImpact(p.id,&impact,&issue))return fail(issue);for(const auto& dependent:impact)if(dependent!=p.id)return fail("A dependent feature prevents regeneration.");
    }
    *dimensions=d;*label=name;*revision=rev;if(error)error->clear();return true;
}
bool SceneDocument::reviseIndustrialRobot38(const QString& selected,const robot38::Dimensions& dimensions,const QString& revisionText,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report)return fail("Provide revision review output.");robot38::Dimensions old;QString label,priorRevision,issue;
    if(!industrialRobotRecipe38(selected,&old,&label,&priorRevision,&issue))return fail(issue);
    const auto revision=revisionText.trimmed().toUpper();if(revision==priorRevision||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(revision).hasMatch())return fail("Use a different revision identifier (1-16 letters, numbers, dots, underscores or hyphens).");
    if(old.upper==dimensions.upper&&old.fore==dimensions.fore&&old.clearance==dimensions.clearance)return fail("Change at least one dimension.");
    SceneDocument staged;QString creation;if(!staged.createIndustrialRobot38(dimensions,label,&creation,&issue))return fail(issue);
    if(staged.parts_.size()!=parts_.size())return fail("Regenerated inventory changed.");
    QMap<QString,QString> remap;for(qsizetype i=0;i<parts_.size();++i)remap.insert(staged.parts_[i].id,parts_[i].id);
    for(qsizetype i=0;i<parts_.size();++i){auto& p=staged.parts_[i];const auto& oldPart=parts_[i];if(p.name!=oldPart.name||p.partNumber!=oldPart.partNumber||p.componentName!=oldPart.componentName)return fail("Regenerated role identity changed.");
        p.id=oldPart.id;p.occurrenceId=oldPart.occurrenceId;p.componentDefinitionId=oldPart.componentDefinitionId;
        if(!p.assemblyJointParentBodyId.isEmpty()){if(!remap.contains(p.assemblyJointParentBodyId))return fail("Missing revised joint parent.");p.assemblyJointParentBodyId=remap.value(p.assemblyJointParentBodyId);}
        p.visible=oldPart.visible;p.color=oldPart.color;p.materialName=oldPart.materialName;p.materialDensityKgPerM3=oldPart.materialDensityKgPerM3;p.materialEngineering=oldPart.materialEngineering;p.hasDrawingSettings=oldPart.hasDrawingSettings;p.drawingSettings=oldPart.drawingSettings;p.revision=revision;p.industrialRobotRecipe38=QJsonObject{};
    }
    staged.parts_[0].industrialRobotRecipe38=receipt38(dimensions,label,revision,staged.parts_);robot38::Dimensions verify;QString a,b;
    if(!staged.industrialRobotRecipe38(selected,&verify,&a,&b,&issue))return fail(issue);
    const QString text=QStringLiteral("industrial robot revision %1 -> %2. All 25 body/occurrence identities and 16 definition identities retained. Motion tracks regenerated; existing drawing settings retained with fresh geometry tokens requiring drawing refresh/review.\n%3").arg(priorRevision,revision,creation);
    if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=text;if(error)error->clear();return true;
}
// Commit only after geometry, hierarchy and four reference poses are checked.
bool SceneDocument::createIndustrialRobot38(const robot38::Dimensions& d,const QString& moduleName,QString* report,QString* error){
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};
    if(!report||!parts_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Start a new empty design; existing bodies will not be replaced.");
    const auto label=moduleName.trimmed();if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch())return fail("Use a name of 1-40 letters, digits, spaces, underscores or hyphens.");
    robot38::Layout plan;std::string why;if(!robot38::make(d,&plan,&why))return fail(QString::fromStdString(why));
    try{
        QVector<TopoDS_Shape> definitions;QString issue;
        for(size_t i=0;i<plan.defs.size();++i){const auto& def=plan.defs[i];TopoDS_Shape s;
            for(const auto& op:def.ops){const auto tool=tool36(op);if(!validShape(tool,&issue))return fail(issue);const double before=volume36(s);
                if(s.IsNull()){if(op.cut)return fail("Invalid first operation.");s=tool;}
                else if(op.cut){BRepAlgoAPI_Cut cut(s,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail("Robot machining failed.");s=cut.Shape();}
                else{BRepAlgoAPI_Fuse fuse(s,tool);fuse.Build();if(!fuse.IsDone()||fuse.HasErrors())return fail("Robot fusion failed.");s=fuse.Shape();}
                if(!validShape(s,&issue))return fail(issue);const double after=volume36(s);if(!std::isfinite(after)||after<=0||(op.cut&&after>=before-1e-7)||(!op.cut&&after<=before+1e-7))return fail("Recipe did not change material as expected.");}
            int solids=0;for(TopExp_Explorer e(s,TopAbs_SOLID);e.More();e.Next())++solids;
            if(solids!=1||std::abs(volume36(s)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail("Robot solid count or analytical volume mismatch.");
            const int a=plan.orientations[i];if(a){gp_Trsf tr;tr.SetRotation(gp_Ax1(gp_Pnt(0,0,0),a==1?gp_Dir(1,0,0):gp_Dir(0,1,0)),a==1?-std::numbers::pi/2:std::numbers::pi/2);s=BRepBuilderAPI_Transform(s,tr,true).Shape();if(!validShape(s,&issue))return fail(issue);}
            definitions.append(s);
        }
        SceneDocument staged;QStringList ids;QMap<int,QString> first;
        for(const auto& o:plan.bodies){const int index=static_cast<int>(o.definition);const auto& def=plan.defs[o.definition];const auto name=label+" - "+QString::fromStdString(o.name);
            if(first.contains(index)){if(!staged.insertComponentOccurrence(first.value(index),o.origin.x,o.origin.y,o.origin.z,&issue))return fail(issue);}
            else{Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=name;part.shape=definitions[index];staged.parts_.append(part);
                if(!staged.makeComponent(part.id,QString::fromStdString(def.name),&issue)||!staged.translate(part.id,o.origin.x,o.origin.y,o.origin.z,&issue))return fail(issue);
                if(!staged.setPartMetadata(part.id,"R38-"+QString::fromStdString(def.number),QString::fromStdString(def.description),"A","Industrial robots/"+label+"/"+QString::fromStdString(def.group),def.purchased?"Purchased":"Manufactured",QString(),QString(),&issue))return fail(issue);
                if(!staged.setColor(part.id,def.purchased?"#b89a62":def.group=="Structural links"?"#658eae":"#97a8b7",&issue))return fail(issue);first.insert(index,part.id);}
            const auto id=staged.parts_.last().id;if(!staged.rename(id,name,&issue))return fail(issue);ids.append(id);}
        const std::array<robot38::Angles,4> poses{{{}, {30,0,0,0,0,0},{0,10,-10,10,-10,10},{-30,-10,10,-10,10,-10}}};
        QMap<QString,QVector<JointMotionKeyframe>> tracks;
        for(size_t i=1;i<plan.bodies.size();++i){const auto& o=plan.bodies[i];const auto& par=ids[static_cast<qsizetype>(o.parent)];const auto& child=ids[static_cast<qsizetype>(i)];
            if(o.joint>=0){const int j=o.joint;const auto a=plan.axes[j],p=plan.pivot[j];if(!staged.addRevoluteJoint(par,child,p.x,p.y,p.z,a.x,a.y,a.z,-plan.limit[j],plan.limit[j],&issue))return fail(issue);tracks.insert(child,{{0,0},{2,poses[1][j]},{4,0},{6,poses[2][j]},{8,0},{10,poses[3][j]},{12,0}});}
            else if(!staged.addRigidJoint(par,child,&issue))return fail(issue);}
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue)||!motionRigidScope47(staged,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& id:ids)scope.insert(id);int pairs=0;
        for(const auto& q:poses){SceneDocument sample;sample.parts_=staged.parts_;QMap<QString,double> target;for(int j=0;j<6;++j)target.insert(ids[static_cast<qsizetype>(plan.rotor[j])],q[j]);QString preview;
            if(!sample.reviewAssemblyPose34(ids.front(),target,true,&preview,&issue))return fail(issue);PairAudit36 audit;if(!audit36(sample.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Robot reference pose overlap: "+summary36(audit));pairs+=audit.candidatePairs;}
        staged.parts_[0].industrialRobotRecipe38=receipt38(d,label,"A",staged.parts_);
        const auto text=QStringLiteral("25 solids / 16 definitions / six revolute joints. Home and three reference poses passed %1 candidate-pair checks. Nominal solid geometry, no motor/gearbox rating, continuous collision or manufacturing approval.").arg(pairs);
        checkpoint();parts_=std::move(staged.parts_);*report=text;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Industrial robot kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
// Read-only worksheet linked to the exact generated revision; proposed pose,
// not a record of measured/approved geometry or of a physically safe motion.
bool SceneDocument::industrialRobotWorksheet38(const QString& selected,const QVector<double>& angles,double manufacturedDensity,double sleeveDensity,double payloadKg,QJsonObject* worksheet,QString* error) const{
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};if(!worksheet||angles.size()!=6)return fail("Provide six analysis angles and a worksheet output.");
    robot38::Dimensions d;QString label,rev,issue;if(!industrialRobotRecipe38(selected,&d,&label,&rev,&issue))return fail(issue);
    robot38::Layout plan;robot38::State pose;robot38::Gravity load;robot38::Angles q{};for(int j=0;j<6;++j)q[j]=angles[j];std::string why;
    if(!robot38::make(d,&plan,&why)||!robot38::state(plan,q,&pose,&why)||!robot38::gravity(plan,q,manufacturedDensity,sleeveDensity,payloadKg,&load,&why))return fail(QString::fromStdString(why));
    auto vec=[](robot38::Vec v){return QJsonArray{v.x,v.y,v.z};};QJsonArray bodies,joints,rotation;
    for(size_t i=0;i<plan.bodies.size();++i){const auto& part=parts_[static_cast<qsizetype>(i)];const auto& def=plan.defs[plan.bodies[i].definition];const auto& b=load.bodies[i];
        bodies.append(QJsonObject{{"body_id",part.id},{"occurrence_id",part.occurrenceId},{"definition_id",part.componentDefinitionId},{"geometry_token",part.geometryToken},{"name",part.name},{"part_number",part.partNumber},{"volume_mm3",def.volume},{"assumed_density_kg_m3",def.purchased?sleeveDensity:manufacturedDensity},{"estimated_mass_kg",b.kg},{"proposed_centroid_mm",vec(b.centerMm)}});}
    for(int j=0;j<6;++j)joints.append(QJsonObject{{"joint",j+1},{"body_id",parts_[static_cast<qsizetype>(plan.rotor[j])].id},{"proposed_angle_deg",q[j]},{"limit_deg",plan.limit[j]},{"axis_world",vec(pose.axes[j])},{"pivot_world_mm",vec(pose.pivots[j])},{"downstream_mass_with_payload_kg",load.movingKg[j]},{"signed_gravity_torque_nm",load.jointNm[j]}});
    for(double v:pose.toolFrame.r)rotation.append(v);
    QJsonObject result{{"schema","cad-industrial-robot-worksheet-38-v1"},{"status","NOMINAL_ANALYSIS_ONLY"},{"robot",label},{"revision",rev},{"source_receipt_sha256",parts_.front().industrialRobotRecipe38.value("receipt_sha256")},{"upper_mm",d.upper},{"fore_mm",d.fore},{"radial_clearance_mm",d.clearance},{"manufactured_density_kg_m3",manufacturedDensity},{"sleeve_density_kg_m3",sleeveDensity},{"payload_kg",payloadKg},{"gravity_m_s2",9.80665},{"total_mass_with_payload_kg",load.totalKg},{"proposed_center_of_mass_mm",vec(load.centerMm)},{"proposed_tool_position_mm",vec(pose.tool)},{"proposed_tool_rotation_row_major",rotation},{"components",bodies},{"joints",joints},{"limitations","Nominal recipe volumes and centroids, assumed class densities override actual material assignments in this estimate. Proposed pose is not applied or collision checked. Static gravity only; no motor, gearbox, dynamic, stress, fastening or manufacturing approval."}};
    *worksheet=std::move(result);if(error)error->clear();return true;
}
// Checked plan from the exact generated home document. No implied orientation,
// path certification or pose planning on a stale/moved/edited model.
bool SceneDocument::planIndustrialRobotTarget38(const QString& selected,double x,double y,double z,bool commit,QString* report,bool* overlapping,QString* error){
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};if(!report||!overlapping)return fail("Provide target-review outputs.");
    robot38::Dimensions d;QString label,rev,issue;if(!industrialRobotRecipe38(selected,&d,&label,&rev,&issue))return fail(issue);
    robot38::Layout plan;robot38::IK ik;std::string why;if(!robot38::make(d,&plan,&why)||!robot38::solvePosition(plan,{x,y,z},{},&ik,&why))return fail(QString::fromStdString(why));
    QMap<QString,double> target;QStringList values;for(int j=0;j<6;++j){target.insert(parts_[static_cast<qsizetype>(plan.rotor[j])].id,ik.degrees[j]);values<<QString::number(ik.degrees[j],'f',4);}
    QString checked;bool overlap=false;if(!reviewAssemblyPoseChecked36(selected,target,commit,&checked,&overlap,&issue,9))return fail(issue);
    *report=QStringLiteral("Position-only IK J1-J6 (degrees): %1. Residual %2 mm. No orientation guarantee. Nine discrete joint-space samples only.\n%3").arg(values.join(", ")).arg(ik.errorMm,0,'f',4).arg(checked);*overlapping=overlap;if(error)error->clear();return true;
}
namespace {
QJsonObject receipt40(const bridge40::Dimensions& d,const QString& label,const QString& revision,const QVector<Part>& members){
    QJsonArray rows;for(const auto& p:members)rows.append(QJsonObject{{"id",p.id},{"signature",signature36(p)}});
    QJsonObject result{{"schema","cad-bridge-gantry-40-v1"},{"label",label},{"revision",revision},{"dimensions",QJsonArray{d.length,d.width,d.rise,d.zLength,d.section,d.wall}},{"members",rows}};
    result.insert("receipt_sha256",receiptDigest36(result));return result;
}
}
bool SceneDocument::bridgeGantryRecipe40(const QString& selected,bridge40::Dimensions* dimensions,QString* label,QString* revision,QString* error) const{
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    // This first revision workflow deliberately supports only an intact isolated
    // machine, not an attached machine or a mixed document with external parts.
    if(!dimensions||!label||!revision||parts_.size()!=14||!find(selected)||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Select a member of an isolated 14-occurrence bridge gantry.");
    const auto& root=parts_.front();auto receipt=root.bridgeGantryRecipe40;const auto checksum=receipt.take("receipt_sha256").toString();
    if(checksum.size()!=64||checksum!=receiptDigest36(receipt)||receipt.value("schema").toString()!="cad-bridge-gantry-40-v1")return fail("No intact bridge gantry generation receipt.");
    const auto dim=receipt.value("dimensions").toArray(),rows=receipt.value("members").toArray();if(dim.size()!=6||rows.size()!=14)return fail("Invalid receipt inventory.");
    for(const auto& v:dim)if(!v.isDouble()||!std::isfinite(v.toDouble()))return fail("Invalid receipt dimension.");
    bridge40::Dimensions d{dim[0].toDouble(),dim[1].toDouble(),dim[2].toDouble(),dim[3].toDouble(),dim[4].toDouble(),dim[5].toDouble()};bridge40::Layout plan;std::string why;if(!bridge40::make(d,&plan,&why))return fail(QString::fromStdString(why));
    const auto name=receipt.value("label").toString(),rev=receipt.value("revision").toString();
    if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(name).hasMatch()||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(rev).hasMatch())return fail("Invalid machine receipt label/revision.");
    QSet<QString> ids,occurrences;QMap<int,QString> definitions;QSet<QString> uniqueDefinitions;
    for(qsizetype i=0;i<parts_.size();++i){const auto& p=parts_[i];const auto row=rows[i].toObject();const auto& role=plan.bodies[static_cast<size_t>(i)];const int def=static_cast<int>(role.definition);
        if(p.id.isEmpty()||ids.contains(p.id)||p.occurrenceId.isEmpty()||occurrences.contains(p.occurrenceId)||p.componentDefinitionId.isEmpty()||row.value("id").toString()!=p.id||row.value("signature").toString()!=signature36(p)||p.name!=name+" - "+QString::fromStdString(role.name)||p.revision!=rev)return fail("Machine has changed since generation. Undo edits to the exact generated revision before revising dimensions.");
        ids.insert(p.id);occurrences.insert(p.occurrenceId);if(definitions.contains(def)){if(definitions.value(def)!=p.componentDefinitionId)return fail("Shared definition changed.");}else{if(uniqueDefinitions.contains(p.componentDefinitionId))return fail("Definition identity collision.");definitions.insert(def,p.componentDefinitionId);uniqueDefinitions.insert(p.componentDefinitionId);}
        if((i&&!p.bridgeGantryRecipe40.isEmpty())||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialStageRecipe36.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty()||!p.designConfigurations.isEmpty()||!p.parameterLinks.isEmpty()||p.isSurfaceBody)return fail("Custom history or linked geometry prevents regeneration.");
        QStringList impact;QString issue;if(!linkedBodyImpact(p.id,&impact,&issue))return fail(issue);for(const auto& dependent:impact)if(dependent!=p.id)return fail("A dependent feature prevents regeneration.");
    }
    *dimensions=d;*label=name;*revision=rev;if(error)error->clear();return true;
}
bool SceneDocument::reviseBridgeGantry40(const QString& selected,const bridge40::Dimensions& dimensions,const QString& revisionText,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report)return fail("Provide revision review output.");bridge40::Dimensions old;QString label,priorRevision,issue;
    if(!bridgeGantryRecipe40(selected,&old,&label,&priorRevision,&issue))return fail(issue);
    const auto revision=revisionText.trimmed().toUpper();if(revision==priorRevision||!QRegularExpression("^[A-Z0-9][A-Z0-9._-]{0,15}$").match(revision).hasMatch())return fail("Use a different revision identifier (1-16 letters, numbers, dots, underscores or hyphens).");
    if(old.length==dimensions.length&&old.width==dimensions.width&&old.rise==dimensions.rise&&old.zLength==dimensions.zLength&&old.section==dimensions.section&&old.wall==dimensions.wall)return fail("Change at least one dimension.");
    SceneDocument staged;QString creation;if(!staged.createBridgeGantry40(dimensions,label,&creation,&issue))return fail(issue);
    if(staged.parts_.size()!=parts_.size())return fail("Regenerated inventory changed.");
    QMap<QString,QString> remap;for(qsizetype i=0;i<parts_.size();++i)remap.insert(staged.parts_[i].id,parts_[i].id);
    for(qsizetype i=0;i<parts_.size();++i){auto& p=staged.parts_[i];const auto& oldPart=parts_[i];if(p.name!=oldPart.name||p.partNumber!=oldPart.partNumber||p.componentName!=oldPart.componentName)return fail("Regenerated role identity changed.");
        p.id=oldPart.id;p.occurrenceId=oldPart.occurrenceId;p.componentDefinitionId=oldPart.componentDefinitionId;
        if(!p.assemblyJointParentBodyId.isEmpty()){if(!remap.contains(p.assemblyJointParentBodyId))return fail("Missing revised joint parent.");p.assemblyJointParentBodyId=remap.value(p.assemblyJointParentBodyId);}
        p.visible=oldPart.visible;p.color=oldPart.color;p.materialName=oldPart.materialName;p.materialDensityKgPerM3=oldPart.materialDensityKgPerM3;p.materialEngineering=oldPart.materialEngineering;p.hasDrawingSettings=oldPart.hasDrawingSettings;p.drawingSettings=oldPart.drawingSettings;p.revision=revision;p.bridgeGantryRecipe40=QJsonObject{};
    }
    staged.parts_[0].bridgeGantryRecipe40=receipt40(dimensions,label,revision,staged.parts_);bridge40::Dimensions verify;QString a,b;
    if(!staged.bridgeGantryRecipe40(selected,&verify,&a,&b,&issue))return fail(issue);
    const QString text=QStringLiteral("bridge gantry revision %1 -> %2. All 14 body/occurrence identities and 9 definition identities retained. Motion tracks regenerated; existing drawing settings retained with fresh geometry tokens requiring drawing refresh/review.\n%3").arg(priorRevision,revision,creation);
    if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=text;if(error)error->clear();return true;
}

bool SceneDocument::createBridgeGantry40(const bridge40::Dimensions& d,const QString& moduleName,QString* report,QString* error){
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};
    if(!report||!parts_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Start a new empty design; no existing bodies will be replaced.");
    const auto label=moduleName.trimmed();if(!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,39}$").match(label).hasMatch())return fail("Use a name of 1-40 letters, digits, spaces, underscores or hyphens.");
    bridge40::Layout plan;std::string why;if(!bridge40::make(d,&plan,&why))return fail(QString::fromStdString(why));
    try{
        QVector<TopoDS_Shape> definitions;QString issue;
        for(const auto& def:plan.defs){TopoDS_Shape s;for(const auto& op:def.ops){const auto tool=tool36(op);if(!validShape(tool,&issue))return fail(issue);if(s.IsNull()){if(op.cut)return fail("Invalid initial operation.");s=tool;}else{if(!op.cut)return fail("Unexpected profile operation.");BRepAlgoAPI_Cut cut(s,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail("Hollow section machining failed.");s=cut.Shape();}if(!validShape(s,&issue))return fail(issue);}
            int solids=0;for(TopExp_Explorer e(s,TopAbs_SOLID);e.More();e.Next())++solids;if(solids!=1||!std::isfinite(volume36(s))||std::abs(volume36(s)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail("Invalid section volume or solid count.");definitions.append(s);}
        SceneDocument staged;QStringList ids;QMap<int,QString> first;
        for(const auto& o:plan.bodies){int index=static_cast<int>(o.definition);const auto& def=plan.defs[o.definition];auto name=label+" - "+QString::fromStdString(o.name);
            if(first.contains(index)){if(!staged.insertComponentOccurrence(first.value(index),o.at.x,o.at.y,o.at.z,&issue))return fail(issue);}
            else{Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=name;part.shape=definitions[index];staged.parts_.append(part);
                if(!staged.makeComponent(part.id,QString::fromStdString(def.name),&issue)||!staged.translate(part.id,o.at.x,o.at.y,o.at.z,&issue)||!staged.setPartMetadata(part.id,"BG40-"+QString::fromStdString(def.number),QString::fromStdString(def.description),"A","Bridge gantries/"+label+"/"+QString::fromStdString(def.group),"Manufactured",QString(),QString(),&issue)||!staged.setColor(part.id,plan.profiles[o.definition].axis>=0?"#6389a7":"#b99a6b",&issue))return fail(issue);first.insert(index,part.id);}
            auto id=staged.parts_.last().id;if(!staged.rename(id,name,&issue))return fail(issue);ids.append(id);}
        QMap<QString,QVector<JointMotionKeyframe>> tracks;
        for(size_t i=1;i<plan.bodies.size();++i){const auto& o=plan.bodies[i];const auto& par=ids[static_cast<qsizetype>(o.parent)];const auto& child=ids[static_cast<qsizetype>(i)];if(o.slide>=0){const auto a=cartesian37::axisVector(o.slide);const double t=plan.travel[o.slide];if(!staged.addPrismaticJoint(par,child,a.x,a.y,a.z,-t,t,&issue))return fail(issue);tracks.insert(child,{{0,0},{2,t},{4,0},{6,-t},{8,0}});}else if(!staged.addRigidJoint(par,child,&issue))return fail(issue);}
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);QSet<QString> scope;for(const auto& id:ids)scope.insert(id);int pairs=0;
        for(int corner=-1;corner<8;++corner){SceneDocument sample;sample.parts_=staged.parts_;QMap<QString,double> q;for(int a=0;a<3;++a)q.insert(ids[static_cast<qsizetype>(plan.slides[a])],corner<0?0:((corner&(1<<a))?1:-1)*plan.travel[a]);QString preview;if(!sample.reviewAssemblyPose34(ids.front(),q,true,&preview,&issue))return fail(issue);PairAudit36 audit;if(!audit36(sample.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Bridge corner/home overlap: "+summary36(audit));pairs+=audit.candidatePairs;}
        staged.parts_[0].bridgeGantryRecipe40=receipt40(d,label,"A",staged.parts_);
        const QString result=QStringLiteral("14 solid occurrences, 9 component definitions, 3 prismatic axes; travel +/- %1, %2, %3 mm. %4 candidate pairs at home and eight corners; no positive-volume overlap above threshold. Nominal interfaces only: guide bearings, drives, welds, fasteners and safety validation are omitted.").arg(plan.travel[0]).arg(plan.travel[1]).arg(plan.travel[2]).arg(pairs);
        checkpoint();parts_=std::move(staged.parts_);*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Bridge kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
// Extract actual axial bounds from each intact generated RHS B-rep. Require
// matching recipe/volume/section, and user-confirmed common material/finish.
bool SceneDocument::bridgeStockDemand40(const QString& selected,const QString& materialCode,QString* input,QString* error) const{
    auto fail=[&](const QString& s){if(error)*error=s;return false;};if(!input||!QRegularExpression("^[A-Za-z0-9][A-Za-z0-9_.-]{0,30}$").match(materialCode).hasMatch())return fail("Provide a common material/finish code (1-31 ASCII letters/digits/dot/underscore/hyphen).");
    bridge40::Dimensions d;QString label,rev,issue;if(!bridgeGantryRecipe40(selected,&d,&label,&rev,&issue))return fail(issue);bridge40::Layout plan;std::string why;if(!bridge40::make(d,&plan,&why))return fail(QString::fromStdString(why));
    QStringList lines;QString material;double density=0;bool first=true;const auto group=QStringLiteral("SHS%1x%2-%3").arg(d.section,0,'f',3).arg(d.wall,0,'f',3).arg(materialCode);
    try{for(qsizetype i=0;i<parts_.size();++i){const auto& p=parts_[i];const auto& b=plan.bodies[static_cast<size_t>(i)];const auto& profile=plan.profiles[b.definition];if(profile.axis<0)continue;
        if(first){material=p.materialName;density=p.materialDensityKgPerM3;first=false;}else if(material!=p.materialName||density!=p.materialDensityKgPerM3)return fail("Mixed assigned materials: use separate reviewed manual stock groups.");
        Bnd_Box box;BRepBndLib::AddOptimal(p.shape,box,false,false);if(box.IsVoid()||box.IsOpen())return fail("Invalid RHS bounds.");double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);std::array<double,3> spans{x1-x0,y1-y0,z1-z0};
        for(int a=0;a<3;++a)if(!std::isfinite(spans[a])||std::abs(spans[a]-(a==profile.axis?profile.length:profile.section))>1e-4)return fail("RHS geometry no longer matches nominal profile bounds.");
        if(!std::isfinite(volume36(p.shape))||std::abs(volume36(p.shape)-plan.defs[b.definition].volume)>std::max(1e-5,plan.defs[b.definition].volume*1e-6))return fail("RHS solid volume mismatch.");
        lines<<QStringLiteral("%1 | %2 | %3 | 1").arg(group,rev+":"+p.id).arg(spans[profile.axis],0,'f',3);}
    }catch(const Standard_Failure& e){return fail(QStringLiteral("RHS measurement failed: %1").arg(e.what()));}
    if(lines.size()!=9)return fail("Incomplete RHS cut inventory.");*input=lines.join('\n');if(error)error->clear();return true;
}
namespace {
gp_Trsf frameTransform41(const industrial41::Member& m,const industrial41::Section& s){
    gp_Trsf tr;tr.SetDisplacement(gp_Ax3(),gp_Ax3(gp_Pnt(m.start[0],m.start[1],m.start[2]),gp_Dir(s.z[0],s.z[1],s.z[2]),gp_Dir(s.x[0],s.x[1],s.x[2])));return tr;
}
TopoDS_Shape frameLocal41(const industrial41::Member& m,const industrial41::Section& s){
    const double w=m.width,h=m.height,t=m.wall,l=s.length;TopoDS_Shape outer,inner;
    if(m.kind=="CHS"){
        outer=BRepPrimAPI_MakeCylinder(w/2,l).Shape();
        inner=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0,0,-1),gp_Dir(0,0,1)),w/2-t,l+2).Shape();
    }else if(m.kind=="L"||m.kind=="I"){
        std::vector<std::array<double,2>> xy;
        if(m.kind=="L")xy={{0,0},{w,0},{w,t},{t,t},{t,h},{0,h}};
        else xy={{0,0},{w,0},{w,t},{(w+t)/2,t},{(w+t)/2,h-t},{w,h-t},{w,h},{0,h},{0,h-t},{(w-t)/2,h-t},{(w-t)/2,t},{0,t}};
        BRepBuilderAPI_MakePolygon wire;for(auto p:xy)wire.Add(gp_Pnt(p[0]-w/2,p[1]-h/2,0));wire.Close();
        if(!wire.IsDone())throw std::runtime_error("Invalid profile polygon.");
        return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(wire.Wire()).Face(),gp_Vec(0,0,l)).Shape();
    }else{
        outer=BRepPrimAPI_MakeBox(gp_Pnt(-w/2,-h/2,0),w,h,l).Shape();
        if(m.kind=="RHS")inner=BRepPrimAPI_MakeBox(gp_Pnt(-w/2+t,-h/2+t,-1),w-2*t,h-2*t,l+2).Shape();
    }
    if(inner.IsNull())return outer;BRepAlgoAPI_Cut cut(outer,inner);cut.Build();if(!cut.IsDone()||cut.HasErrors())throw std::runtime_error("Hollow member cut failed.");return cut.Shape();
}
}
bool SceneDocument::createFrameMembers41(const QString& rows,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};
    if(!report||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("A report and a design without live mate networks are required.");
    std::vector<industrial41::Member> members;std::string why;if(!industrial41::parse(rows.toStdString(),&members,&why))return fail(QString::fromStdString(why));
    if(parts_.size()+static_cast<qsizetype>(members.size())>2000)return fail("Scene object limit reached.");
    try{
        SceneDocument staged;staged.parts_=parts_;QSet<QString> scope;QString issue;double net=0,mass=0;
        for(const auto& m:members){industrial41::Section s;if(!industrial41::section(m,&s,&why))return fail(QString::fromStdString(why));
            const auto local=frameLocal41(m,s);if(!validShape(local,&issue))return fail(issue);
            auto shape=BRepBuilderAPI_Transform(local,frameTransform41(m,s),true).Shape();if(!validShape(shape,&issue))return fail(issue);
            int solids=0;for(TopExp_Explorer e(shape,TopAbs_SOLID);e.More();e.Next())++solids;
            const auto volume=volume36(shape);if(solids!=1||!std::isfinite(volume)||std::abs(volume-s.volume)>std::max(1e-5,s.volume*1e-6))return fail("Structural solid count or analytic volume mismatch.");
            Part p;p.id=QUuid::createUuid().toString(QUuid::WithoutBraces);p.name=QString::fromStdString(m.id);p.shape=shape;p.color="#6389a7";
            p.componentDefinitionId=QUuid::createUuid().toString(QUuid::WithoutBraces);p.componentName=p.name;p.occurrenceId=QUuid::createUuid().toString(QUuid::WithoutBraces);
            // Match the scene loader's uppercase and 32-character BOM contract
            // before signing. Keep long member names intact; only the BOM code
            // uses a deterministic shortened identifier.
            const QString bomName=p.name.toUpper();
            p.partNumber=QStringLiteral("FM41-")+bomName;
            if(p.partNumber.size()>32){
                const auto suffix=QString::fromLatin1(QCryptographicHash::hash(bomName.toUtf8(),QCryptographicHash::Sha256).toHex().left(12)).toUpper();
                p.partNumber=QStringLiteral("FM41-")+bomName.left(14)+QStringLiteral("-")+suffix;
            }
            p.revision="A";p.description=QString::fromStdString(m.kind+" square-ended straight member");p.assemblyPath="Structural members";p.materialName=QString::fromStdString(m.material);p.materialDensityKgPerM3=m.density;
            QJsonObject receipt{{"schema","cad-frame-member-41-v1"},{"row",QString::fromStdString(industrial41::encode(m))},{"signature",signature36(p)}};receipt.insert("receipt_sha256",receiptDigest36(receipt));p.frameMemberRecipe41=receipt;
            scope.insert(p.id);staged.parts_.append(std::move(p));net+=s.length;mass+=s.massKg;
        }
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Structural members overlap; shorten or relocate paths explicitly. "+summary36(audit));
        const QString result=QStringLiteral("%1 new solid members; %2 mm total cut length; %3 kg nominal mass. %4. Square ends only. No automatic trimming, joints or load certification.").arg(members.size()).arg(net,0,'f',3).arg(mass,0,'f',3).arg(summary36(audit));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Structural kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
bool SceneDocument::frameStockDemand41(const QStringList& ids,QString* rows,QString* error) const{
    auto fail=[&](const QString& msg){if(error)*error=msg;return false;};if(!rows||ids.isEmpty()||ids.size()>48)return fail("Select 1..48 intact generated structural members.");
    try{QStringList result;QSet<QString> unique;for(const auto& id:ids){if(unique.contains(id))return fail("Duplicate selected member.");unique.insert(id);const auto* p=find(id);if(!p)return fail("Missing structural member.");
        auto receipt=p->frameMemberRecipe41;const auto digest=receipt.take("receipt_sha256").toString();if(digest.isEmpty()||digest!=receiptDigest36(receipt)||receipt.value("schema").toString()!="cad-frame-member-41-v1"||receipt.value("signature").toString()!=signature36(*p))return fail("Structural member receipt is missing, modified or stale: "+p->name);
        std::vector<industrial41::Member> members;std::string why;if(!industrial41::parse(receipt.value("row").toString().toStdString(),&members,&why)||members.size()!=1)return fail("Invalid member recipe.");const auto& m=members.front();industrial41::Section s;if(!industrial41::section(m,&s,&why))return fail(QString::fromStdString(why));
        if(p->materialName!=QString::fromStdString(m.material)||p->materialDensityKgPerM3!=m.density)return fail("Assigned material differs from the original reviewed stock code.");
        const auto local=BRepBuilderAPI_Transform(p->shape,frameTransform41(m,s).Inverted(),true).Shape();Bnd_Box box;BRepBndLib::AddOptimal(local,box,false,false);if(box.IsVoid()||box.IsOpen())return fail("Invalid measured member bounds.");
        double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);const auto volume=volume36(local);
        if(!std::isfinite(volume)||std::abs(volume-s.volume)>std::max(1e-5,s.volume*1e-6)||std::abs(x0+m.width/2)>1e-4||std::abs(x1-m.width/2)>1e-4||std::abs(y0+m.height/2)>1e-4||std::abs(y1-m.height/2)>1e-4||std::abs(z0)>1e-4||std::abs(z1-s.length)>1e-4)return fail("Actual member geometry no longer matches the recipe.");
        result<<QStringLiteral("%1 | %2 | %3 | 1").arg(QString::fromStdString(s.group),p->revision+":"+p->id).arg(z1-z0,0,'f',3);}
        *rows=result.join('\n');if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Structural measurement error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
namespace {
TopoDS_Shape conveyorTool46(const conveyor46::Op& o){
    using K=conveyor46::Kind;
    if(o.kind==K::Box)return BRepPrimAPI_MakeBox(gp_Pnt(o.x,o.y,o.z),o.a,o.b,o.c).Shape();
    auto cylinder=[&](double x){return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(x,o.y,o.z),gp_Dir(0,1,0)),o.a,o.b).Shape();};
    if(o.kind==K::CylinderY)return cylinder(o.x);
    // Full cylinders overlap the rectangular strip by half a circle at each end.
    auto strip=BRepPrimAPI_MakeBox(gp_Pnt(o.x,o.y,o.z-o.a),o.c,o.b,2*o.a).Shape();
    BRepAlgoAPI_Fuse first(strip,cylinder(o.x));first.Build();if(!first.IsDone()||first.HasErrors())throw std::runtime_error("Capsule end fusion failed.");
    BRepAlgoAPI_Fuse second(first.Shape(),cylinder(o.x+o.c));second.Build();if(!second.IsDone()||second.HasErrors())throw std::runtime_error("Capsule end fusion failed.");return second.Shape();
}
}
// A reusable module is a frozen solid snapshot with independent identities.
// The source is held by the caller after loading, so preview/commit use exactly
// the same geometry even if the original file changes while the dialog is open.
bool SceneDocument::insertAssemblySnapshot47(const SceneDocument& source,const QString& group,
        double dx,double dy,double dz,double yawDegrees,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    const composition47::Placement pose{{dx,dy,dz},yawDegrees};
    if(!report||!composition47::validPlacement(pose)||group!=group.trimmed()||
       !QRegularExpression("^[A-Za-z0-9][A-Za-z0-9 _-]{0,47}$").match(group).hasMatch())return fail("Provide a unique group name (1-48 letters/numbers/spaces/_/-), finite translation within 100000 mm and yaw within 360 degrees.");
    if(source.parts_.isEmpty()||source.parts_.size()>500||parts_.size()+source.parts_.size()>2000)return fail("Snapshot body count is outside the supported source or destination limit.");
    if(!source.liveRigidMates_.isEmpty()||!source.liveArticulatedJoints_.isEmpty())return fail("Saved live mate/closed-loop networks cannot yet be imported without losing their constraints. Use tree-jointed or fixed solid source designs.");
    for(const auto& p:parts_)if(p.assemblyPath.compare(group,Qt::CaseInsensitive)==0||p.assemblyPath.startsWith(group+"/",Qt::CaseInsensitive))return fail("Destination group already exists. Choose a new module name.");
    try{
        std::vector<composition47::Body> bodies;
        for(const auto& p:source.parts_){
            if(!p.componentPattern71.isEmpty()||!p.subassemblyPattern74.isEmpty())return fail("Reviewed pattern families cannot yet be remapped by snapshot insertion.");
            if(p.isSurfaceBody||p.shape.IsNull())return fail("Snapshot insertion currently requires solid bodies: "+p.name);
            if(p.assemblyJointType.isEmpty()!=p.assemblyJointParentBodyId.isEmpty()||(!p.assemblyJointType.isEmpty()&&p.assemblyJointType!="Rigid"&&p.assemblyJointType!="Revolute"&&p.assemblyJointType!="Prismatic"))return fail("Invalid source tree joint: "+p.name);
            bodies.push_back({p.id.toStdString(),p.assemblyJointParentBodyId.toStdString(),p.componentDefinitionId.toStdString()});
        }
        composition47::Forest forest;std::string why;if(!composition47::forest(bodies,&forest,&why))return fail(QString::fromStdString(why));
        SceneDocument staged;staged.parts_=parts_;QMap<QString,QString> ids,definitions;QSet<QString> scope;
        auto newId=[](){return QUuid::createUuid().toString(QUuid::WithoutBraces);};
        for(const auto& p:source.parts_)ids.insert(p.id,newId());
        gp_Trsf transform;transform.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),yawDegrees*std::numbers::pi/180);transform.SetTranslationPart(gp_Vec(dx,dy,dz));
        QString issue;int moving=0,tracks=0,frozen=0,drawings=0,recipes=0;
        for(const auto& p:source.parts_){
            const auto path=group+(p.assemblyPath.isEmpty()?QString():"/"+p.assemblyPath);
            if(path.size()>200)return fail("Imported assembly path exceeds 200 characters: "+p.name);
            const auto shape=BRepBuilderAPI_Transform(p.shape,transform,true).Shape();if(!validShape(shape,&issue))return fail(issue);
            Bnd_Box bounds;BRepBndLib::Add(shape,bounds,false);if(bounds.IsVoid()||bounds.IsWhole())return fail("Invalid imported bounds: "+p.name);
            Standard_Real xmin,ymin,zmin,xmax,ymax,zmax;bounds.Get(xmin,ymin,zmin,xmax,ymax,zmax);
            if(!composition47::bounded({xmin,ymin,zmin})||!composition47::bounded({xmax,ymax,zmax}))return fail("Imported solid exceeds the supported world-coordinate bounds: "+p.name);
            const double v=volume36(p.shape),w=volume36(shape);if(!std::isfinite(v)||!std::isfinite(w)||v<=0||std::abs(w-v)>std::max(1e-5,v*1e-8))return fail("Snapshot transform failed volume preservation: "+p.name);
            Part q{ids.value(p.id),staged.uniqueName((group+" | "+p.name).left(108)),shape,p.visible,p.color};
            q.materialName=p.materialName;q.materialDensityKgPerM3=p.materialDensityKgPerM3;q.materialEngineering=p.materialEngineering;
            q.partNumber=p.partNumber;q.description=p.description;q.revision=p.revision;q.assemblyPath=path;q.procurementType=p.procurementType;q.supplier=p.supplier;q.supplierPartNumber=p.supplierPartNumber;
            if(p.componentDefinitionId.isEmpty()){q.componentDefinitionId=newId();q.componentName=p.name.trimmed();}else{if(!definitions.contains(p.componentDefinitionId))definitions.insert(p.componentDefinitionId,newId());q.componentDefinitionId=definitions.value(p.componentDefinitionId);q.componentName=p.componentName;}
            q.occurrenceId=newId();
            const auto xyz=composition47::apply({p.placementX,p.placementY,p.placementZ},pose);if(!composition47::bounded(xyz))return fail("Imported placement exceeds supported range.");q.placementX=xyz.x;q.placementY=xyz.y;q.placementZ=xyz.z;
            q.placementYawDegrees=std::remainder(p.placementYawDegrees+yawDegrees,360.);q.placementPitchDegrees=p.placementPitchDegrees;q.placementRollDegrees=p.placementRollDegrees;
            q.assemblyJointType=p.assemblyJointType;q.assemblyJointParentBodyId=ids.value(p.assemblyJointParentBodyId);
            if(!p.assemblyJointType.isEmpty()){
                const auto origin=composition47::apply({p.jointOriginX,p.jointOriginY,p.jointOriginZ},pose);const auto axis=composition47::rotate({p.jointAxisX,p.jointAxisY,p.jointAxisZ},yawDegrees);
                if(!composition47::bounded(origin)||!composition47::bounded(axis))return fail("Imported joint frame exceeds supported range.");
                q.jointOriginX=origin.x;q.jointOriginY=origin.y;q.jointOriginZ=origin.z;q.jointAxisX=axis.x;q.jointAxisY=axis.y;q.jointAxisZ=axis.z;
                q.jointAngleDegrees=p.jointAngleDegrees;q.jointMinimumDegrees=p.jointMinimumDegrees;q.jointMaximumDegrees=p.jointMaximumDegrees;q.jointTranslationMm=p.jointTranslationMm;q.jointMinimumMm=p.jointMinimumMm;q.jointMaximumMm=p.jointMaximumMm;q.jointMotionKeyframes=p.jointMotionKeyframes;
                q.jointParentCylinderRadius71=p.jointParentCylinderRadius71;q.jointChildCylinderRadius71=p.jointChildCylinderRadius71;q.jointPlaneAnchor74=p.jointPlaneAnchor74;
                if(q.assemblyJointType!="Rigid")++moving;if(!q.jointMotionKeyframes.isEmpty())++tracks;
            }
            if(!p.profileFeature61.isEmpty()||p.hasParametricDefinition||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasConstrainedPolygonDefinition||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty())++frozen;
            if(p.hasDrawingSettings)++drawings;
            if(!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty())++recipes;
            scope.insert(q.id);staged.parts_.append(std::move(q));
        }
        if(!staged.validateCylinderJointAnchors71(&issue))return fail(issue);
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);
        if(audit.overlaps)return fail("Snapshot insertion rejected: "+summary36(audit));
        const QString result=QStringLiteral("UNISSUED independent module '%1': %2 solids; %3 tree roots; %4 independent component definitions; %5 moving joints; %6 saved tracks.\n%7\nFrozen feature/linked bodies: %8; drawing owners not copied: %9; recipe/stock receipt owners not copied: %10. All imported IDs and geometry tokens are new; original project unchanged. No external design link or inherited manufacturing approval. Static current-pose interference only.")
            .arg(group).arg(source.parts_.size()).arg(static_cast<qulonglong>(forest.roots)).arg(static_cast<qulonglong>(forest.definitions)).arg(moving).arg(tracks).arg(summary36(audit)).arg(frozen).arg(drawings).arg(recipes);
        if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Snapshot kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

namespace {
// The legacy tree solver moves rigid B-reps, not feature frames. Reject
// history-bearing moving descendants and external associative dependents.
bool motionRigidScope47(const SceneDocument& doc,QString* error,const QStringList* explicitMoving){
    auto fail=[&](const QString& text){if(error)*error=text;return false;};
    QStringList moving;if(explicitMoving)moving=*explicitMoving;else for(const auto& p:doc.parts())if(!p.jointMotionKeyframes.isEmpty())moving<<p.id;
    for(qsizetype i=0;i<moving.size();++i)for(const auto& p:doc.parts())if(p.assemblyJointParentBodyId==moving[i]&&!moving.contains(p.id))moving<<p.id;
    for(const auto& id:moving){const auto* p=doc.find(id);
        if(!p||p->isSurfaceBody||p->hasParametricDefinition||p->hasConstrainedPolygonDefinition||p->hasShapeFeatureTree||p->hasInterleavedHistory||p->hasFoldedSheetMetalDefinition||p->hasLinkedBoolean||p->hasLinkedSketchExtrusion||p->hasInPlaceSketchFeature||!p->linkedFoldedFlatSourceId.isEmpty())return fail("Whole-scene motion requires rigid occurrence geometry without editable linked feature frames.");
        QStringList impacts;QString issue;if(!doc.linkedBodyImpact(id,&impacts,&issue))return fail(issue);for(const auto& dependent:impacts)if(dependent!=id)return fail("A moving occurrence has an associative dependent: "+p->name);
    }
    return true;
}
}
// Guarded definition synchronization, separate from the legacy explicit command.
// The detached candidate may not silently replace a target's editable history.
// Arbitrary translation-list snapshots, not a parametric pattern feature.
// Reuse duplicate() for identity/placement/material and the exact scene fit audit.
bool SceneDocument::reviewRigidPattern64(const QString& sourceId,const QVector<double>& origin,const QVector<double>& axis,const QVector<QVector<double>>& placements,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};const auto* source=find(sourceId);
    if(!report||!source||source->isSurfaceBody||!source->componentDefinitionId.isEmpty()||!source->externalComponent62.isEmpty()||!source->assemblyJointType.isEmpty()||!source->linkedFoldedFlatSourceId.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Choose an independent unbound solid, not an occurrence or linked flat blank.");
    for(const auto& p:parts_){if(p.assemblyJointParentBodyId==sourceId)return fail("Source is a joint parent.");if(p.assemblyPath==source->assemblyPath&&(!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty()))return fail("Source shares a generated engineering receipt scope.");}
    if(origin.size()!=3||axis.size()!=3||placements.isEmpty()||placements.size()>32)return fail("Provide one axis and 1–32 placements.");
    pattern64::Point o{origin[0],origin[1],origin[2]},a{axis[0],axis[1],axis[2]};std::vector<pattern64::Placement> plan;
    for(const auto& row:placements){if(row.size()!=4)return fail("Each placement requires angle, X, Y, Z.");plan.push_back({row[0],{row[1],row[2],row[3]}});}
    if(!pattern64::valid(o,a,plan))return fail("Invalid or identity placement.");
    try{SceneDocument staged;staged.parts_=parts_;QSet<QString> scope;QString issue;
        for(const auto& p:plan){if(!staged.duplicate(sourceId,0,0,0,&issue))return fail(issue);
            auto& copy=staged.parts_.last();gp_Trsf rotation,translation;rotation.SetRotation(gp_Ax1(gp_Pnt(o[0],o[1],o[2]),gp_Dir(a[0],a[1],a[2])),p.angle*std::numbers::pi/180.0);translation.SetTranslation(gp_Vec(p.offset[0],p.offset[1],p.offset[2]));
            const auto transformed=BRepBuilderAPI_Transform(copy.shape,translation.Multiplied(rotation),true).Shape();if(!validShape(transformed,&issue))return fail(issue);copy.shape=transformed;scope.insert(copy.id);}
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Rigid pattern overlaps: "+summary36(audit));
        *report=QString("UNISSUED rigid snapshot pattern: %1 new independent solids; rotation then world translation. %2. No associative pattern history.").arg(scope.size()).arg(summary36(audit));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::reviewExplicitPattern60(const QString& sourceId,const QVector<QVector<double>>& offsets,
        bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};const auto* source=find(sourceId);
    if(!report||!source||source->isSurfaceBody||offsets.isEmpty()||offsets.size()>32)return fail("Select one solid and 1–32 explicit translation vectors.");
    if(!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty()||!source->assemblyJointType.isEmpty()||
       std::any_of(parts_.cbegin(),parts_.cend(),[&](const Part& p){return p.assemblyJointParentBodyId==sourceId;}))return fail("Pattern requires an unconstrained source, without tree or live joints.");
    for(const auto& p:parts_)if(p.assemblyPath==source->assemblyPath&&(!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty()))return fail("Use the existing engineering receipt workflow for generated assembly scopes.");
    try{SceneDocument staged;staged.parts_=parts_;QSet<QString> scope;QString issue;
        for(const auto& xyz:offsets){if(xyz.size()!=3)return fail("Each pattern vector needs three coordinates.");for(double value:xyz)if(!std::isfinite(value)||std::abs(value)>1e6)return fail("Invalid translation coordinate.");if(std::hypot(std::hypot(xyz[0],xyz[1]),xyz[2])<=1e-6)return fail("Zero pattern displacement is not allowed.");
            if(!staged.duplicate(sourceId,xyz[0],xyz[1],xyz[2],&issue))return fail(issue);scope.insert(staged.parts_.last().id);}
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Pattern copies would interfere: "+summary36(audit));
        *report=QString("UNISSUED translation snapshot pattern: %1 new bodies. Existing source untouched. %2. Feature histories not copied; component occurrences retain definition identity where applicable.").arg(scope.size()).arg(summary36(audit));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

// Revision-bound linear occurrence layout. Existing source and member IDs
// survive spacing edits. Only an explicit reviewed refresh changes the copies.
bool SceneDocument::reviewLinearComponentPattern71(const QString& selectedId,int count,const QVector<double>& spacing,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(revision!=documentRevisionSerial()||!report||!pattern71::validLayout(count,spacing))return fail("Invalid/stale pattern request; choose 2–32 occurrences and valid nonrepeating spacing or rotation.");
    const bool circular=spacing.size()!=3,arbitrary=spacing.size()==7;
    const auto* selected=find(selectedId);if(!selected)return fail("Pattern selection is missing.");
    QString sourceId=selectedId;pattern71::Receipt selectedReceipt;
    if(!selected->componentPattern71.isEmpty()){if(!pattern71::decode(selected->componentPattern71,selectedId,&selectedReceipt))return fail("Invalid member receipt.");sourceId=selectedReceipt.source;}
    const auto* source=find(sourceId);if(!source||source->isSurfaceBody||source->componentDefinitionId.isEmpty()||!source->componentPattern71.isEmpty()||!source->externalComponent62.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Select a free local solid component, outside live networks and external families.");
    auto free=[&](const Part& p){return p.assemblyJointType.isEmpty()&&std::none_of(parts_.cbegin(),parts_.cend(),[&](const Part& q){return q.assemblyJointParentBodyId==p.id;});};
    if(!free(*source))return fail("Pattern source is jointed or has joint descendants.");
    for(const auto& p:parts_)if((p.id==sourceId||(!p.assemblyPath.isEmpty()&&p.assemblyPath==source->assemblyPath))&&(!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty()))return fail("Use the generated machine revision workflow for this scope.");
    QMap<int,QString> members;bool unchanged=true;pattern71::Receipt family;
    for(const auto& p:parts_)if(!p.componentPattern71.isEmpty()&&p.componentPattern71.value("source").toString()==sourceId){
        pattern71::Receipt prior;if(!pattern71::decode(p.componentPattern71,p.id,&prior)||members.contains(prior.index)||p.componentDefinitionId!=source->componentDefinitionId||prior.outputToken!=p.geometryToken||!p.externalComponent62.isEmpty()||!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty()||!free(p)||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||p.hasFoldedSheetMetalDefinition||!p.profileFeature61.isEmpty()||!p.linkedFoldedFlatSourceId.isEmpty())return fail("Pattern member was independently modified or history is incompatible: "+p.name);
        QStringList impacts;QString issue;if(!linkedBodyImpact(p.id,&impacts,&issue))return fail(issue);for(const auto& id:impacts)if(id!=p.id)return fail("Pattern member has a linked dependent: "+p.name);
        if(!members.isEmpty()&&(prior.count!=family.count||prior.spacing!=family.spacing||prior.sourceToken!=family.sourceToken))return fail("Inconsistent existing pattern family.");
        family=prior;members.insert(prior.index,p.id);unchanged=unchanged&&prior.sourceToken==source->geometryToken&&prior.spacing==spacing&&prior.count==count;
    }
    if(!members.isEmpty()&&members.size()!=family.count-1)return fail("Pattern family is incomplete.");
    try{SceneDocument staged;staged.parts_=parts_;QString issue;QSet<QString> scope;
        if(!members.isEmpty()&&unchanged){for(const auto& id:members)scope.insert(id);PairAudit36 audit;if(!audit36(parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Current pattern now overlaps other geometry: "+summary36(audit));*report="Pattern layout and source revision are already current; no changes. "+summary36(audit);if(error)error->clear();return true;}
        // Shrink only when disappearing occurrences have no drawing or model dependencies.
        QSet<QString> removed;for(auto it=members.cbegin();it!=members.cend();++it)if(it.key()>=count)removed.insert(it.value());
        if(!removed.isEmpty()){
            if(hasMotionLinks64())return fail("Clear or review saved motion relationships before reducing pattern count.");
            for(const auto& p:parts_)if(p.hasDrawingSettings){const auto& d=p.drawingSettings;
                if(removed.contains(p.id))return fail("A removed occurrence owns a drawing.");
                for(const auto& id:d.sourceBodyIds)if(removed.contains(id))return fail("A drawing references a removed occurrence.");
                for(const auto& v:d.edgeDimensionAnnotations)if(removed.contains(v.sourceBodyId))return fail("A dimension references a removed occurrence.");
                for(const auto& v:d.gdtFrames)if(removed.contains(v.sourceBodyId))return fail("A tolerance references a removed occurrence.");
                for(const auto& v:d.balloonAnnotations)if(removed.contains(v.sourceBodyId))return fail("A balloon references a removed occurrence.");
            }
            // Reuse ordinary deletion dependency checks on a temporary scene. Strip only
            // the pattern receipts, which normally prevent partial family deletion.
            for(auto& p:staged.parts_)if(p.componentPattern71.value("source").toString()==sourceId)p.componentPattern71={};
            QStringList gone;for(const auto& id:removed)gone.append(id);
            if(!staged.eraseMany(gone,&issue))return fail(issue);
            for(int i=count;i<family.count;++i)members.remove(i);
        }
        if(staged.parts_.size()+count-1-members.size()>2000)return fail("Pattern exceeds scene object limit.");
        if(members.size()<count-1){
            // Generate candidate copies in a one-body temporary scene using the existing
            // occurrence constructor; append only missing ordinals to preserve identities.
            SceneDocument fresh;fresh.parts_.append(*source);
            const bool ok=arbitrary?fresh.linearPatternComponentOccurrences(sourceId,count,source->placementX>0?-1.:1.,0,0,&issue):circular?fresh.circularPatternComponentOccurrences(sourceId,count,spacing[0],spacing[1],spacing[2],spacing[3],&issue):fresh.linearPatternComponentOccurrences(sourceId,count,spacing[0],spacing[1],spacing[2],&issue);
            if(!ok)return fail(issue);
            for(int n=1;n<count;++n)if(!members.contains(n)){auto p=fresh.parts_[n];p.name=staged.uniqueName(p.name);members.insert(n,p.id);p.partNumber=source->partNumber;p.description=source->description;p.revision=source->revision;p.assemblyPath=source->assemblyPath;p.procurementType=source->procurementType;p.supplier=source->supplier;p.supplierPartNumber=source->supplierPartNumber;staged.parts_.append(std::move(p));}
        }
        for(auto& p:staged.parts_){const int n=members.key(p.id,0);if(!n)continue;
            const pattern72::Placement initial{{source->placementX,source->placementY,source->placementZ},source->placementYawDegrees,source->placementPitchDegrees,source->placementRollDegrees};
            pattern72::Placement layout;const pattern72::Vec center{spacing[0],spacing[1],spacing[2]};
            const pattern72::Vec axis=arbitrary?pattern72::Vec{spacing[4],spacing[5],spacing[6]}:pattern72::Vec{0,0,1};
            if(!(arbitrary?pattern72::arbitraryPlacement(initial,center,axis,spacing[3],n,&layout):pattern72::placement(initial,center,circular?spacing[3]:0.,n,&layout)))return fail("Pattern placement or orientation out of range.");
            gp_Trsf tr;if(circular)tr.SetRotation(gp_Ax1(gp_Pnt(spacing[0],spacing[1],spacing[2]),gp_Dir(axis[0],axis[1],axis[2])),n*spacing[3]*std::numbers::pi/180.);else tr.SetTranslation(gp_Vec(n*spacing[0],n*spacing[1],n*spacing[2]));
            auto shape=BRepBuilderAPI_Transform(source->shape,tr,true).Shape();if(!validShape(shape,&issue))return fail(issue);
            p.shape=shape;p.geometryToken=QUuid::createUuid().toString(QUuid::WithoutBraces);p.placementX=layout.position[0];p.placementY=layout.position[1];p.placementZ=layout.position[2];p.placementYawDegrees=layout.yaw;p.placementPitchDegrees=layout.pitch;p.placementRollDegrees=layout.roll;
            p.componentPattern71=pattern71::encode({sourceId,source->geometryToken,p.geometryToken,n,count,spacing});scope.insert(p.id);
        }
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Pattern placement overlaps: "+summary36(audit));
        *report=QString("UNISSUED reviewed %1 pattern: %2 generated members; retained ordinal IDs preserved. %3. Removed members: %4. Drawing and joint review is separate; use explicit refresh after source edits.").arg(arbitrary?"circular arbitrary-axis":circular?"circular Z-axis":"linear").arg(scope.size()).arg(summary36(audit)).arg(removed.size());
        if(commit){checkpoint();parts_=std::move(staged.parts_);}if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
// Apply the identical rigid transform to the B-rep, occurrence pose and saved
// joint frame. Geometry remains frozen in patterned copies by design.
bool SceneDocument::transformSubassemblyMember76(const Part& master,const QVector<double>& step,int count,int ordinal,Part* out,QString* error){
    if(!out)return false;
    const std::vector<double> layout(step.cbegin(),step.cend());
    const pattern72::Placement initial{{master.placementX,master.placementY,master.placementZ},master.placementYawDegrees,master.placementPitchDegrees,master.placementRollDegrees};
    pattern72::Placement pose;
    if(!subassembly76::pose(count,layout,ordinal,initial,&pose)){if(error)*error="Invalid subassembly placement.";return false;}
    gp_Trsf tr;
    if(step.size()==3)tr.SetTranslation(gp_Vec(ordinal*step[0],ordinal*step[1],ordinal*step[2]));
    else tr.SetRotation(gp_Ax1(gp_Pnt(step[0],step[1],step[2]),gp_Dir(step[4],step[5],step[6])),ordinal*step[3]*std::numbers::pi/180.);
    auto shape=BRepBuilderAPI_Transform(master.shape,tr,true).Shape();
    if(!validShape(shape,error))return false;
    Bnd_Box bounds;BRepBndLib::Add(shape,bounds,false);if(bounds.IsVoid()||bounds.IsWhole()){if(error)*error="Invalid subassembly bounds.";return false;}
    Standard_Real x0,y0,z0,x1,y1,z1;bounds.Get(x0,y0,z0,x1,y1,z1);
    if(!composition47::bounded({x0,y0,z0})||!composition47::bounded({x1,y1,z1})){if(error)*error="Subassembly geometry exceeds coordinate bounds.";return false;}
    gp_Pnt origin(master.jointOriginX,master.jointOriginY,master.jointOriginZ);origin.Transform(tr);
    gp_Vec axis(master.jointAxisX,master.jointAxisY,master.jointAxisZ);axis.Transform(tr);
    if(!composition47::bounded({origin.X(),origin.Y(),origin.Z()})||!composition47::bounded({axis.X(),axis.Y(),axis.Z()})){if(error)*error="Invalid transformed joint frame.";return false;}
    out->shape=shape;out->placementX=pose.position[0];out->placementY=pose.position[1];out->placementZ=pose.position[2];out->placementYawDegrees=pose.yaw;out->placementPitchDegrees=pose.pitch;out->placementRollDegrees=pose.roll;
    out->jointOriginX=origin.X();out->jointOriginY=origin.Y();out->jointOriginZ=origin.Z();out->jointAxisX=axis.X();out->jointAxisY=axis.Y();out->jointAxisZ=axis.Z();out->jointPlaneAnchor74=master.jointPlaneAnchor74;
    return true;
}
// Pattern complete rigid subtrees, including nested fixed children. The source
// is associated by stable body IDs and explicit refresh, not a live mate graph.
bool SceneDocument::detachRigidSubassemblyPattern74(const QString& selected,quint64 revision,QString* error){
    const auto* part=find(selected);if(!part||revision!=documentRevisionSerial()){if(error)*error="Invalid or stale subassembly pattern selection.";return false;}
    const auto root=part->subassemblyPattern74.isEmpty()?selected:part->subassemblyPattern74.value("root").toString();
    bool any=false;for(const auto& p:parts_)if(p.subassemblyPattern74.value("root").toString()==root)any=true;
    if(!any){if(error)*error="Select a pattern source root or generated member.";return false;}
    checkpoint();for(auto& p:parts_)if(p.subassemblyPattern74.value("root").toString()==root)p.subassemblyPattern74={};if(error)error->clear();return true;
}
bool SceneDocument::reviewRigidSubassemblyPattern74(const QString& selected,int count,const QVector<double>& step,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!report||revision!=documentRevisionSerial()||!subpattern74::validLayout(count,step)||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork()||hasMotionLinks64())return fail("Use a current local rigid tree, 2–8 total instances and valid linear or circular spacing, outside live networks and saved motion links.");
    const auto* selection=find(selected);if(!selection)return fail("Missing pattern selection.");
    QString rootId,issue;QStringList members;const auto sourceSelection=selection->subassemblyPattern74.isEmpty()?selected:selection->subassemblyPattern74.value("root").toString();
    if(!assemblyPlacementScope36(sourceSelection,&rootId,&members,&issue)||members.size()<2||members.size()>16)return fail("Select a tree of 2–16 rigid solid occurrences.");
    if(!subpattern74::validate(parts_,&issue))return fail(issue);
    SceneDocument source;for(const auto& id:members){const auto* p=find(id);if(!p||p->isSurfaceBody||p->shape.IsNull()||!p->componentPattern71.isEmpty()||!p->subassemblyPattern74.isEmpty()||!p->externalComponent62.isEmpty()||!p->industrialStageRecipe36.isEmpty()||!p->cartesianMachineRecipe37.isEmpty()||!p->industrialRobotRecipe38.isEmpty()||!p->bridgeGantryRecipe40.isEmpty()||!p->frameMemberRecipe41.isEmpty()||(!p->assemblyJointType.isEmpty()&&p->assemblyJointType!="Rigid")||!p->jointMotionKeyframes.isEmpty())return fail("Subassembly patterns require local fixed geometry and no generated machine or external receipts.");source.parts_.append(*p);}
    QMap<int,QMap<QString,QString>> existing;QSet<QString> scope;
    for(const auto& p:parts_)if(p.subassemblyPattern74.value("root").toString()==rootId){subpattern74::Receipt r;
        if(!subpattern74::decode(p.subassemblyPattern74,p.id,&r)||!members.contains(r.member)||p.geometryToken!=r.outputToken||p.hasDrawingSettings||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.profileFeature61.isEmpty()||!p.linkedFoldedFlatSourceId.isEmpty()||!p.externalComponent62.isEmpty())return fail("Existing pattern was modified or has drawing/history dependencies. Refresh requires the original source member inventory.");
        const auto* master=source.find(r.member);if(!master||r.definition!=master->componentDefinitionId||r.parent!=master->assemblyJointParentBodyId)return fail("Source hierarchy or definition identity changed; recreate the reviewed family.");
        QStringList impacts;if(!linkedBodyImpact(p.id,&impacts,&issue))return fail(issue);for(const auto& id:impacts)if(id!=p.id)return fail("A copy has an associative dependent; resolve it before refreshing.");
        existing[r.ordinal].insert(r.member,p.id);scope.insert(p.id);
    }
    if(!existing.isEmpty())for(auto it=existing.cbegin();it!=existing.cend();++it)if(it.value().size()!=members.size())return fail("Source member inventory changed; recreate the family.");
    // Prevent untracked children or drawing references on refreshed copies.
    for(const auto& p:parts_){if(!scope.contains(p.id)&&scope.contains(p.assemblyJointParentBodyId))return fail("A copy has an external joint child.");if(p.hasDrawingSettings){const auto& d=p.drawingSettings;for(const auto& id:d.sourceBodyIds)if(scope.contains(id))return fail("A drawing references a pattern copy.");for(const auto& a:d.edgeDimensionAnnotations)if(scope.contains(a.sourceBodyId))return fail("A dimension references a pattern copy.");for(const auto& a:d.gdtFrames)if(scope.contains(a.sourceBodyId))return fail("A GD&T annotation references a pattern copy.");for(const auto& a:d.balloonAnnotations)if(scope.contains(a.sourceBodyId))return fail("A balloon references a pattern copy.");}}
    try{
        SceneDocument staged;staged.parts_=parts_;
        QStringList removed;
        for(auto it=existing.cbegin();it!=existing.cend();++it)if(it.key()>=count)for(const auto& id:it.value())removed<<id;
        if(!removed.isEmpty()){
            // Remove complete ordinals only, after the dependency review.
            for(auto& p:staged.parts_)if(removed.contains(p.id)){p.subassemblyPattern74={};scope.remove(p.id);}
            if(!staged.eraseMany(removed,&issue))return fail(issue);
        }
        for(int n=1;n<count;++n){
            if(!existing.contains(n)){
                const auto first=staged.parts_.size();QString inserted;
                SceneDocument transformed;transformed.parts_=source.parts_;
                for(int j=0;j<source.parts_.size();++j)if(!transformSubassemblyMember76(source.parts_[j],step,count,n,&transformed.parts_[j],&issue))return fail(issue);
                // Use the existing snapshot import for ID remapping and strict fit.
                if(!staged.insertAssemblySnapshot47(transformed,"Pattern74-"+rootId.left(8)+"-"+QString::number(n),0,0,0,0,true,&inserted,&issue))return fail(issue);
                for(int j=0;j<members.size();++j){auto& copy=staged.parts_[first+j];const auto& master=source.parts_[j];copy.subassemblyPattern74=subpattern74::encode({rootId,master.id,master.assemblyJointParentBodyId,master.componentDefinitionId,master.geometryToken,copy.geometryToken,n,count,step});scope.insert(copy.id);}
            }else{
                for(auto& copy:staged.parts_)if(existing.value(n).values().contains(copy.id)){
                    subpattern74::Receipt r;if(!subpattern74::decode(copy.subassemblyPattern74,copy.id,&r))return fail("Invalid staged receipt.");const auto* master=source.find(r.member);if(!master)return fail("Missing source member.");
                    if(!transformSubassemblyMember76(*master,step,count,n,&copy,&issue))return fail(issue);
                    copy.geometryToken=QUuid::createUuid().toString(QUuid::WithoutBraces);
                    copy.materialName=master->materialName;copy.materialDensityKgPerM3=master->materialDensityKgPerM3;copy.materialEngineering=master->materialEngineering;copy.partNumber=master->partNumber;copy.description=master->description;copy.revision=master->revision;copy.componentName=master->componentName;copy.procurementType=master->procurementType;copy.supplier=master->supplier;copy.supplierPartNumber=master->supplierPartNumber;
                    r.sourceToken=master->geometryToken;r.outputToken=copy.geometryToken;r.step=step;r.count=count;copy.subassemblyPattern74=subpattern74::encode(r);
                }
            }
        }
        if(!subpattern74::validate(staged.parts_,&issue)||!staged.validateCylinderJointAnchors71(&issue))return fail(issue);
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue)||audit.overlaps)return fail(issue.isEmpty()?"Subassembly pattern overlap: "+summary36(audit):issue);
        const auto result=QString("Reviewed rigid tree pattern: %1 source members, %2 generated copies (%3 bodies). %4. Explicit refresh and resizing retain surviving copy IDs, nesting and fixed joints; generated copies have frozen geometry, not independently editable feature history. Static interference only.").arg(members.size()).arg(count-1).arg(scope.size()).arg(summary36(audit));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::reviewComponentSynchronization48(const QString& sourceId,bool commit,QString* report,QString* error){
    return reviewComponentSynchronizationImpl74(sourceId,commit,report,error,false);
}
bool SceneDocument::reviewComponentSynchronizationImpl74(const QString& sourceId,bool commit,QString* report,QString* error,bool deferAnchorCheck){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    const auto* source=find(sourceId);if(!report||!source||source->isSurfaceBody||source->componentDefinitionId.isEmpty())return fail("Select a solid component definition source.");
    if(!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty())return fail("Reviewed synchronization does not yet rebind live mate networks.");
    QSet<QString> scope;for(const auto& p:parts_)if(p.id!=sourceId&&p.componentDefinitionId==source->componentDefinitionId){
        if(p.isSurfaceBody||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.linkedFoldedFlatSourceId.isEmpty()||!p.profileFeature61.isEmpty()||!p.externalComponent62.isEmpty()||!p.componentPattern71.isEmpty()||!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty())return fail("Target has independent editable history or an engineering receipt: "+p.name);
        for(const auto& child:parts_)if(child.id==p.id||child.assemblyJointParentBodyId==p.id){
            if(child.assemblyJointType.isEmpty())continue;
            if(hasMotionLinks64()||!child.jointMotionKeyframes.isEmpty()||(!(child.assemblyJointType=="Rigid"&&child.jointPlaneAnchor74)&&((child.assemblyJointType!="Revolute"&&child.assemblyJointType!="Prismatic")||child.jointParentCylinderRadius71<=0||child.jointChildCylinderRadius71<=0))||((std::abs(child.jointAngleDegrees)>1e-9||std::abs(child.jointTranslationMm)>1e-9)&&!deferAnchorCheck))return fail("Jointed update at a nonzero coordinate requires explicit review and no saved motion links: "+child.name);
        }
        QStringList impacts;QString issue;if(!linkedBodyImpact(p.id,&impacts,&issue))return fail(issue);for(const auto& id:impacts)if(id!=p.id)return fail("Target has an associative dependent: "+p.name);
        scope.insert(p.id);
    }
    if(scope.isEmpty())return fail("No other occurrences share this definition.");
    // Generated machine receipts can be owned by a different body; conservatively
    // avoid changing any occurrence in a receipt-bearing assembly group.
    for(const auto& p:parts_)if(!p.industrialStageRecipe36.isEmpty()||!p.cartesianMachineRecipe37.isEmpty()||!p.industrialRobotRecipe38.isEmpty()||!p.bridgeGantryRecipe40.isEmpty()||!p.frameMemberRecipe41.isEmpty())for(const auto& id:scope){const auto* target=find(id);if(target&&target->assemblyPath==p.assemblyPath)return fail("Target shares a generated-machine or frame receipt scope; use its revision workflow.");}
    try{SceneDocument staged;staged.parts_=parts_;QString issue;if(!staged.synchronizeComponentOccurrencesImpl74(sourceId,&issue,deferAnchorCheck))return fail(issue);
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Updated occurrences would interfere: "+summary36(audit));
        QStringList drawings;for(const auto& p:staged.parts_)if(p.hasDrawingSettings){const auto status=staged.drawingSheetSourceStatus(p.id);for(const auto& id:status.sourceBodyIds)if(scope.contains(id)){drawings<<p.name;break;}}
        const QString text=QStringLiteral("UNISSUED definition update: %1 target occurrences; placement and occurrence IDs preserved.\n%2\nAffected saved drawings (not refreshed or approved): %3").arg(scope.size()).arg(summary36(audit)).arg(drawings.isEmpty()?QStringLiteral("none"):drawings.join(", "));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=text;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

// Refresh ONLY sheet geometry/data tokens after explicit review, and never
// implicitly approve annotations or issue drawings. Entire batch is atomic.
bool SceneDocument::reviewDrawingRefresh48(const QStringList& owners,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||owners.isEmpty()||owners.size()>12)return fail("Select 1-12 saved sheet owners.");
    try{SceneDocument staged;staged.parts_=parts_;staged.drawingReadinessPolicy_=drawingReadinessPolicy_;QSet<QString> seen;QStringList rows;int changed=0;
    for(const auto& id:owners){if(seen.contains(id))return fail("Duplicate sheet owner.");seen.insert(id);const auto* p=staged.find(id);if(!p||!p->hasDrawingSettings)return fail("Missing saved drawing owner.");const auto status=staged.drawingSheetSourceStatus(id);
        if(status.state==DrawingSourceState::MissingBodies||!status.staleAnnotationIds.isEmpty())return fail("Resolve missing sources or stale annotations before refreshing: "+p->name);
        if(status.state==DrawingSourceState::Current){rows<<p->name+": current; unchanged";continue;}
        QString issue;if(!staged.refreshDrawingSheetSource(id,&issue))return fail(issue);if(staged.drawingSheetSourceStatus(id).state!=DrawingSourceState::Current)return fail("Sheet did not resolve to current: "+p->name);++changed;rows<<p->name+": source tokens refreshed (unissued)";
    }
    // Ensure the candidate can actually generate every requested drawing.
    QMap<QString,QByteArray> svg;QMap<QString,DrawingSheetSettings> metadata;QString details,issue;
    if(!staged.buildSavedDrawingSvgBatch(owners,&svg,&metadata,&details,&issue))return fail(issue);
    if(commit&&changed){checkpoint();parts_=std::move(staged.parts_);}*report=QStringLiteral("UNISSUED drawing-source review: %1 changed of %2 selected. No release approval or file export.\n").arg(changed).arg(owners.size())+rows.join('\n');if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

// Repair witnessed edge annotations, refresh source tokens and render all
// selected sheets in a detached transaction. No implicit GD&T approval.
bool SceneDocument::reviewDrawingRepair49(const QStringList& owners,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||owners.isEmpty()||owners.size()>12)return fail("Select 1-12 saved sheet owners.");
    try{SceneDocument staged;staged.parts_=parts_;staged.drawingReadinessPolicy_=drawingReadinessPolicy_;
        QSet<QString> seen;QMap<QString,QStringList> repairs;bool changed=false;QStringList detail;
        for(const auto& id:owners){if(seen.contains(id))return fail("Duplicate sheet owner.");seen.insert(id);const auto* p=staged.find(id);if(!p||!p->hasDrawingSettings)return fail("Missing saved drawing owner.");const auto status=staged.drawingSheetSourceStatus(id);
            if(status.state==DrawingSourceState::MissingBodies)return fail("Missing source bodies: "+p->name);
            for(const auto& gdt:p->drawingSettings.gdtFrames)if(status.staleAnnotationIds.contains(gdt.id))return fail("Stale GD&T requires independent review: "+p->name+" / "+gdt.id);
            if(!status.staleAnnotationIds.isEmpty())repairs.insert(id,status.staleAnnotationIds);
            changed=changed||status.state!=DrawingSourceState::Current||!status.staleAnnotationIds.isEmpty();
        }
        QString issue,repairReport,refreshReport;
        if(!repairs.isEmpty()&&!staged.reviewDrawingEdgeReviewBatch(repairs,&repairReport,&issue))return fail(issue);
        if(!staged.reviewDrawingRefresh48(owners,true,&refreshReport,&issue))return fail(issue);
        if(commit&&changed){checkpoint();parts_=std::move(staged.parts_);}
        *report=QStringLiteral("UNISSUED combined witnessed drawing repair and source refresh. No GD&T or manufacturing approval.\n")+repairReport+"\n"+refreshReport;
        if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::compileSceneMotion47(const QVector<TrackTiming47>& timings,const QVector<TrackRatio47>& requestedRatios,
        bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    auto ratios=requestedRatios;if(!normalizeTransmissionLinks74(&ratios,error))return false;
    if(!report||!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty())return fail("Whole-scene track coordination requires a tree-jointed scene without live mate or closed-loop networks.");
    try{
        std::vector<composition47::Drive> drives;std::vector<composition47::Timing> timeEdits;std::vector<composition47::Relation> links;
        for(const auto& p:parts_){const bool r=p.assemblyJointType=="Revolute";if(!r&&p.assemblyJointType!="Prismatic")continue;
            composition47::Drive d{p.id.toStdString(),r?composition47::Unit::Degrees:composition47::Unit::Millimetres,r?p.jointAngleDegrees:p.jointTranslationMm,r?p.jointMinimumDegrees:p.jointMinimumMm,r?p.jointMaximumDegrees:p.jointMaximumMm,{}};
            for(const auto& k:p.jointMotionKeyframes)d.keys.push_back({k.timeSeconds,k.value});drives.push_back(std::move(d));}
        for(const auto& t:timings)timeEdits.push_back({t.joint.toStdString(),t.start,t.scale});for(const auto& r:ratios)links.push_back({r.leader.toStdString(),r.follower.toStdString(),r.ratio,r.absolute,r.leaderAnchor,r.followerAnchor});
        composition47::Schedule plan;std::string why;if(!composition47::schedule(drives,timeEdits,links,&plan,&why))return fail(QString::fromStdString(why));
        QMap<QString,QVector<JointMotionKeyframe>> tracks;for(const auto& [id,keys]:plan.tracks){QVector<JointMotionKeyframe> converted;for(const auto& k:keys)converted.append({k.timeSeconds,k.coordinate});tracks.insert(QString::fromStdString(id),converted);}
        SceneDocument staged;staged.parts_=parts_;QString rates,issue;if(!staged.previewJointMotionKeyframesBatch(tracks,&rates,&issue)||!staged.setJointMotionKeyframesBatch(tracks,&issue)||!motionRigidScope47(staged,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& p:parts_)scope.insert(p.id);int totalPairs=0;
        for(double seconds:plan.reviewTimes){SceneDocument sample;sample.parts_=staged.parts_;if(!sample.evaluateAssemblyMotionStudy(seconds,&issue))return fail(issue);for(const auto& link:ratios)if(!transmissionCurrent74(sample,link,&issue))return fail(issue);PairAudit36 audit;if(!audit36(sample.parts_,scope,&audit,&issue))return fail(issue);totalPairs+=audit.candidatePairs;if(totalPairs>30000)return fail("Whole-scene sampled review exceeded 30000 total candidate pairs; split the operation.");if(audit.overlaps)return fail(QStringLiteral("Motion schedule rejected at %1 s: %2").arg(seconds,0,'g',12).arg(summary36(audit)));}
        QStringList relationNotes;for(const auto& r:ratios){const auto* leader=find(r.leader);const auto* follower=find(r.follower);relationNotes<<QStringLiteral("%1 -> %2 : %3 %4/%5; %6.").arg(leader->name,follower->name).arg(r.ratio,0,'g',12).arg(follower->assemblyJointType=="Revolute"?"deg":"mm").arg(leader->assemblyJointType=="Revolute"?"deg":"mm").arg(r.absolute?QStringLiteral("absolute anchors leader %1, follower %2").arg(r.leaderAnchor,0,'g',14).arg(r.followerAnchor,0,'g',14):QStringLiteral("follower current coordinate and leader first key"));}
        const auto result=QStringLiteral("UNISSUED coordinated whole-scene schedule: %1 saved tracks, %2 seconds, %3 review poses (every distinct knot, time zero and interval midpoints), %4 candidate pairs; no overlap >0.0001 mm^3.\n%5\n%6\nKeyframes only; no live ratio constraint, continuous swept collision guarantee, dynamic load or controller program. Tracks hold first/last values outside their time range. Review poses are not applied by saving tracks.").arg(tracks.size()).arg(plan.duration,0,'g',12).arg(static_cast<qulonglong>(plan.reviewTimes.size())).arg(totalPairs).arg(relationNotes.join('\n'),rates);
        if(commit&&!setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Motion review kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::reviewSceneMotionTime47(double seconds,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||!std::isfinite(seconds)||seconds<0||seconds>3600||!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty())return fail("Use a valid time and a tree-jointed scene without live networks.");
    try{SceneDocument staged;staged.parts_=parts_;QString issue;if(!motionRigidScope47(staged,&issue)||!staged.evaluateAssemblyMotionStudy(seconds,&issue))return fail(issue);QSet<QString> scope;for(const auto& p:parts_)scope.insert(p.id);PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Whole-scene pose rejected: "+summary36(audit));
        QStringList rows;for(const auto& p:staged.parts_)if(!p.jointMotionKeyframes.isEmpty()){const bool r=p.assemblyJointType=="Revolute";rows<<QStringLiteral("%1: %2 %3").arg(p.name).arg(r?p.jointAngleDegrees:p.jointTranslationMm,0,'g',12).arg(r?"deg":"mm");}
        const auto result=QStringLiteral("Whole-scene nominal pose at %1 s (%2 tracked joints).\n%3\n%4\nStatic target only; no path from the current pose is certified.").arg(seconds,0,'g',12).arg(rows.size()).arg(rows.join('\n'),summary36(audit));
        if(commit&&staged.canUndo()){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Scene pose kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

namespace {
bool transmissionCurrent74(const SceneDocument& doc,const SceneDocument::TrackRatio47& link,QString* error){
    const auto n=link.nominalGeometry74;if(n.isEmpty())return true;
    const auto* a=doc.find(link.leader);const auto* b=doc.find(link.follower);
    auto fail=[&](){if(error)*error="Saved nominal transmission geometry no longer matches its joint axes or ratio. Review or clear the saved relationship.";return false;};
    if(!a||!b||a->assemblyJointType!="Revolute"||a->assemblyJointParentBodyId.isEmpty()||a->assemblyJointParentBodyId!=b->assemblyJointParentBodyId)return fail();
    const joint71::Cylinder x{{a->jointOriginX,a->jointOriginY,a->jointOriginZ},{a->jointAxisX,a->jointAxisY,a->jointAxisZ},1};double ratio=0,distance=0;bool ok=false;
    const int teeth=n.value("teeth").toInt();const double module=n.value("module").toDouble(),tolerance=n.value("tolerance").toDouble();
    if(n.value("kind").toString()=="external_gear"&&b->assemblyJointType=="Revolute"){
        const joint71::Cylinder y{{b->jointOriginX,b->jointOriginY,b->jointOriginZ},{b->jointAxisX,b->jointAxisY,b->jointAxisZ},1};ok=joint71::externalGearRatio(x,y,teeth,n.value("follower_teeth").toInt(),module,tolerance,&ratio,&distance);
    }else if(n.value("kind").toString()=="rack_pinion"&&b->assemblyJointType=="Prismatic"){
        const auto p=n.value("pitch_point").toArray();if(p.size()!=3)return fail();ok=joint71::rackPinionRatio(x,{p[0].toDouble(),p[1].toDouble(),p[2].toDouble()},{b->jointAxisX,b->jointAxisY,b->jointAxisZ},teeth,module,tolerance,&ratio,&distance);
    }
    return ok&&std::abs(ratio-link.ratio)<=1e-10*std::max(1.,std::abs(ratio))?true:fail();
}
}
bool SceneDocument::normalizeTransmissionLinks74(QVector<TrackRatio47>* links,QString* error) const{
    if(!links)return false;
    if(hasMotionLinks64()){
        QVector<TrackRatio47> saved;if(!motion64::decode(motionLinks64_,&saved,error))return false;
        for(const auto& prior:saved)if(!prior.nominalGeometry74.isEmpty()){
            bool found=false;for(auto& link:*links)if(link.follower==prior.follower){
                if(!std::isfinite(link.ratio)||!std::isfinite(link.leaderAnchor)||!std::isfinite(link.followerAnchor)||link.leader!=prior.leader||!link.absolute||std::abs(link.ratio-prior.ratio)>5.1e-10||std::abs(link.leaderAnchor-prior.leaderAnchor)>5.1e-10||std::abs(link.followerAnchor-prior.followerAnchor)>5.1e-10||(!link.nominalGeometry74.isEmpty()&&link.nominalGeometry74!=prior.nominalGeometry74)){if(error)*error="Clear the saved nominal transmission before changing its relationship.";return false;}
                link=prior;found=true;break;
            }if(!found){if(error)*error="Include saved nominal transmissions or explicitly clear the saved project links.";return false;}
        }
    }
    for(const auto& link:*links)if(!transmissionCurrent74(*this,link,error))return false;return true;
}
bool SceneDocument::reviewExternalGearPair71(const QString& leader,const QString& follower,int leaderTeeth,int followerTeeth,double module,double tolerance,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!report||revision!=documentRevisionSerial()||leader==follower||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Invalid/stale gear review or incompatible live network.");
    const auto* a=find(leader);const auto* b=find(follower);
    if(!a||!b||a->assemblyJointType!="Revolute"||b->assemblyJointType!="Revolute"||a->assemblyJointParentBodyId.isEmpty()||a->assemblyJointParentBodyId!=b->assemblyJointParentBodyId)return fail("Select two revolute components with the same direct parent, leader first.");
    QString issue;if(!validateCylinderJointAnchors71(&issue))return fail(issue);
    const joint71::Cylinder x{{a->jointOriginX,a->jointOriginY,a->jointOriginZ},{a->jointAxisX,a->jointAxisY,a->jointAxisZ},1},y{{b->jointOriginX,b->jointOriginY,b->jointOriginZ},{b->jointAxisX,b->jointAxisY,b->jointAxisZ},1};
    double ratio=0,distance=0;if(!joint71::externalGearRatio(x,y,leaderTeeth,followerTeeth,module,tolerance,&ratio,&distance))return fail("Axes must be parallel at nominal pitch centre distance; verify tooth counts, module and tolerance (maximum module/4).");
    QVector<TrackRatio47> links;if(hasMotionLinks64()&&!readMotionLinks64(&links,&issue))return fail(issue);
    for(const auto& l:links)if(l.follower==follower)return fail("Follower already has a saved relationship; review or clear the existing motion definition first.");
    links.append({leader,follower,ratio,true,a->jointAngleDegrees,b->jointAngleDegrees,QJsonObject{{"kind","external_gear"},{"teeth",leaderTeeth},{"follower_teeth",followerTeeth},{"module",module},{"tolerance",tolerance}}});
    QVector<TrackRatio47> checked;if(!motion64::decode(motion64::encode(parts_,links),&checked,&issue))return fail(issue);
    const auto text=QString("Nominal external spur gear pair: %1:%2 teeth, module %3 mm; axis distance %4 mm; signed follower/leader ratio %5. Current angles are saved as absolute anchors. Use reviewed linked pose to drive. Nominal tooth counts, module and tolerance are saved and revalidated on linked pose review. No tooth contact, backlash or shaft/bearing fit certification.").arg(leaderTeeth).arg(followerTeeth).arg(module).arg(distance).arg(ratio,0,'g',12);
    if(commit&&!storeMotionLinks64(links,error))return false;*report=text;if(error)error->clear();return true;
}
bool SceneDocument::reviewRackPinion72(const QString& pinion,const QString& rack,int teeth,double module,double tolerance,const QVector<double>& pitchPoint,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!report||pitchPoint.size()!=3||revision!=documentRevisionSerial()||pinion==rack||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Invalid/stale rack review or incompatible live network.");
    const auto* a=find(pinion);const auto* b=find(rack);
    if(!a||!b||a->assemblyJointType!="Revolute"||b->assemblyJointType!="Prismatic"||a->assemblyJointParentBodyId.isEmpty()||a->assemblyJointParentBodyId!=b->assemblyJointParentBodyId)return fail("Select a revolute pinion then a prismatic rack, with the same direct parent. Supply an authored world-space point on the rack pitch line.");
    QString issue;if(!validateCylinderJointAnchors71(&issue))return fail(issue);
    const joint71::Cylinder x{{a->jointOriginX,a->jointOriginY,a->jointOriginZ},{a->jointAxisX,a->jointAxisY,a->jointAxisZ},1};
    double ratio=0,distance=0;if(!joint71::rackPinionRatio(x,{pitchPoint[0],pitchPoint[1],pitchPoint[2]},{b->jointAxisX,b->jointAxisY,b->jointAxisZ},teeth,module,tolerance,&ratio,&distance))return fail("Rack pitch line must be perpendicular to the pinion axis and offset by its nominal pitch radius.");
    QVector<TrackRatio47> links;if(hasMotionLinks64()&&!readMotionLinks64(&links,&issue))return fail(issue);
    for(const auto& l:links)if(l.follower==rack)return fail("Rack already has a saved relationship; review or clear it first.");
    links.append({pinion,rack,ratio,true,a->jointAngleDegrees,b->jointTranslationMm,QJsonObject{{"kind","rack_pinion"},{"teeth",teeth},{"module",module},{"tolerance",tolerance},{"pitch_point",QJsonArray{pitchPoint[0],pitchPoint[1],pitchPoint[2]}}}});
    QVector<TrackRatio47> checked;if(!motion64::decode(motion64::encode(parts_,links),&checked,&issue))return fail(issue);
    *report=QString("Nominal rack/pinion: %1 teeth, module %2 mm, pitch-line offset %3 mm, signed travel %4 mm/degree. Current coordinates are absolute anchors. Nominal parameters and authored world pitch point are persisted and revalidated. Moving the mechanism may require pitch-point review. No tooth contact or backlash validation.").arg(teeth).arg(module).arg(distance).arg(ratio,0,'g',12);
    if(commit&&!storeMotionLinks64(links,error))return false;if(error)error->clear();return true;
}
bool SceneDocument::storeMotionLinks64(const QVector<TrackRatio47>& requested,QString* error){
    auto links=requested;if(!normalizeTransmissionLinks74(&links,error))return false;
    if(hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork()){setError(error,"Project links require tree joints.");return false;}
    for(const auto& link:links)if(!link.absolute){setError(error,"Use absolute anchors.");return false;}
    const auto proposed=motion64::encode(parts_,links);QVector<TrackRatio47> checked;
    if(!motion64::decode(proposed,&checked,error))return false;
    for(const auto& link:checked)if(!transmissionCurrent74(*this,link,error))return false;
    if(proposed!=motionLinks64_){checkpoint();motionLinks64_=proposed;}return true;
}
bool SceneDocument::readMotionLinks64(QVector<TrackRatio47>* links,QString* error) const{
    if(!links||motionLinks64_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork()||motionLinks64_.value("inventory").toArray()!=motion64::inventory(parts_)){
        setError(error,"No compatible saved motion definition; review current joints or clear the saved definition.");return false;}
    QVector<TrackRatio47> parsed;if(!motion64::decode(motionLinks64_,&parsed,error))return false;
    for(const auto& link:parsed)if(!transmissionCurrent74(*this,link,error))return false;
    *links=std::move(parsed);return true;
}
void SceneDocument::clearMotionLinks64(){if(!motionLinks64_.isEmpty()){checkpoint();motionLinks64_={};}}

bool SceneDocument::reviewLinkedPose50(const QVector<TrackRatio47>& requestedLinks,const QMap<QString,double>& roots,
        bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    auto links=requestedLinks;if(!normalizeTransmissionLinks74(&links,error))return false;
    if(!report||links.isEmpty()||roots.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Provide absolute links and independent target coordinates in a tree-jointed scene.");
    try{
        std::vector<relations49::Joint> joints;std::vector<relations49::Link> graph;std::map<std::string,double> requested,resolved;
        for(const auto& p:parts_){const bool r=p.assemblyJointType=="Revolute";if(!r&&p.assemblyJointType!="Prismatic")continue;joints.push_back({p.id.toStdString(),r?p.jointAngleDegrees:p.jointTranslationMm,r?p.jointMinimumDegrees:p.jointMinimumMm,r?p.jointMaximumDegrees:p.jointMaximumMm});}
        QString nominalIssue;for(const auto& link:links)if(!transmissionCurrent74(*this,link,&nominalIssue))return fail(nominalIssue);
        for(const auto& link:links){if(!link.absolute)return fail("Direct pose requires absolute anchors.");graph.push_back({link.leader.toStdString(),link.follower.toStdString(),{link.leaderAnchor,link.followerAnchor,link.ratio}});}
        for(auto it=roots.cbegin();it!=roots.cend();++it)requested.emplace(it.key().toStdString(),it.value());
        std::string why;if(!relations49::resolve(joints,graph,requested,&resolved,&why))return fail(QString::fromStdString(why));
        QMap<QString,double> targets;QStringList moving;
        for(const auto& j:joints){const double value=resolved.at(j.id);const QString id=QString::fromStdString(j.id);if(value!=j.current){targets.insert(id,value);moving<<id;}}
        QString issue;if(!motionRigidScope47(*this,&issue,&moving))return fail(issue);
        SceneDocument staged;staged.parts_=parts_;if(!targets.isEmpty()&&!staged.solveAssemblyPose(targets,&issue))return fail(issue);
        for(const auto& link:links)if(!transmissionCurrent74(staged,link,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& p:parts_)scope.insert(p.id);PairAudit36 audit;
        if(!audit36(staged.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Linked target pose rejected: "+summary36(audit));
        QStringList rows;for(const auto& j:joints){const auto* p=staged.find(QString::fromStdString(j.id));const bool r=p->assemblyJointType=="Revolute";const double value=r?p->jointAngleDegrees:p->jointTranslationMm;if(std::abs(value-resolved.at(j.id))>1e-7)return fail("Solved coordinate differs from reviewed link target.");rows<<QStringLiteral("%1 [%2]: %3 %4").arg(p->name,p->id).arg(value,0,'g',15).arg(r?"deg":"mm");}
        const QString result=QStringLiteral("UNISSUED linked static target: %1 changed joints. Saved tracks unchanged. No transition, continuous collision or dynamic guarantee.\n%2\n%3").arg(targets.size()).arg(rows.join('\n'),summary36(audit));
        if(commit&&!targets.isEmpty()){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}

bool SceneDocument::createConveyorMachine46(const conveyor46::Input& input,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){if(error)*error=s;return false;};
    if(!report||!parts_.isEmpty()||hasLiveRigidMateNetwork()||hasLiveArticulatedNetwork())return fail("Start a new empty design. Existing bodies will not be replaced.");
    conveyor46::Plan plan;std::string why;if(!conveyor46::make(input,&plan,&why))return fail(QString::fromStdString(why));
    try{
        SceneDocument staged;QString issue,frameReport;
        if(!staged.createFrameMembers41(QString::fromStdString(plan.frame.rows),true,&frameReport,&issue))return fail(issue);
        const auto frameCount=staged.parts_.size();QStringList ids;const auto prefix=QString::fromStdString(input.frame.prefix);
        for(const auto& def:plan.bodies){TopoDS_Shape shape;
            for(const auto& op:def.ops){const auto tool=conveyorTool46(op);if(!validShape(tool,&issue))return fail(issue);
                const double before=volume36(shape);if(shape.IsNull()){if(op.cut)return fail("Invalid conveyor recipe.");shape=tool;}
                else if(op.cut){BRepAlgoAPI_Cut cut(shape,tool);cut.Build();if(!cut.IsDone()||cut.HasErrors())return fail("Conveyor machining failed.");shape=cut.Shape();}
                else{BRepAlgoAPI_Fuse fuse(shape,tool);fuse.Build();if(!fuse.IsDone()||fuse.HasErrors())return fail("Conveyor fusion failed.");shape=fuse.Shape();}
                if(!validShape(shape,&issue))return fail(issue);const double after=volume36(shape);
                if(!std::isfinite(after)||after<=0||(op.cut&&after>=before-1e-7)||(!op.cut&&after<=before+1e-7))return fail("Conveyor recipe did not change material as expected.");}
            int solids=0;for(TopExp_Explorer e(shape,TopAbs_SOLID);e.More();e.Next())++solids;
            if(solids!=1||std::abs(volume36(shape)-def.volume)>std::max(1e-5,def.volume*1e-6))return fail("Conveyor solid volume or count mismatch.");
            Part part;part.id=QUuid::createUuid().toString(QUuid::WithoutBraces);part.name=prefix+" - "+QString::fromStdString(def.role);part.shape=shape;staged.parts_.append(part);
            const auto id=part.id;const auto code=QString::fromStdString(def.code);
            if(!staged.makeComponent(id,part.name,&issue)||!staged.setPartMetadata(id,"CV46-"+code,"Nominal conveyor component", "A","Conveyors/"+prefix,code=="BELT"?"Purchased":"Manufactured",QString(),QString(),&issue)||!staged.setMaterial(id,code=="BELT"?"Nominal belt polymer":code=="WORK"?"Nominal aluminium":"Nominal steel",def.density,&issue)||!staged.setColor(id,code=="BELT"?"#39434d":code=="WORK"?"#d9a44c":"#8b9aa8",&issue))return fail(issue);
            ids<<id;
        }
        // Attach only the new machine components; the original structural members
        // stay unmodified so their existing stock receipts remain valid.
        for(int i:{1,2,3,6})if(!staged.addRigidJoint(ids[0],ids[i],&issue))return fail(issue);
        for(int i:{4,5})if(!staged.addRevoluteJoint(ids[0],ids[i],i==4?plan.x0:plan.x1,0,plan.z,0,1,0,-3600,3600,&issue))return fail(issue);
        if(!staged.addPrismaticJoint(ids[0],ids[7],1,0,0,-5,plan.travelMax,&issue))return fail(issue);
        QVector<JointMotionKeyframe> rotary,linear;for(const auto& k:plan.keys){rotary.append({k.time,k.angle});linear.append({k.time,k.travel});}
        QMap<QString,QVector<JointMotionKeyframe>> tracks{{ids[4],rotary},{ids[5],rotary},{ids[7],linear}};
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue)||!motionRigidScope47(staged,&issue))return fail(issue);
        QSet<QString> scope;for(const auto& p:staged.parts_)scope.insert(p.id);int pairs=0;
        for(double fraction:{0.,.5,1.}){SceneDocument sample;sample.parts_=staged.parts_;QMap<QString,double> targets{{ids[4],plan.keys.back().angle*fraction},{ids[5],plan.keys.back().angle*fraction},{ids[7],input.index*fraction}};
            if(!sample.solveAssemblyPose(targets,&issue))return fail(issue);PairAudit36 audit;if(!audit36(sample.parts_,scope,&audit,&issue))return fail(issue);if(audit.overlaps)return fail("Conveyor sample overlap: "+summary36(audit));pairs+=audit.candidatePairs;}
        QStringList stockIds;for(qsizetype i=0;i<frameCount;++i)stockIds<<staged.parts_[i].id;QString stockRows;
        if(!staged.frameStockDemand41(stockIds,&stockRows,&issue))return fail("Stock receipt changed during conveyor assembly: "+issue);
        const auto result=QStringLiteral("UNISSUED nominal conveyor | %1 solids (%2 structural, 8 machine); 2 rotary + 1 prismatic joints; %3 stored synchronized keyframes per moving joint.\nBelt neutral length %4 mm; straight index %5 mm; travel capacity %6 mm; analytic duration %7 s; roller angle %8 deg.\nAdded nominal mass %9 kg; %10 candidate pairs across three poses, no positive-volume overlap above 0.0001 mm^3.\n%11\nStock receipts verified. Static belt envelope and piecewise-linear joint tracks, NOT a persistent motion-link constraint, flexible belt, traction, dynamics, bearing/weld/load rating or safety approval.").arg(staged.parts_.size()).arg(frameCount).arg(plan.keys.size()).arg(plan.beltLength,0,'f',3).arg(input.index,0,'f',3).arg(plan.travelMax,0,'f',3).arg(plan.seconds,0,'f',3).arg(plan.keys.back().angle,0,'f',3).arg(plan.addedMassKg,0,'f',3).arg(pairs).arg(frameReport);
        if(commit){checkpoint();parts_=std::move(staged.parts_);}*report=result;if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QStringLiteral("Conveyor kernel error: %1").arg(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
} // namespace cad

namespace cad {
namespace {
// Read the exact immutable bytes used in the review; no pathname is retained.
bool loadExternal62(const QByteArray& bytes,package53::Package* package,SceneDocument* scene,QString* error){
    if(!package53::decode(bytes,package,error))return false;
    QTemporaryDir temp;if(!temp.isValid())return package53::fail(error,"Cannot create detached model validation directory.");
    const auto path=temp.filePath("component.cadscene");
    if(!package53::writeNew(path,package->scene,error)||!scene->load(path,error))return false;
    if(scene->parts().size()!=1)return package53::fail(error,"External revision binding requires a single-solid package. Use independent assembly insertion for multiple bodies.");
    const auto& p=scene->parts().first();
    if(p.isSurfaceBody||p.shape.IsNull()||!p.componentDefinitionId.isEmpty()||!p.externalComponent62.isEmpty()||!p.assemblyJointType.isEmpty())return package53::fail(error,"Publish an independent single solid, without component placement or nested links.");
    int solids=0;for(TopExp_Explorer e(p.shape,TopAbs_SOLID);e.More();e.Next())++solids;
    if(solids!=1||!std::isfinite(volume36(p.shape))||volume36(p.shape)<=1e-7)return package53::fail(error,"External component requires one positive-volume solid.");
    return true;
}
gp_Trsf occurrencePlacement62(const Part& p){
    gp_Trsf t,pitch,roll;
    t.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),p.placementYawDegrees*std::numbers::pi/180.0);
    pitch.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,1,0)),p.placementPitchDegrees*std::numbers::pi/180.0);
    roll.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),p.placementRollDegrees*std::numbers::pi/180.0);
    t.Multiply(pitch);t.Multiply(roll);t.SetTranslationPart(gp_Vec(p.placementX,p.placementY,p.placementZ));return t;
}
bool equalSolid62(const TopoDS_Shape& a,const TopoDS_Shape& b){
    const auto av=volume36(a),bv=volume36(b);if(!std::isfinite(av)||!std::isfinite(bv)||av<=1e-7||bv<=1e-7)return false;
    const double tolerance=std::max(1e-9,std::max(av,bv)*1e-8);if(std::abs(av-bv)>tolerance)return false;
    BRepAlgoAPI_Common common(a,b);common.Build();if(!common.IsDone()||common.HasErrors()||common.Shape().IsNull())return false;
    const auto cv=volume36(common.Shape());return std::isfinite(cv)&&std::abs(av-cv)<=tolerance&&std::abs(bv-cv)<=tolerance;
}
bool boundedSolid62(const TopoDS_Shape& shape){
    Bnd_Box b;BRepBndLib::Add(shape,b,false);if(b.IsVoid()||b.IsWhole())return false;
    double x,y,z,X,Y,Z;b.Get(x,y,z,X,Y,Z);return composition47::bounded({x,y,z})&&composition47::bounded({X,Y,Z});
}
bool externalScope62(const SceneDocument& scene,const Part& p,QString* error){
    if(p.isSurfaceBody||p.hasParametricDefinition||p.hasConstrainedPolygonDefinition||p.hasShapeFeatureTree||p.hasInterleavedHistory||p.hasFoldedSheetMetalDefinition||p.hasLinkedBoolean||p.hasLinkedSketchExtrusion||p.hasInPlaceSketchFeature||!p.profileFeature61.isEmpty()||!p.linkedFoldedFlatSourceId.isEmpty()||!p.featureInspectionNotes.isEmpty()||!p.assemblyJointType.isEmpty())return package53::fail(error,"External instance has editable history, a joint or inspection notes: "+p.name);
    for(const auto& q:scene.parts()){
        if(q.assemblyJointParentBodyId==p.id)return package53::fail(error,"External instance has a joint descendant: "+p.name);
        if((q.id==p.id||q.assemblyPath==p.assemblyPath)&&(!q.industrialStageRecipe36.isEmpty()||!q.cartesianMachineRecipe37.isEmpty()||!q.industrialRobotRecipe38.isEmpty()||!q.bridgeGantryRecipe40.isEmpty()||!q.frameMemberRecipe41.isEmpty()))return package53::fail(error,"External instance shares an engineering receipt scope: "+p.name);
    }
    QStringList impact;if(!scene.linkedBodyImpact(p.id,&impact,error))return false;
    for(const auto& id:impact)if(id!=p.id)return package53::fail(error,"External instance has an associative dependent: "+p.name);
    return true;
}
}
bool SceneDocument::reviewExternalComponentInsert62(const QByteArray& bytes,double x,double y,double z,double yaw,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){return package53::fail(error,s);};
    if(!report||revision!=documentRevisionSerial()||parts_.size()>=2000||!composition47::validPlacement({{x,y,z},yaw}))return fail("Stale review, invalid placement or scene limit.");
    if(!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty())return fail("External insertion requires no live mate networks.");
    if(!external62::validate(parts_,error))return false;
    try{
        package53::Package package;SceneDocument source;if(!loadExternal62(bytes,&package,&source,error))return false;
        const auto family=external62::family(package.metadata),digest=external62::digest(bytes);
        QString definition,componentName;int count=0;
        for(const auto& p:parts_)if(!p.externalComponent62.isEmpty()&&p.externalComponent62.value("family").toString()==family){
            if(p.externalComponent62.value("digest").toString()!=digest)return fail("This family is pinned to another package revision. Adopt that revision first.");
            if(!externalScope62(*this,p,error))return false;
            const auto expected=BRepBuilderAPI_Transform(source.parts().first().shape,occurrencePlacement62(p),true).Shape();
            if(!equalSolid62(p.shape,expected))return fail("Existing instance differs from the pinned package: "+p.name);
            definition=p.componentDefinitionId;componentName=p.componentName;++count;
        }
        if(count>=128)return fail("External family limit: 128 occurrences.");
        auto newId=[](){return QUuid::createUuid().toString(QUuid::WithoutBraces);};
        const auto& original=source.parts().first();SceneDocument staged;staged.parts_=parts_;
        Part p{newId(),staged.uniqueName(package.metadata.name.left(108)),original.shape,original.visible,original.color};
        p.componentDefinitionId=definition.isEmpty()?newId():definition;p.componentName=definition.isEmpty()?package.metadata.name:componentName;p.occurrenceId=newId();
        p.placementX=x;p.placementY=y;p.placementZ=z;p.placementYawDegrees=yaw;
        p.materialName=original.materialName;p.materialDensityKgPerM3=original.materialDensityKgPerM3;p.materialEngineering=original.materialEngineering;
        p.partNumber=original.partNumber;p.description=original.description;p.revision=original.revision;p.procurementType=original.procurementType;p.supplier=original.supplier;p.supplierPartNumber=original.supplierPartNumber;
        p.shape=BRepBuilderAPI_Transform(original.shape,occurrencePlacement62(p),true).Shape();
        if(!validShape(p.shape,error)||!boundedSolid62(p.shape))return fail("Placed solid is invalid or outside permitted coordinates.");
        p.externalComponent62=external62::record(p,family,digest,package.metadata.version);const auto id=p.id;staged.parts_.append(std::move(p));
        if(!external62::validate(staged.parts_,error))return false;
        PairAudit36 audit;if(!audit36(staged.parts_,QSet<QString>{id},&audit,error))return false;if(audit.overlaps)return fail("Placement rejected: "+summary36(audit));
        *report=QString("UNISSUED external component %1 / %2 (%3)\nPackage SHA-256: %4\nFamily occurrences after insertion: %5\n%6\nGeometry snapshot bound to exact package bytes; source history not copied. Keep original package for future revision review. No publisher authentication.").arg(package.metadata.name,package.metadata.version,package.metadata.author,digest).arg(count+1).arg(summary36(audit));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
bool SceneDocument::reviewExternalComponentUpdate62(const QString& id,const QByteArray& oldBytes,const QByteArray& newBytes,quint64 revision,bool commit,QString* report,QString* error){
    auto fail=[&](const QString& s){return package53::fail(error,s);};const auto* owner=find(id);
    if(!report||revision!=documentRevisionSerial()||!owner||owner->externalComponent62.isEmpty())return fail("Select a bound occurrence and review the current document.");
    if(!liveRigidMates_.isEmpty()||!liveArticulatedJoints_.isEmpty())return fail("Revision adoption requires no live mate networks.");
    if(!external62::validate(parts_,error))return false;
    try{
        package53::Package oldPackage,newPackage;SceneDocument oldSource,newSource;
        if(!loadExternal62(oldBytes,&oldPackage,&oldSource,error)||!loadExternal62(newBytes,&newPackage,&newSource,error))return false;
        const auto family=external62::family(oldPackage.metadata),oldDigest=external62::digest(oldBytes),newDigest=external62::digest(newBytes);
        if(family!=external62::family(newPackage.metadata)||oldPackage.metadata.license!=newPackage.metadata.license)return fail("Declared name/author or reuse terms changed; import as a separately reviewed family instead.");
        std::vector<revision62::Binding> rows;QSet<QString> scope;
        for(const auto& p:parts_)if(p.componentDefinitionId==owner->componentDefinitionId){revision62::Binding b;if(!external62::decode(p,&b,error))return false;rows.push_back(std::move(b));scope.insert(p.id);}
        if(!revision62::adoption(rows,family.toStdString(),oldDigest.toStdString(),oldPackage.metadata.version.toStdString(),newDigest.toStdString(),newPackage.metadata.version.toStdString()))return fail("Original package does not match all bindings, or proposed revision has the same label/digest. Resolve revision conflict first.");
        SceneDocument staged;staged.parts_=parts_;QStringList affected;
        for(auto& p:staged.parts_)if(scope.contains(p.id)){
            if(!externalScope62(*this,p,error))return false;
            const auto pose=occurrencePlacement62(p);
            const auto expected=BRepBuilderAPI_Transform(oldSource.parts().first().shape,pose,true).Shape();
            if(!equalSolid62(p.shape,expected))return fail("Instance diverged from its original package at the stored pose: "+p.name);
            const auto replacement=BRepBuilderAPI_Transform(newSource.parts().first().shape,pose,true).Shape();
            if(!validShape(replacement,error)||!boundedSolid62(replacement))return fail("New revision has invalid or unbounded geometry: "+p.name);
            p.shape=replacement;p.geometryToken=QUuid::createUuid().toString(QUuid::WithoutBraces);p.externalComponent62=external62::record(p,family,newDigest,newPackage.metadata.version);
        }
        if(!external62::validate(staged.parts_,error))return false;
        PairAudit36 audit;if(!audit36(staged.parts_,scope,&audit,error))return false;if(audit.overlaps)return fail("Revision rejected: "+summary36(audit));
        for(const auto& p:staged.parts_)if(p.hasDrawingSettings){const auto status=staged.drawingSheetSourceStatus(p.id);for(const auto& sourceId:status.sourceBodyIds)if(scope.contains(sourceId)){affected<<p.name;break;}}
        *report=QString("UNISSUED external revision %1 → %2 (%3 occurrences)\nOld SHA-256: %4\nNew SHA-256: %5\n%6\nAffected drawings: %7\nInstance IDs, poses and local BOM/material metadata retained; review material, fit and drawings manually. No automatic approval.").arg(oldPackage.metadata.version,newPackage.metadata.version).arg(scope.size()).arg(oldDigest,newDigest,summary36(audit),affected.isEmpty()?QStringLiteral("none"):affected.join(", "));
        if(commit){checkpoint();parts_=std::move(staged.parts_);}if(error)error->clear();return true;
    }catch(const Standard_Failure& e){return fail(QString::fromUtf8(e.what()));}catch(const std::exception& e){return fail(QString::fromUtf8(e.what()));}
}
bool SceneDocument::detachExternalComponentFamily62(const QString& id,quint64 revision,QString* error){
    const auto* owner=find(id);if(revision!=documentRevisionSerial()||!owner||owner->externalComponent62.isEmpty())return package53::fail(error,"Select a bound family and review current document.");
    const auto definition=owner->componentDefinitionId;checkpoint();for(auto& p:parts_)if(p.componentDefinitionId==definition)p.externalComponent62={};if(error)error->clear();return true;
}
}
