#include "RebuildFailureSceneAdapter.h"
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <set>
namespace cad {
namespace {
QJsonArray jsonStrings(const std::vector<std::string>& items){
    QJsonArray array;for(const auto& item:items)array.append(QString::fromStdString(item));return array;
}
}
bool diagnoseFailedShapeFeatureRebuild(const SceneDocument& document,
    const QString& bodyId,const QString& failedFeatureId,
    const QString& nativeOcctError,QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson||bodyId.isEmpty()||failedFeatureId.isEmpty())
        return fail("Select a body and failed feature for a read-only diagnostic.");
    const Part* body=document.find(bodyId);
    if(!body||!body->hasShapeFeatureTree||body->shapeFeatureNodes.empty())
        return fail("No persisted shape feature DAG exists for this body.");
    std::vector<dependency::FeatureRecord> records;
    std::vector<dependency::SourceRevision> sources;
    std::set<std::string> sourceNames;
    std::vector<std::string> missingCache;
    for(int i=0;i<body->shapeFeatureNodes.size();++i){
        const auto& node=body->shapeFeatureNodes[i];
        dependency::FeatureRecord feature;
        feature.id=node.id.toUtf8().toStdString();
        feature.type=node.type.toUtf8().toStdString();
        feature.suppressed=node.suppressed;
        for(auto parameter=node.parameters.cbegin();parameter!=node.parameters.cend();++parameter)
            feature.parameters.push_back({parameter.key().toUtf8().toStdString(),parameter.value()});
        for(const auto& input:node.inputs){
            const auto name=input.toUtf8().toStdString();
            feature.inputs.push_back(name);
            if(name.rfind("@source:",0)==0){
                const auto key=name.substr(8);
                const Part* source=document.find(QString::fromStdString(key));
                if(source&&sourceNames.insert(key).second)
                    sources.push_back({key,source->geometryToken.toUtf8().toStdString()});
            }
        }
        records.push_back(std::move(feature));
        if(i>=body->shapeFeatureCachedOutputs.size()||body->shapeFeatureCachedOutputs[i].IsNull())
            missingCache.push_back(node.id.toUtf8().toStdString());
    }
    std::vector<repair28::FailedBuild> failures{{failedFeatureId.toUtf8().toStdString(),
        nativeOcctError.toUtf8().toStdString()}};
    repair28::Report triage;
    if(!repair28::diagnose(records,sources,failures,missingCache,&triage))
        return fail("Unable to trace this failure to a feature in the saved history.");
    QJsonArray issues;
    for(const auto& issue:triage.issues){
        QJsonObject entry;
        entry.insert("feature_id",QString::fromStdString(issue.feature));
        entry.insert("kind",repair28::kindName(issue.kind));
        entry.insert("trigger",QString::fromStdString(issue.trigger));
        entry.insert("suggested_action",QString::fromStdString(issue.action));
        entry.insert("blocked_descendants",jsonStrings(issue.affected));
        issues.append(entry);
    }
    QStringList downstream,paths;
    QString linkedError;
    if(!document.linkedBodyImpact(bodyId,&downstream,&linkedError,&paths)){
        downstream={bodyId};
    }
    QJsonArray affectedBodies;
    for(const auto& name:downstream)affectedBodies.append(name);
    QJsonArray affectedDrawings;
    for(const auto& part:document.parts()){
        if(!part.hasDrawingSettings)continue;
        QStringList sources=part.drawingSettings.sourceBodyIds;
        if(sources.empty())sources.append(part.id);
        bool affected=false;
        for(const auto& source:sources)if(downstream.contains(source)){affected=true;break;}
        if(affected){
            QJsonObject row;
            row.insert("sheet_id",part.drawingSettings.sheetId);
            row.insert("owner_id",part.id);
            row.insert("requires_review",true);
            affectedDrawings.append(row);
        }
    }
    QJsonObject report;
    report.insert("schema","cad-sprint28-failed-rebuild-diagnostic-v1");
    report.insert("read_only",true);
    report.insert("repair_applied",false);
    report.insert("body_id",bodyId);
    report.insert("failed_feature_id",failedFeatureId);
    report.insert("native_occt_error",nativeOcctError);
    report.insert("graph_valid",triage.graphValid);
    report.insert("issues",issues);
    report.insert("rebuild_order",jsonStrings(triage.rebuildOrder));
    report.insert("blocked_features",jsonStrings(triage.blockedFeatures));
    report.insert("downstream_bodies",affectedBodies);
    report.insert("affected_drawing_sheets",affectedDrawings);
    *reportJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
}
