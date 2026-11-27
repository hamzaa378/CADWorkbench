#pragma once
// Sprint 30: read-only bridges from persisted SceneDocument state to native
// engineering reviews. No drawing approval, manufacturing issue or CAD mutation.
#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
namespace cad {
class SceneDocument;
// Uses the actual stored articulated joint graph, not a synthetic pose list.
// Samples are exact OCCT pose checks only; intervals remain uncertified.
bool previewSavedJointTrajectory30(const SceneDocument& saved,
    const QMap<int,double>& targetCoordinates,int samples,
    double requiredClearanceMm,QByteArray* reportJson,QString* error=nullptr);
// Paired saved-document drawing change audit. Calls real SVG regeneration
// only if every affected saved source and annotation is current.
bool previewChangedDrawingBatch30(const SceneDocument& before,
    const SceneDocument& after,const QStringList& owners,
    QMap<QString,QByteArray>* regeneratedSvg,QByteArray* reportJson,
    QString* error=nullptr);
// Checks saved folded solids, their native refold audit and all linked flat
// developments before a read-only unissued manufacturing review.
bool previewSavedMultiFlangeJob30(const SceneDocument& saved,
    const QStringList& foldedPartIds,QByteArray* reportJson,
    QString* error=nullptr);
}
