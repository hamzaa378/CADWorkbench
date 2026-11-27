#pragma once
#include "DependencyRepairAdvisor.h"
#include <QByteArray>
#include <QString>
namespace cad {
class SceneDocument;
// Inspect real saved ShapeFeatureNode records after a failed preview/rebuild.
// Returns cause, suggested manual action, downstream feature IDs and linked
// body/drawing impacts. Never changes the scene or substitutes an invalid B-rep.
bool diagnoseFailedShapeFeatureRebuild(const SceneDocument& document,
    const QString& bodyId,const QString& failedFeatureId,
    const QString& nativeOcctError,QByteArray* reportJson,QString* error=nullptr);
}
