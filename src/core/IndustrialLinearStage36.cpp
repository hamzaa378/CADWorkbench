#include "SceneDocument.h"
#include "IndustrialLinearStage36.h"
#include "CartesianMachine37.h"
#include "IndustrialRobot38.h"
#include "BridgeGantry40.h"
#include "IndustrialDesign41.h"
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
#include <stdexcept>
namespace cad {
namespace {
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
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);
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
    if(!report||!overlapping||sampleCount<1||sampleCount>9)return fail("Provide nominal pose review outputs and 1-9 samples.");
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
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);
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
        if(!staged.setJointMotionKeyframesBatch(tracks,&issue))return fail(issue);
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
} // namespace cad
