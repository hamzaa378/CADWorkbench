#include "ProductionChangeSceneAdapter.h"
#include "SceneDocument.h"
#include "ProductionChangeImpact.h"
#include <QCryptographicHash>
#include <QByteArray>
#include <QSet>
#include <QStringList>
#include <algorithm>
#include <vector>

namespace cad {
namespace {
std::string toUtf8(const QString& value){
    const QByteArray bytes=value.toUtf8();
    return std::string(bytes.constData(),static_cast<std::size_t>(bytes.size()));
}
QString safeCsv(QString value){
    // Neutralize spreadsheet executable prefixes in external model metadata.
    const QString trimmed=value.trimmed();
    if(!trimmed.isEmpty()&&QStringLiteral("=+-@\t\r\n").contains(trimmed.at(0)))
        value.prepend('\'');
    value.replace('"',QStringLiteral("\"\""));
    return QStringLiteral("\"")+value+QStringLiteral("\"");
}
QString fingerprint(const Part& part){
    QCryptographicHash hash(QCryptographicHash::Sha256);
    // Explicit length-prefixed fields avoid accidentally equal concatenations.
    const auto add=[&](const QString& s){
        const QByteArray value=s.toUtf8();
        hash.addData(QByteArray::number(value.size()));hash.addData(":",1);
        hash.addData(value);hash.addData(";",1);
    };
    add(part.partNumber);add(part.description);add(part.revision);
    add(part.materialName);add(QString::number(part.materialDensityKgPerM3,'g',17));
    add(part.materialEngineering.provenance);
    add(QString::number(part.materialEngineering.youngsModulusGPa,'g',17));
    add(part.assemblyPath);add(part.procurementType);add(part.supplier);
    add(part.supplierPartNumber);add(part.componentDefinitionId);
    add(part.occurrenceId);add(part.componentName);
    for(const auto& note:part.featureInspectionNotes){
        add(note.id);add(note.featureId);add(note.category);
        add(note.text);add(note.reviewedGeometryToken);
    }
    add(QString::number(part.placementX,'g',17));
    add(QString::number(part.placementY,'g',17));
    add(QString::number(part.placementZ,'g',17));
    return QString::fromLatin1(hash.result().toHex());
}
QString drawingFingerprint(const DrawingSheetSettings& sheet){
    QCryptographicHash hash(QCryptographicHash::Sha256);
    const auto add=[&](const QString& text){
        const QByteArray value=text.toUtf8();
        hash.addData(QByteArray::number(value.size()));hash.addData(":",1);
        hash.addData(value);hash.addData(";",1);
    };
    const auto number=[&](double value){add(QString::number(value,'g',17));};
    add(sheet.sheetId);add(sheet.drawingNumber);add(sheet.revision);
    add(sheet.drawnBy);add(sheet.checkedBy);add(sheet.issueDate);
    add(sheet.projection);add(sheet.sheetSize);add(sheet.auxiliaryView);
    add(sheet.sourceGeometryToken);add(sheet.sourceDataToken);
    for(const auto& id:sheet.sourceBodyIds)add(id);
    for(auto it=sheet.viewIds.cbegin();it!=sheet.viewIds.cend();++it){add(it.key());add(it.value());}
    for(auto it=sheet.viewCenters.cbegin();it!=sheet.viewCenters.cend();++it){
        add(it.key());number(it.value().x());number(it.value().y());
    }
    for(const auto& v:sheet.generalNotes)add(v);
    for(const auto& v:sheet.noteAnnotations){add(v.id);add(v.text);number(v.xMm);number(v.yMm);}
    for(const auto& v:sheet.dimensionAnnotations){add(v.id);add(v.axis);number(v.offsetMm);}
    for(const auto& v:sheet.edgeDimensionAnnotations){
        add(v.id);add(v.sourceBodyId);add(v.sourceGeometryToken);add(v.view);
        add(v.kind);number(v.offsetMm);number(v.upperToleranceMm);number(v.lowerToleranceMm);
    }
    for(const auto& v:sheet.gdtFrames){
        add(v.id);add(v.sourceBodyId);add(v.sourceGeometryToken);add(v.characteristic);
        add(v.datumA);add(v.datumB);add(v.datumC);number(v.toleranceMm);
    }
    for(const auto& v:sheet.balloonAnnotations){add(v.id);add(v.sourceBodyId);number(v.xMm);number(v.yMm);}
    for(const auto& v:sheet.detailAnnotations){add(v.id);add(v.sourceView);number(v.captureRadiusMm);}
    for(const auto& v:sheet.sectionAnnotations){add(v.id);add(v.planeAxis);number(v.depthFraction);}
    add(sheet.partsListAnnotation.id);add(sheet.partsListAnnotation.visible?"1":"0");
    number(sheet.partsListAnnotation.xMm);number(sheet.partsListAnnotation.yMm);
    number(sheet.sectionDepthFraction);
    return QString::fromLatin1(hash.result().toHex());
}
void gather(const SceneDocument& doc,std::vector<production::BodyRecord>* bodies,
            std::vector<production::SheetRecord>* sheets){
    for(const Part& p:doc.parts()){
        production::BodyRecord b;
        b.id=toUtf8(p.id);b.geometryToken=toUtf8(p.geometryToken);
        b.metadataToken=toUtf8(fingerprint(p));b.partNumber=toUtf8(p.partNumber);
        b.revision=toUtf8(p.revision);b.assemblyPath=toUtf8(p.assemblyPath);
        b.componentDefinitionId=toUtf8(p.componentDefinitionId);
        QSet<QString> dependencies;
        const auto dep=[&](const QString& s){if(!s.isEmpty())dependencies.insert(s);};
        dep(p.linkedFoldedFlatSourceId);
        dep(p.assemblyJointParentBodyId);
        if(p.hasLinkedBoolean){dep(p.linkedPrimaryId);dep(p.linkedToolId);}
        if(p.hasLinkedSketchExtrusion)dep(p.linkedSketchSourceId);
        if(p.hasInPlaceSketchFeature)dep(p.inPlaceSketchSourceId);
        if(p.hasInPlaceSketchFollowUp)dep(p.inPlaceFollowSourceId);
        for(const auto& step:p.extraInPlaceSketchStages)dep(step.sourceId);
        // Interleaved histories can reference local step IDs; only the
        // separate cross-part sketch ID is a source BODY dependency.
        for(const auto& step:p.interleavedSteps)dep(step.sketchSourceId);
        auto ids=dependencies.values();std::sort(ids.begin(),ids.end());
        for(const QString& id:ids)b.dependsOn.push_back(toUtf8(id));
        bodies->push_back(std::move(b));
        if(p.hasDrawingSettings){
            production::SheetRecord s;
            s.sheetId=toUtf8(p.drawingSettings.sheetId);
            s.ownerId=toUtf8(p.id);
            s.contentToken=toUtf8(drawingFingerprint(p.drawingSettings));
            for(const QString& id:p.drawingSettings.sourceBodyIds)s.sourceIds.push_back(toUtf8(id));
            const auto status=doc.drawingSheetSourceStatus(p.id);
            s.sourcesCurrent=status.state==DrawingSourceState::Current;
            for(const QString& id:status.staleAnnotationIds)s.staleAnnotationIds.push_back(toUtf8(id));
            sheets->push_back(std::move(s));
        }
    }
}
QString kind(production::ImpactKind k){
    switch(k){
    case production::ImpactKind::Added:return "ADDED";
    case production::ImpactKind::Removed:return "REMOVED";
    case production::ImpactKind::GeometryModified:return "GEOMETRY_MODIFIED";
    case production::ImpactKind::MetadataModified:return "METADATA_MODIFIED";
    case production::ImpactKind::DownstreamRebuild:return "DOWNSTREAM_REBUILD";
    default:return "UNCHANGED";
    }
}
}
bool collectProductionRevisionInventories(const SceneDocument& document,
    std::vector<production::BodyRecord>* bodies,
    std::vector<production::SheetRecord>* sheets,QString* error){
    if(!bodies||!sheets||document.path().isEmpty()||document.dirty()){
        if(error)*error=QStringLiteral("Save the source document before extracting revision evidence.");
        return false;
    }
    std::vector<production::BodyRecord> stagedBodies;
    std::vector<production::SheetRecord> stagedSheets;
    gather(document,&stagedBodies,&stagedSheets);
    *bodies=std::move(stagedBodies);
    *sheets=std::move(stagedSheets);
    if(error)error->clear();
    return true;
}
bool buildProductionChangeRegister(const SceneDocument& baseline,
    const SceneDocument& proposed,QByteArray* csv,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!csv)return fail("A change register output is required.");
    if(baseline.path().isEmpty()||proposed.path().isEmpty()||
       baseline.dirty()||proposed.dirty())
        return fail("Save both source CAD documents before comparing manufacturing revisions.");
    std::vector<production::BodyRecord> oldBodies,newBodies;
    std::vector<production::SheetRecord> oldSheets,newSheets;
    gather(baseline,&oldBodies,&oldSheets);gather(proposed,&newBodies,&newSheets);
    production::ChangeImpactReport impact;std::string reason;
    if(!production::analyzeProductionChange(oldBodies,newBodies,oldSheets,newSheets,&impact,&reason))
        return fail(QString::fromStdString(reason));
    QStringList lines{
        "record_type,id,part_number,assembly_path,classification,geometry_changed,metadata_changed,revision_not_advanced,caused_by,details"};
    const auto row=[&](const QStringList& fields){
        QStringList quoted;for(const auto& f:fields)quoted<<safeCsv(f);
        lines<<quoted.join(',');
    };
    for(const auto& b:impact.bodies){
        QStringList causes;
        for(const auto& c:b.causedBy)causes<<QString::fromStdString(c);
        row({"BODY",QString::fromStdString(b.id),QString::fromStdString(b.partNumber),
            QString::fromStdString(b.assemblyPath),kind(b.kind),
            b.geometryChanged?"TRUE":"FALSE",b.metadataChanged?"TRUE":"FALSE",
            b.revisionNotAdvanced?"TRUE":"FALSE",causes.join(';'),""});
    }
    for(const auto& id:impact.affectedDrawingSheets)
        row({"DRAWING",QString::fromStdString(id),"","","REVIEW_REQUIRED","","","","",""});
    for(const auto& group:impact.affectedAssemblyPaths)
        row({"ASSEMBLY",QString::fromStdString(group),"","","REVIEW_REQUIRED","","","","",""});
    for(const auto& issue:impact.blockingIssues)
        row({"BLOCKER","","","","ACTION_REQUIRED","","","","",QString::fromStdString(issue)});
    const QByteArray staged=(lines.join("\r\n")+"\r\n").toUtf8();
    *csv=staged;
    if(error)error->clear();return true;
}
} // namespace cad
