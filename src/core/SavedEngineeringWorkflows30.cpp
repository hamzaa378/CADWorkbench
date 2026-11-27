#include "SavedEngineeringWorkflows30.h"
#include "SceneDocument.h"
#include "SheetMetalWorkflow30.h"
#include <BRepCheck_Analyzer.hxx>
#include <Standard_Failure.hxx>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <algorithm>
#include <cmath>
namespace cad {
namespace {
QJsonArray strings(const QStringList& values){QJsonArray a;for(const auto& v:values)a.append(v);return a;}
bool saved(const SceneDocument& doc){return !doc.dirty()&&!doc.path().isEmpty()&&!doc.designGeometryFingerprint().isEmpty();}
}
bool previewSavedJointTrajectory30(const SceneDocument& doc,
    const QMap<int,double>& targets,int samples,double clearance,
    QByteArray* output,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!output||!saved(doc)||!doc.hasLiveArticulatedNetwork()||targets.empty()||
       samples<2||samples>128||!std::isfinite(clearance)||clearance<0)
        return fail("A saved, current articulated graph and 2-128 samples are required.");
    const auto joints=doc.liveArticulatedJointDefinitions();
    if(joints.empty()||joints.size()>11)
        return fail("Exact sampled pair checks require a 2-12 body saved joint graph.");
    QSet<QString> bodies{doc.liveArticulatedFixedBodyId()};
    if(bodies.contains(QString()))return fail("Missing grounded occurrence.");
    for(int i=0;i<joints.size();++i){
        const auto& joint=joints.at(i);
        if(joint.parentBodyId.isEmpty()||joint.childBodyId.isEmpty()||
           joint.childBodyId==joint.parentBodyId||bodies.contains(joint.childBodyId))
            return fail("Invalid or duplicate saved articulated joint child.");
        bodies.insert(joint.childBodyId);
        if(!doc.find(joint.parentBodyId)||!doc.find(joint.childBodyId)||
           !std::isfinite(joint.minimum)||!std::isfinite(joint.maximum)||
           joint.minimum>joint.maximum)return fail("Saved joint geometry or limits are inconsistent.");
    }
    if(bodies.size()!=joints.size()+1)return fail("Saved joint graph is incomplete.");
    for(auto it=targets.cbegin();it!=targets.cend();++it){
        if(it.key()<0||it.key()>=joints.size()||!joints.at(it.key()).driven||
           !std::isfinite(it.value())||it.value()<joints.at(it.key()).minimum||
           it.value()>joints.at(it.key()).maximum)
            return fail("Invalid or out-of-range target for a saved driven joint.");
    }
    for(const QString& id:bodies){
        const auto* part=doc.find(id);
        if(!part||part->shape.IsNull()||part->geometryToken.isEmpty()||part->isSurfaceBody)
            return fail("Missing solid or geometry token for saved assembly occurrence: "+id);
        try{if(!BRepCheck_Analyzer(part->shape,true).IsValid())
            return fail("Invalid saved OCCT solid: "+id);}
        catch(const Standard_Failure&){return fail("OCCT rejected saved solid: "+id);}
    }
    QString raw,why;
    if(!doc.previewLiveArticulatedTrajectory(targets,samples,&raw,&why,
        clearance,true,2,false))return fail("Saved joint trajectory failed: "+why);
    QJsonObject result;
    result.insert("schema","cad-sprint30-saved-articulated-trajectory-v1");
    result.insert("status","SAMPLED_REVIEW_ONLY");
    result.insert("sample_count",samples);
    result.insert("part_count",bodies.size());
    result.insert("revision_serial",QString::number(doc.documentRevisionSerial()));
    result.insert("geometry_fingerprint",doc.designGeometryFingerprint());
    result.insert("native_sample_report",raw);
    result.insert("continuous_motion_certified",false);
    result.insert("sampled_nominal_clearance_only",true);
    *output=QJsonDocument(result).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
bool previewChangedDrawingBatch30(const SceneDocument& before,
    const SceneDocument& after,const QStringList& owners,
    QMap<QString,QByteArray>* regenerated,QByteArray* output,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!output||!regenerated||!saved(before)||!saved(after)||owners.empty()||owners.size()>12)
        return fail("Two saved designs and 1-12 drawing owners required.");
    QSet<QString> unique;QJsonArray sheets;QStringList blockers;
    for(const auto& owner:owners){
        if(owner.isEmpty()||unique.contains(owner))return fail("Duplicate or empty drawing owner.");
        unique.insert(owner);
        const Part* previous=before.find(owner);
        const Part* current=after.find(owner);
        if(!current||!current->hasDrawingSettings)return fail("Saved drawing is missing: "+owner);
        const auto state=after.drawingSheetSourceStatus(owner);
        bool bodyChanged=previous&&previous->geometryToken!=current->geometryToken;
        for(const QString& sourceId:state.sourceBodyIds){
            const Part* priorSource=before.find(sourceId);
            const Part* newSource=after.find(sourceId);
            if(!priorSource||!newSource||priorSource->geometryToken!=newSource->geometryToken)
                bodyChanged=true;
        }
        const bool revisionAdvanced=!previous||!previous->hasDrawingSettings||
            previous->drawingSettings.revision!=current->drawingSettings.revision;
        QJsonObject row;
        row.insert("owner",owner);row.insert("sheet_id",current->drawingSettings.sheetId);
        row.insert("body_changed",bodyChanged);
        row.insert("drawing_revision_advanced",revisionAdvanced);
        row.insert("stale_annotations",strings(state.staleAnnotationIds));
        const bool currentSource=state.state==DrawingSourceState::Current&&
            state.staleAnnotationIds.empty();
        row.insert("saved_source_current",currentSource);
        if(!currentSource)blockers<<owner+": source or individual annotation is stale";
        if(bodyChanged&&!revisionAdvanced)blockers<<owner+": geometry changed without drawing revision";
        sheets.append(row);
    }
    QMap<QString,QByteArray> svg;
    QMap<QString,DrawingSheetSettings> settings;
    QString nativeReport,why;
    if(blockers.empty()&&!after.buildSavedDrawingSvgBatch(owners,&svg,&settings,&nativeReport,&why))
        blockers<<"Native drawing regeneration failed: "+why;
    QJsonObject result;
    result.insert("schema","cad-sprint30-paired-drawing-change-v1");
    result.insert("status",blockers.empty()?"READY_FOR_UNISSUED_REVIEW":"BLOCKED");
    result.insert("drawing_issued",false);
    result.insert("sheets",sheets);
    result.insert("blockers",strings(blockers));
    result.insert("native_report",nativeReport);
    if(blockers.empty())*regenerated=std::move(svg);
    *output=QJsonDocument(result).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
bool previewSavedMultiFlangeJob30(const SceneDocument& doc,
    const QStringList& ids,QByteArray* output,QString* error){
    const auto fail=[&](const QString& issue){if(error)*error=issue;return false;};
    if(!output||!saved(doc)||ids.empty()||ids.size()>24)
        return fail("Saved engineering document and 1-24 folded bodies required.");
    QSet<QString> seen;QJsonArray checked;QStringList blockers;
    for(const QString& id:ids){
        if(id.isEmpty()||seen.contains(id))return fail("Duplicate or invalid folded body.");
        seen.insert(id);
        const Part* folded=doc.find(id);
        if(!folded||!folded->hasFoldedSheetMetalDefinition||
           folded->geometryToken!=folded->foldedSheetGeometryToken)
            return fail("Missing or outdated saved folded source: "+id);
        QJsonObject row;row.insert("folded_part_id",id);row.insert("source_geometry",folded->geometryToken);
        QByteArray refold;QString detail;
        if(!doc.auditFoldedSheetRefoldGeometry(id,&refold,&detail))
            blockers<<id+": native refold audit failed: "+detail;
        double measuredVolume=0,neutralLength=0;
        if(!doc.previewFoldedSheetMetalEdit(id,folded->foldedSheetFlangesMm,
            folded->foldedSheetWidthMm,folded->foldedSheetThicknessMm,
            folded->foldedSheetBends,&measuredVolume,&neutralLength,&detail))
            blockers<<id+": native folded preview failed: "+detail;
        else{row.insert("rebuild_volume_mm3",measuredVolume);
             row.insert("neutral_flat_length_mm",neutralLength);}
        int flats=0;
        for(const auto& part:doc.parts())if(part.linkedFoldedFlatSourceId==id){
            ++flats;
            const bool current=part.linkedFoldedFlatSourceToken==folded->geometryToken;
            if(!current)blockers<<part.id+": linked blank is stale relative to folded source";
            sheet30::Job job;
            job.id=part.id.toStdString();
            job.sourceRevision=folded->revision.toStdString();
            job.flatRevision=current?job.sourceRevision:"STALE";
            job.widthMm=folded->foldedSheetWidthMm;
            job.thicknessMm=folded->foldedSheetThicknessMm;
            job.straightFlangesMm.assign(folded->foldedSheetFlangesMm.begin(),
                                         folded->foldedSheetFlangesMm.end());
            job.reliefWidthMm=part.linkedFoldedFlatRelief.widthMm;
            job.reliefDepthMm=part.linkedFoldedFlatRelief.depthMm;
            for(int i=0;i<folded->foldedSheetBends.size();++i){
                const auto& bend=folded->foldedSheetBends.at(i);
                const double k=part.linkedFoldedFlatKFactors.empty()?0.33:
                    i<part.linkedFoldedFlatKFactors.size()?part.linkedFoldedFlatKFactors.at(i):
                    -1.0;
                job.bends.push_back({bend.angleDegrees,bend.insideRadiusMm,k});
            }
            sheet30::Review shopReview;std::string shopIssue;
            if(!sheet30::inspect({job},&shopReview,&shopIssue))
                blockers<<part.id+": malformed development: "+QString::fromStdString(shopIssue);
            else for(const auto& block:shopReview.blockers)
                blockers<<QString::fromStdString(block);
            QByteArray svg,dxf,csv;
            if(!doc.buildLinkedFlatDevelopmentSet(part.id,&svg,&dxf,&csv,&detail))
                blockers<<part.id+": flat development could not be regenerated: "+detail;
        }
        if(!flats)blockers<<id+": no persisted linked flat development";
        row.insert("linked_flat_count",flats);checked.append(row);
    }
    QJsonObject report;
    report.insert("schema","cad-sprint30-saved-multiflange-review-v1");
    report.insert("status",blockers.empty()?"READY_FOR_UNISSUED_REVIEW":"BLOCKED");
    report.insert("manufacturing_authorized",false);
    report.insert("folded_bodies",checked);report.insert("blockers",strings(blockers));
    *output=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
