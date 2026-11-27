#pragma once
// Native saved-document replay of engineering history review. No feature
// modification, drawing refresh, or manufacturing approval is performed.
#include "EngineeringRevisionSceneAdapter.h"
#include <QByteArray>
#include <QString>
#include <vector>
namespace cad {
class SceneDocument;
struct EngineeringHistoryEvidence29 {
    std::vector<NativePartLineageReview> partLineage;
    QStringList acknowledgedDrawings,acknowledgedAssemblies;
};
bool previewSavedEngineeringHistory29(
    const std::vector<const SceneDocument*>& savedRevisions,
    const QString& projectIdentity,
    const std::vector<EngineeringHistoryEvidence29>& transitionEvidence,
    QByteArray* resultJson,QString* error=nullptr);
}
