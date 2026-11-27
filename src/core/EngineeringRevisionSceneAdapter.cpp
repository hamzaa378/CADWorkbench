#include "EngineeringRevisionSceneAdapter.h"
#include "EngineeringRevisionCascade.h"
#include "EngineeringChangeGate.h"
#include <BRepCheck_Analyzer.hxx>
#include <Standard_Failure.hxx>
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <algorithm>
namespace cad {
namespace {
std::string utf8(const QString& input){return input.toUtf8().toStdString();}
QJsonArray list(const std::vector<std::string>& values){
    QJsonArray json;for(const auto& value:values)json.append(QString::fromStdString(value));return json;
}
void gather(const SceneDocument& doc,cascade28::Inventory* out){
    for(const auto& p:doc.parts()){
        cascade28::PartRecord record;
        record.id=utf8(p.id);record.geometryToken=utf8(p.geometryToken);
        record.partRevision=utf8(p.revision);record.assemblyPath=utf8(p.assemblyPath);
        record.definitionId=utf8(p.componentDefinitionId);
        QSet<QString> dependencies;
        const auto add=[&](const QString& source){if(!source.isEmpty())dependencies.insert(source);};
        add(p.linkedFoldedFlatSourceId);add(p.assemblyJointParentBodyId);
        if(p.hasLinkedBoolean){add(p.linkedPrimaryId);add(p.linkedToolId);}
        if(p.hasLinkedSketchExtrusion)add(p.linkedSketchSourceId);
        if(p.hasInPlaceSketchFeature)add(p.inPlaceSketchSourceId);
        if(p.hasInPlaceSketchFollowUp)add(p.inPlaceFollowSourceId);
        for(const auto& step:p.extraInPlaceSketchStages)add(step.sourceId);
        for(const auto& step:p.interleavedSteps)add(step.sketchSourceId);
        auto ordered=dependencies.values();std::sort(ordered.begin(),ordered.end());
        for(const auto& key:ordered)record.dependsOn.push_back(utf8(key));
        out->parts.push_back(std::move(record));
        if(p.hasDrawingSettings){
            cascade28::DrawingRecord drawing;
            drawing.id=utf8(p.drawingSettings.sheetId);
            drawing.revision=utf8(p.drawingSettings.revision);
            drawing.sourceGeometryToken=utf8(p.drawingSettings.sourceGeometryToken);
            QStringList sourceIds=p.drawingSettings.sourceBodyIds;
            if(sourceIds.empty())sourceIds.append(p.id);
            for(const auto& source:sourceIds)drawing.sourceBodyIds.push_back(utf8(source));
            out->drawings.push_back(std::move(drawing));
        }
    }
}
}
bool previewEngineeringRevisionCascade(const SceneDocument& previous,
    const SceneDocument& current,const QString& projectIdentity,
    QByteArray* outputJson,QString* error){
    const auto fail=[&](const QString& reason){if(error)*error=reason;return false;};
    if(!outputJson||projectIdentity.trimmed().isEmpty()||
       previous.path().isEmpty()||current.path().isEmpty()||
       previous.dirty()||current.dirty())
        return fail("Both documents must be saved and share an explicit project identity.");
    cascade28::Inventory old,currentInventory;
    old.designId=utf8(projectIdentity);currentInventory.designId=old.designId;
    gather(previous,&old);gather(current,&currentInventory);
    cascade28::Result result;
    std::string reason;
    if(!cascade28::analyze(old,currentInventory,&result,&reason))
        return fail(QString::fromStdString(reason));
    QJsonArray bodies,drawings;
    for(const auto& part:result.changedParts){
        QJsonObject body;
        body.insert("body_id",QString::fromStdString(part.id));
        body.insert("change",QString::fromStdString(part.cause));
        body.insert("previous_geometry",QString::fromStdString(part.oldToken));
        body.insert("current_geometry",QString::fromStdString(part.newToken));
        body.insert("previous_revision",QString::fromStdString(part.oldRevision));
        body.insert("current_revision",QString::fromStdString(part.newRevision));
        bodies.append(body);
    }
    for(const auto& sheet:result.affectedDrawings){
        QJsonObject drawing;
        drawing.insert("sheet_id",QString::fromStdString(sheet.id));
        drawing.insert("cause",QString::fromStdString(sheet.cause));
        drawing.insert("affected_parts",list(sheet.affectedParts));
        drawing.insert("drawing_revision_advanced",sheet.updatedRevision);
        // The actual SceneDocument status is authoritative; the fingerprint
        // change alone never proves that edge/GD&T annotations are valid.
        QString owner;
        for(const auto& part:current.parts())
            if(part.hasDrawingSettings&&utf8(part.drawingSettings.sheetId)==sheet.id){owner=part.id;break;}
        if(!owner.isEmpty()){
            const auto status=current.drawingSheetSourceStatus(owner);
            drawing.insert("saved_source_status",status.state==DrawingSourceState::Current?
                "CURRENT":status.state==DrawingSourceState::MissingBodies?"MISSING_BODIES":"STALE");
            QJsonArray annotations;
            for(const auto& id:status.staleAnnotationIds)annotations.append(id);
            drawing.insert("stale_annotations",annotations);
            if(status.state!=DrawingSourceState::Current)
                result.blockers.push_back("Drawing "+sheet.id+" has stale or missing OCCT source references.");
        }
        drawings.append(drawing);
    }
    QJsonObject report;
    report.insert("schema","cad-sprint28-engineering-revision-cascade-v1");
    report.insert("review_only",true);report.insert("manufacturing_approval_issued",false);
    report.insert("previous_scene_fingerprint",previous.designGeometryFingerprint());
    report.insert("current_scene_fingerprint",current.designGeometryFingerprint());
    report.insert("changed_parts",bodies);
    report.insert("affected_assemblies",list(result.affectedAssemblies));
    report.insert("affected_drawings",drawings);
    report.insert("blockers",list(result.blockers));
    report.insert("status",result.blockers.empty()?"READY_FOR_INDEPENDENT_REVIEW":
        "BLOCKED_FOR_ENGINEERING_REVIEW");
    *outputJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
}

namespace cad {
bool previewIntegratedEngineeringRevision(const SceneDocument& previous,
    const SceneDocument& current,const QString& projectIdentity,
    const std::vector<NativePartLineageReview>& histories,
    const QStringList& acknowledgedDrawings,const QStringList& acknowledgedAssemblies,
    QByteArray* outputJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!outputJson||projectIdentity.trimmed().isEmpty()||
       previous.path().isEmpty()||current.path().isEmpty()||
       previous.dirty()||current.dirty()||histories.size()>256)
        return fail("Save both revisions and supply a bounded engineering review.");
    cascade28::Inventory old,now;
    old.designId=utf8(projectIdentity);now.designId=old.designId;
    gather(previous,&old);gather(current,&now);
    cascade28::Result cascade;
    std::string why;
    if(!cascade28::analyze(old,now,&cascade,&why))
        return fail(QString::fromStdString(why));
    std::map<std::string,const NativePartLineageReview*> provided;
    for(const auto& item:histories){
        if(item.bodyId.isEmpty()||!provided.emplace(utf8(item.bodyId),&item).second)
            return fail("Duplicate or missing native part topology review identity.");
    }
    review28::Request requested;
    QJsonArray checkedHistories;
    for(const auto& change:cascade.changedParts){
        if(change.cause=="REMOVED")continue;
        const auto* part=current.find(QString::fromStdString(change.id));
        if(!part)continue;
        review28::BodyEvidence evidence;
        evidence.bodyId=change.id;
        evidence.previousGeometryToken=change.oldToken;
        evidence.currentGeometryToken=change.newToken;
        try{
            BRepCheck_Analyzer analyzer(part->shape,true);
            evidence.dependentRebuildVerified=!part->shape.IsNull()&&analyzer.IsValid()&&
                (!part->hasShapeFeatureTree||current.shapeFeatureTreeCurrent(part->id))&&
                (!part->hasInterleavedHistory||current.interleavedFeatureHistoryCurrent(part->id))&&
                (!part->hasParametricDefinition||current.parametricDefinitionCurrent(part->id))&&
                (!part->hasLinkedBoolean||current.linkedBooleanCurrent(part->id));
        }catch(const Standard_Failure&){evidence.dependentRebuildVerified=false;}
        // No newly invented history: a changed existing body's selected
        // references require retained kernel builders from this same edit.
        const auto history=provided.find(change.id);
        if(history!=provided.end()){
            const auto& ops=history->second->retainedOperations;
            if(!ops.empty()&&ops.front().beforeToken==change.oldToken&&
               ops.back().afterToken==change.newToken){
                lineage28::NativeResult geometry;
                std::string detail;
                evidence.exactKernelLineageVerified=lineage28::reviewOcctLineage(
                    history->second->selectedReferences,ops,&geometry,&detail);
                QJsonObject record;
                record.insert("body_id",QString::fromStdString(change.id));
                record.insert("verified",evidence.exactKernelLineageVerified);
                record.insert("detail",QString::fromStdString(detail));
                checkedHistories.append(record);
            }
        }
        requested.bodies.push_back(std::move(evidence));
    }
    for(const auto& sheet:cascade.affectedDrawings){
        const auto key=QString::fromStdString(sheet.id);
        for(const auto& part:current.parts()){
            if(!part.hasDrawingSettings||part.drawingSettings.sheetId!=key)continue;
            if(current.drawingSheetSourceStatus(part.id).state!=DrawingSourceState::Current)
                cascade.blockers.push_back("Drawing "+sheet.id+" has stale saved source or annotation references.");
        }
    }
    for(const auto& id:acknowledgedDrawings)requested.acknowledgedDrawings.push_back(utf8(id));
    for(const auto& id:acknowledgedAssemblies)requested.acknowledgedAssemblies.push_back(utf8(id));
    review28::Result review;
    if(!review28::assess(cascade,requested,&review))
        return fail("Malformed or duplicated review evidence.");
    QJsonObject data;
    data.insert("schema","cad-sprint28-integrated-engineering-review-v1");
    data.insert("read_only",true);data.insert("approval_issued",false);
    data.insert("status",review.readyForUnissuedReview?"READY_FOR_UNISSUED_REVIEW":
       "BLOCKED_FOR_ENGINEERING_REVIEW");
    data.insert("previous_fingerprint",previous.designGeometryFingerprint());
    data.insert("current_fingerprint",current.designGeometryFingerprint());
    data.insert("verified_changed_bodies",list(review.verifiedChangedBodies));
    data.insert("affected_assemblies",list(cascade.affectedAssemblies));
    QJsonArray drawingIds;
    for(const auto& row:cascade.affectedDrawings)drawingIds.append(QString::fromStdString(row.id));
    data.insert("affected_drawings",drawingIds);
    data.insert("kernel_history_checks",checkedHistories);
    data.insert("blockers",list(review.blockers));
    *outputJson=QJsonDocument(data).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
}
